/*
 * dcdsleep - let monitors on an Odyssey Dual Channel Display board sleep.
 *
 * A small library preloaded into Xsgi. When the server asks the Odyssey
 * driver for power-off blanking (mode 2), it also switches the board's DVI
 * (TMDS) links off, so digital monitors lose their signal and sleep. Any other
 * blanking mode switches the links on again. All other calls pass straight
 * through to libc.
 *
 * The register command is undocumented; see how-it-works.md. Install it with
 * install/install.sh, or by hand:
 *
 *   cc -n32 -shared -o libdcdsleep.so dcdsleep.c
 *   _RLDN32_LIST=/path/to/libdcdsleep.so:DEFAULT
 */
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define SET_BLANKING    0x6f64001e      /* ODSY_BRDMGR_SET_BLANKING */
#define BLANK_POWEROFF  2

#define I2C_CMD         0x6f640021
#define OP_WRITE_REG    6
#define OP_READ_REG     7
#define PORT_DCD        1
#define DEV_CONTROL     0x1f
#define REG_TMDS        6
#define TMDS_ON         0xff            /* the server's value up to 165 MHz */
#define TMDS_ON_FAST    0xbb            /* ... and above 165 MHz */
#define TMDS_OFF        0x00
#define TRIES           5

struct i2c_cmd {
    unsigned short flag;                /* 0 */
    unsigned short op;                  /* 2 */
    unsigned char addr;                 /* 4: 8-bit device address */
    unsigned char reg;                  /* 5 */
    unsigned char value;                /* 6 */
    unsigned char pad;                  /* 7 */
    unsigned int port;                  /* 8 */
    int status;                         /* 12: 0 on success */
    unsigned int unused[8];             /* 16-47 */
};
typedef char i2c_cmd_size_check[sizeof(struct i2c_cmd) == 48 ? 1 : -1];

extern int _ioctl(int, int, ...);       /* libc's own name for ioctl */

static int links_off;                   /* we switched the links off */
static int normal = TMDS_ON;            /* value to put back */

/* Adds one line, with the local time, to the X server's error log. */
static void say(const char *text)
{
    char when[40], line[160];
    struct tm tm;
    time_t now = time(NULL);

    /* localtime() would overwrite a result the X server may be using. */
    if (!localtime_r(&now, &tm)
        || !strftime(when, sizeof(when), "%Y-%m-%d %H:%M:%S %Z", &tm))
        strcpy(when, "(no time)");
    /* Both strings are short and fixed in form, so this always fits. */
    sprintf(line, "dcdsleep: %s %.80s\n", when, text);
    write(2, line, strlen(line));       /* one call keeps the line whole */
}

/* Returns the register value (0 for a write), or -1 on failure. */
static int tmds(int fd, int op, int value)
{
    struct i2c_cmd cmd;

    memset(&cmd, 0, sizeof(cmd));
    cmd.op = op;
    cmd.addr = DEV_CONTROL << 1;
    cmd.reg = REG_TMDS;
    cmd.value = value;
    cmd.port = PORT_DCD;
    cmd.status = -1;
    if (_ioctl(fd, I2C_CMD, &cmd) < 0 || cmd.status != 0)
        return -1;
    return op == OP_READ_REG ? cmd.value : 0;
}

/* The register reads back as on. */
static void now_on(void)
{
    links_off = 0;
    say("DVI links on");
}

static void switch_on(int fd)
{
    int try, now;

    for (try = 0; try < TRIES; try++) {
        now = tmds(fd, OP_READ_REG, 0);
        /* Loading a video format also switches the links on: keep its value. */
        if (now == TMDS_ON || now == TMDS_ON_FAST) {
            now_on();
            return;
        }
        tmds(fd, OP_WRITE_REG, normal);
    }
    now = tmds(fd, OP_READ_REG, 0);
    if (now == TMDS_ON || now == TMDS_ON_FAST)
        now_on();
    else
        say("cannot switch the DVI links on");
}

static void switch_off(int fd)
{
    int now = tmds(fd, OP_READ_REG, 0);

    if (now != TMDS_ON && now != TMDS_ON_FAST) {
        if (!links_off)
            say("unexpected TMDS value, leaving the links alone");
        return;
    }
    normal = now;
    links_off = 1;
    if (tmds(fd, OP_WRITE_REG, TMDS_OFF) < 0
        || tmds(fd, OP_READ_REG, 0) != TMDS_OFF) {
        say("cannot switch the DVI links off");
        switch_on(fd);
    } else {
        say("DVI links off");
    }
}

int ioctl(int fd, int request, ...)
{
    va_list args;
    void *arg;
    int mode, result, saved;

    va_start(args, request);
    arg = va_arg(args, void *);
    va_end(args);

    if (request != SET_BLANKING || !arg)
        return _ioctl(fd, request, arg);

    mode = *(int *)arg;
    result = _ioctl(fd, request, arg);
    saved = errno;
    if (mode != BLANK_POWEROFF) {
        if (links_off)
            switch_on(fd);
    } else if (result == 0) {
        switch_off(fd);
    }
    errno = saved;
    return result;
}

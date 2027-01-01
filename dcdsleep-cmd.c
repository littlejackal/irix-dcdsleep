/*
 * dcdsleep - show whether the DCD board's DVI (TMDS) links are on, or briefly
 * change their control register, then put it back.
 *
 * EXPERIMENTAL: "hold" AND "restore" WRITE A HARDWARE REGISTER. The meaning of
 * its bits is inferred, not documented. Read README.md and how-it-works.md
 * first.
 *
 * usage: dcdsleep status               say if the links are on; writes nothing
 *        dcdsleep restore              write 0xff now
 *        dcdsleep hold VALUE SECONDS   for testing: write VALUE, wait, restore
 *
 * "restore" and "hold" need root. Anyone can run "status".
 *
 * 0xff is the value the X server programs for the current video format
 * (it uses 0xbb for faster pixel clocks). "hold" refuses to start unless the
 * register reads 0xff, and restores on normal exit, HUP, INT, TERM and ALRM.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <sys/ioctl.h>

#define ATTACH_BOARD    103             /* GFX_ATTACH_BOARD, sys/gfx.h */
#define ODSY_I2C_CMD    0x6f640021
#define OP_WRITE_REG    6
#define OP_READ_REG     7
#define PORT_DCD        1
#define DEV_CONTROL     0x1f
#define REG_TMDS        6
#define NORMAL          0xff
#define NORMAL_FAST     0xbb            /* above 165 MHz */
#define LINKS_OFF       0x00
#define MAP_ALIGN       0x4000UL
#define MAP_ROOM        0x40000UL

struct attach_args {
    unsigned int board;
    void *vaddr;
};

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

static volatile sig_atomic_t stop;

static void on_signal(int sig)
{
    (void)sig;
    stop = 1;
}

static int attach(void)
{
    struct attach_args args;
    char *room;
    int fd, zero;

    zero = open("/dev/zero", O_RDWR);
    if (zero < 0)
        return -1;
    room = mmap(0, MAP_ROOM, PROT_READ, MAP_PRIVATE, zero, 0);
    close(zero);
    if (room == (char *)MAP_FAILED)
        return -1;
    munmap(room, MAP_ROOM);
    fd = open("/dev/opengl", O_RDWR | O_NOCTTY);
    if (fd < 0)
        return -1;
    args.board = 0;
    args.vaddr = (void *)(((unsigned long)room + MAP_ALIGN - 1)
                          & ~(MAP_ALIGN - 1));
    if (ioctl(fd, ATTACH_BOARD, &args) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

/* Returns the register value (or 0 for a write), or -1 on failure. */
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
    if (ioctl(fd, ODSY_I2C_CMD, &cmd) < 0 || cmd.status != 0)
        return -1;
    return op == OP_READ_REG ? cmd.value : 0;
}

static int restore(int fd)
{
    int try, now;

    for (try = 0; try < 5; try++) {
        if (tmds(fd, OP_WRITE_REG, NORMAL) == 0) {
            now = tmds(fd, OP_READ_REG, 0);
            if (now == NORMAL) {
                printf("restored: tmds=0x%02x\n", now);
                return 0;
            }
        }
        sleep(1);
    }
    fprintf(stderr, "RESTORE FAILED: run \"dcdsleep restore\" again\n");
    return 1;
}

static int status(int fd)
{
    int now = tmds(fd, OP_READ_REG, 0);

    if (now == NORMAL || now == NORMAL_FAST) {
        printf("DVI links on\n");
        return 0;
    }
    if (now == LINKS_OFF) {
        printf("DVI links off\n");
        return 0;
    }
    if (now < 0)
        fprintf(stderr, "cannot read the TMDS register\n");
    else
        fprintf(stderr, "unexpected TMDS value 0x%02x\n", now);
    return 1;
}

int main(int argc, char **argv)
{
    int fd, now, i, value = 0, seconds = 0, hold = 0, failed = 0;
    int show = argc == 2 && strcmp(argv[1], "status") == 0;

    if (argc == 4 && strcmp(argv[1], "hold") == 0) {
        hold = 1;
        value = (int)strtol(argv[2], NULL, 0);
        seconds = atoi(argv[3]);
    }
    if ((!hold && !show && !(argc == 2 && strcmp(argv[1], "restore") == 0))
        || value < 0 || value > 0xff
        || (hold && (seconds < 1 || seconds > 900))) {
        fprintf(stderr, "usage: dcdsleep status\n"
                        "       dcdsleep restore\n"
                        "       dcdsleep hold VALUE SECONDS(1-900)\n");
        return 2;
    }
    if (!show && geteuid() != 0) {
        fprintf(stderr, "dcdsleep: %s must be run with root privileges\n",
                argv[1]);
        return 1;
    }

    signal(SIGHUP, on_signal);
    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
    signal(SIGALRM, on_signal);
    signal(SIGPIPE, SIG_IGN);

    fd = attach();
    if (fd < 0) {
        perror("attach");
        return 1;
    }
    if (show) {
        failed = status(fd);
        close(fd);
        return failed;
    }
    if (hold) {
        now = tmds(fd, OP_READ_REG, 0);
        if (now != NORMAL) {
            fprintf(stderr, "tmds reads %d, not 0xff: nothing written\n", now);
            close(fd);
            return 1;
        }
        if (tmds(fd, OP_WRITE_REG, value) < 0) {
            fprintf(stderr, "write failed\n");
            failed = 1;
        } else {
            printf("wrote 0x%02x, reads 0x%02x\n", value,
                   tmds(fd, OP_READ_REG, 0) & 0xff);
            fflush(stdout);
            for (i = 0; i < seconds && !stop; i++)
                sleep(1);
        }
    }
    failed |= restore(fd);
    close(fd);
    return failed;
}

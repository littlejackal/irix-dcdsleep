/*
 * dcd_read - read three registers on the Odyssey Dual Channel Display board.
 *
 * Sends only the driver's "read one register" I2C command. It never writes a
 * register. Reads still cause traffic on the board's I2C bus, and the driver
 * resets that bus if a read fails.
 * The command layout comes from static analysis of the IRIX 6.5.30 kernel
 * (see how-it-works.md), not from a documented interface.
 *
 * usage: dcd_read [samples [seconds-between-samples]]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <time.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <sys/ioctl.h>

#define ATTACH_BOARD    103             /* GFX_ATTACH_BOARD, sys/gfx.h */
#define DETACH_BOARD    104             /* GFX_DETACH_BOARD */
#define ODSY_I2C_CMD    0x6f640021
#define OP_READ_REG     7
#define PORT_DCD        1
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

/* Fails to compile if the layout is not the 48 bytes the kernel copies. */
typedef char i2c_cmd_size_check[sizeof(struct i2c_cmd) == 48 ? 1 : -1];

static const struct {
    unsigned char dev, reg;
    const char *name;
} regs[] = {
    { 0x17, 0, "output" },
    { 0x1f, 5, "ramdac" },
    { 0x1f, 6, "tmds" }
};
#define NREGS (sizeof(regs) / sizeof(regs[0]))

int main(int argc, char **argv)
{
    struct attach_args attach;
    struct i2c_cmd cmd;
    char *room, stamp[16];
    int fd, zero, samples, delay, i, failed = 0;
    unsigned int r;
    time_t now;

    samples = argc > 1 ? atoi(argv[1]) : 1;
    delay = argc > 2 ? atoi(argv[2]) : 10;
    if (samples < 1 || samples > 200 || delay < 1) {
        fprintf(stderr, "usage: dcd_read [samples(1-200) [seconds]]\n");
        return 2;
    }

    /* Find a free, aligned address range for the driver's mapping. */
    zero = open("/dev/zero", O_RDWR);
    if (zero < 0) {
        perror("/dev/zero");
        return 1;
    }
    room = mmap(0, MAP_ROOM, PROT_READ, MAP_PRIVATE, zero, 0);
    close(zero);
    if (room == (char *)MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    munmap(room, MAP_ROOM);

    fd = open("/dev/opengl", O_RDWR | O_NOCTTY);
    if (fd < 0) {
        perror("/dev/opengl");
        return 1;
    }
    attach.board = 0;
    attach.vaddr = (void *)(((unsigned long)room + MAP_ALIGN - 1)
                            & ~(MAP_ALIGN - 1));
    if (ioctl(fd, ATTACH_BOARD, &attach) < 0) {
        perror("GFX_ATTACH_BOARD");
        close(fd);
        return 1;
    }

    for (i = 0; i < samples && !failed; i++) {
        if (i)
            sleep(delay);
        now = time(NULL);
        strftime(stamp, sizeof(stamp), "%H:%M:%S", localtime(&now));
        printf("%s", stamp);
        for (r = 0; r < NREGS; r++) {
            memset(&cmd, 0, sizeof(cmd));
            cmd.op = OP_READ_REG;
            cmd.addr = regs[r].dev << 1;
            cmd.reg = regs[r].reg;
            cmd.port = PORT_DCD;
            cmd.status = -1;
            if (ioctl(fd, ODSY_I2C_CMD, &cmd) < 0) {
                printf(" %s=ioctl-error", regs[r].name);
                fflush(stdout);
                perror(" ODSY_I2C_CMD");
                failed = 1;
                break;
            }
            if (cmd.status != 0) {
                printf(" %s=failed(%d)", regs[r].name, cmd.status);
                failed = 1;             /* stop: do not hammer the bus */
                break;
            }
            printf(" %s=0x%02x", regs[r].name, cmd.value);
        }
        putchar('\n');
        fflush(stdout);
    }

    if (ioctl(fd, DETACH_BOARD, 0) < 0)
        perror("GFX_DETACH_BOARD");
    close(fd);
    return failed;
}

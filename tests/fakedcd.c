/*
 * Pretend graphics driver for testing the dcdsleep command. Build it together
 * with the program, so that no call can reach the hardware:
 *
 *   cc -n32 -Dopen=fake_open -Dioctl=fake_ioctl \
 *      -Dgeteuid=fake_geteuid dcdsleep-cmd.c tests/fakedcd.c
 *
 * FAKE_TMDS is the register's value; without it, every read fails. A write
 * prints "WRITE", so a test can tell that one happened. The user is root unless
 * FAKE_UID says otherwise.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ioctl.h>

static int written = -1;

uid_t geteuid(void)                             /* really fake_geteuid */
{
    char *uid = getenv("FAKE_UID");

    return uid ? (uid_t)atoi(uid) : 0;
}

int open(const char *path, int flags, ...)      /* really fake_open */
{
    FILE *f;

    (void)flags;
    if (strcmp(path, "/dev/opengl") == 0)
        return dup(2);
    if (strcmp(path, "/dev/zero") == 0 && (f = fopen(path, "r+")) != NULL)
        return fileno(f);
    errno = ENOENT;
    return -1;
}

int ioctl(int fd, int request, ...)             /* really fake_ioctl */
{
    va_list args;
    unsigned char *cmd;
    char *value = getenv("FAKE_TMDS");

    (void)fd;
    va_start(args, request);
    cmd = va_arg(args, void *);
    va_end(args);
    if (request == 103)
        return 0;
    if (request != 0x6f640021 || cmd[4] != 0x3e || cmd[5] != 6
        || *(int *)(cmd + 8) != 1) {
        errno = EINVAL;
        return -1;
    }
    if (*(unsigned short *)(cmd + 2) == 6) {
        written = cmd[6];
        printf("WRITE 0x%02x\n", written);
    } else if (written >= 0) {
        cmd[6] = written;
    } else if (value) {
        cmd[6] = (unsigned char)strtol(value, NULL, 0);
    } else {
        *(int *)(cmd + 12) = 1;
        return 0;
    }
    *(int *)(cmd + 12) = 0;
    return 0;
}

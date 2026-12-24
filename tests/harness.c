/*
 * Tests libdcdsleep.so without touching graphics hardware. This program
 * defines _ioctl itself, so every driver call the library makes lands here,
 * on a pretend register, and never reaches the kernel.
 */
#include <dlfcn.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static int tmds, output, fail_blank, fail_reads, fail_writes, i2c_calls;
static void *last_other;
static int failures;

int _ioctl(int fd, int request, ...)
{
    va_list args;
    unsigned char *cmd;
    void *arg;

    va_start(args, request);
    arg = va_arg(args, void *);
    va_end(args);
    if (request == 0x6f64001e && fd == 77) {
        if (fail_blank) {
            errno = EIO;
            return -1;
        }
        output = *(int *)arg;
        errno = 0;
        return 0;
    }
    if (request == 0x6f640021 && fd == 77) {
        cmd = arg;
        i2c_calls++;
        errno = EINVAL;                 /* must not leak to the caller */
        if (cmd[4] != 0x3e || cmd[5] != 6 || *(int *)(cmd + 8) != 1)
            return -1;
        if (*(unsigned short *)(cmd + 2) == 7 && fail_reads-- <= 0) {
            fail_reads = 0;
            cmd[6] = tmds;
            *(int *)(cmd + 12) = 0;
        } else if (*(unsigned short *)(cmd + 2) == 6 && fail_writes-- <= 0) {
            fail_writes = 0;
            tmds = cmd[6];
            *(int *)(cmd + 12) = 0;
        } else {
            *(int *)(cmd + 12) = 1;
        }
        return 0;
    }
    if (request == 0x1234) {
        last_other = arg;
        return 42;
    }
    errno = ENOTTY;
    return -1;
}

static void check(const char *name, int ok)
{
    printf("%s: %s\n", ok ? "ok  " : "FAIL", name);
    if (!ok)
        failures++;
}

int main(int argc, char **argv)
{
    int (*blank)(int, int), (*other)(int, void *);
    int dummy, result;
    void *module;

    module = dlopen(argc > 1 ? argv[1] : "./module.so",
                    argc > 2 && strcmp(argv[2], "now") == 0
                    ? RTLD_NOW : RTLD_LAZY);
    if (!module) {
        printf("dlopen: %s\n", dlerror());
        return 2;
    }
    blank = (int (*)(int, int))dlsym(module, "module_blank");
    other = (int (*)(int, void *))dlsym(module, "module_other");
    if (!blank || !other)
        return 2;

    tmds = 0xff;
    check("other calls pass through", other(77, &dummy) == 42
          && last_other == &dummy && i2c_calls == 0);
    result = blank(77, 1);
    check("mode 1 leaves links on", result == 0 && output == 1
          && tmds == 0xff && i2c_calls == 0);
    result = blank(77, 2);
    check("mode 2 switches links off", result == 0 && output == 2
          && tmds == 0x00);
    check("errno is the driver's", errno == 0);
    blank(77, 2);
    check("repeated mode 2 stays off", tmds == 0x00);
    result = blank(77, 0);
    check("mode 0 switches links on", result == 0 && output == 0
          && tmds == 0xff);
    tmds = 0xbb;
    blank(77, 2);
    blank(77, 0);
    check("fast-clock value is restored", tmds == 0xbb);
    tmds = 0xff;
    blank(77, 2);
    tmds = 0xbb;
    blank(77, 0);
    check("a newly loaded format wins", tmds == 0xbb);
    tmds = 0x5a;
    blank(77, 2);
    check("unexpected value is left alone", tmds == 0x5a);
    tmds = 0xff;
    fail_blank = 1;
    result = blank(77, 2);
    check("failed blanking leaves links on", result == -1 && errno == EIO
          && tmds == 0xff);
    fail_blank = 0;
    blank(77, 2);
    fail_blank = 1;
    blank(77, 0);
    fail_blank = 0;
    check("links return even if unblanking fails", tmds == 0xff);
    blank(77, 2);
    fail_writes = 3;
    blank(77, 0);
    check("switch-on retries failed writes", tmds == 0xff);
    blank(77, 2);
    fail_writes = 100;
    blank(77, 0);
    fail_writes = 0;
    blank(77, 0);
    check("a later wake tries again", tmds == 0xff);
    fail_writes = 1;
    blank(77, 2);
    check("failed switch-off ends with links on", tmds == 0xff);

    printf("%s\n", failures ? "TESTS FAILED" : "ALL PASSED");
    return failures != 0;
}

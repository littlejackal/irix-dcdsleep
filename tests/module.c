/* Stands in for odyssey.so: a dlopen'ed module that calls ioctl. */
extern int ioctl(int, int, ...);

int module_blank(int fd, int mode)
{
    return ioctl(fd, 0x6f64001e, &mode);
}

int module_other(int fd, void *arg)
{
    return ioctl(fd, 0x1234, arg);
}

/* @unit 8c0ff0e4-8c0ff1b4 @shc 5.0r32 -noextra -optimize=0 */
extern int snasm_host_request();

int debug_read(int fd, void *buf, int size)
{
    return snasm_host_request(4, fd, buf, size);
}

int debug_write(int fd, void *buf, int size)
{
    return snasm_host_request(16, fd, buf, size);
}

int debug_lseek(int fd, void *buf, int size)
{
    return snasm_host_request(32, fd, buf, size);
}

int debug_open(char *name, int mode)
{
    return snasm_host_request(1, 0, name, mode);
}

int debug_close(int fd)
{
    return snasm_host_request(2, fd, 0, 0);
}

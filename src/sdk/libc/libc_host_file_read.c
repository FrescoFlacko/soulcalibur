/* @unit 8c0fdff0-8c0fe01c @shc 5.1r08 -noextra -optimize=0 */
extern int debug_read();

int host_file_read(int fd, void *buf, int size)
{
    return debug_read(fd, buf, size);
}

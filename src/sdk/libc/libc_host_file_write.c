/* @unit 8c0fe01c-8c0fe048 @shc 5.1r08 -noextra -optimize=0 */
extern int debug_write();

int host_file_write(int fd, void *buf, int size)
{
    return debug_write(fd, buf, size);
}

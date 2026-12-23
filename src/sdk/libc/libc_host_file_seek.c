/* @unit 8c0fe048-8c0fe074 @shc 5.1r08 -noextra -optimize=0 */
extern int debug_lseek();

int host_file_seek(int fd, void *buf, int size)
{
    return debug_lseek(fd, buf, size);
}

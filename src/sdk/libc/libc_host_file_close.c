/* @unit 8c0fdf40-8c0fdf64 @shc 5.1r08 -noextra -optimize=0 */
extern int debug_close();

int host_file_close(int fd)
{
    return debug_close(fd);
}

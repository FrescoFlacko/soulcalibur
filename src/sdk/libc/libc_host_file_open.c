/* @unit 8c0fdfc8-8c0fdff0 @shc 5.1r08 -noextra -optimize=0 */
extern int debug_open();

int host_file_open(char *name, int mode)
{
    return debug_open(name, mode);
}

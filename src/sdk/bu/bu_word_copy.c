/* @unit 8c2417c4-8c2417d4 @fill 00 @shc 5.1r08 -noextra */
void vmsfs_memcpyl(unsigned int *destination, const unsigned int *source, unsigned int bytes)
{
    bytes >>= 2;
    for (;;) {
        *destination = *source;
        ++source;
        ++destination;
        if (--bytes == 0)
            break;
    }
}

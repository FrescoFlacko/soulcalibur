/* @unit 8c103674-8c1036c0 @fill 00 @shc 5.1r08 -noextra */
int _rsft(unsigned char *value, int size)
{
    int i;
    int carry = 0;
    for (i = 0; i < size; ++i) {
        int next = value[i] & 1;
        value[i] >>= 1;
        if (carry)
            value[i] |= 128;
        carry = next;
    }
    return carry;
}

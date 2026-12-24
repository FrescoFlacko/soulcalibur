/* @unit 8c102c04-8c102c5c @fill 00 @shc 5.1r08 -noextra */
int _rsfts(unsigned char *value, int size, short shift)
{
    short remaining = (short)(8 - shift);
    if (remaining != 0) {
        int mask;
        unsigned int carry;
        int i;
        mask = 255;
        mask >>= remaining;
        carry = 0;
        i = carry;
        if (i < size)
            do {
                unsigned char next = (signed char)*value & mask;
                ++i;
                *value >>= shift;
                *value |= carry;
                carry = (unsigned int)next << remaining;
                ++value;
            } while (i < size);
        if ((unsigned char)carry)
            return 1;
        return 0;
    }
}

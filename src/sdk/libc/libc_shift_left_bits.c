/* @unit 8c102b94-8c102be0 @fill 00 @shc 5.1r08 -noextra */
int _lsfts(unsigned char *bytes, int n, short bits)
{
    short kept;
    int mask;
    int i;
    unsigned char carry;
    unsigned char high;

    kept = 8 - bits;
    if (kept != 0) {
        mask = 0xff << kept;
        carry = 0;
        for (i = n - 1; i >= 0; i--) {
            high = bytes[i] & mask;
            bytes[i] <<= bits;
            bytes[i] |= carry;
            carry = high >> kept;
        }
        if (carry != 0) {
            return 1;
        }
        return 0;
    }
}

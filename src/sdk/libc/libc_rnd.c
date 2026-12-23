/* @unit 8c10333c-8c103428 @fill 00 @shc 5.1r08 -noextra -nosize */
#define TOP_BIT 0x80

int _rnd(unsigned char *bytes, int bits)
{
    int byte_bits = 8;
    int round_up = 0;
    unsigned char *rest;
    unsigned char *last;
    unsigned char first_mask;
    unsigned char second_mask;
    unsigned char third_mask;
    unsigned char last_mask;

    rest = bytes + (bits / byte_bits);
    first_mask = TOP_BIT >> (bits % byte_bits);
    second_mask = first_mask >> 1;
    third_mask = second_mask >> 1;
    last = bytes + ((bits - 1) / byte_bits);
    last_mask = TOP_BIT >> ((bits - 1) % byte_bits);
    if (!(*rest & first_mask)) {
    } else if ((*rest & second_mask) || (*rest & third_mask)) {
        round_up = 1;
    } else if (*last & last_mask) {
        round_up = 1;
    } else {
    }
    if (round_up == 1) {
        while ((*last & last_mask) && last >= bytes) {
            *last &= ~last_mask;
            last_mask <<= 1;
            if (last_mask == 0) {
                last--;
                last_mask = 1;
            }
        }
        if (last >= bytes) {
            *last |= last_mask;
        } else {
            return 1;
        }
    }
    return 0;
}

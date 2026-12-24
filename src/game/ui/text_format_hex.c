/* @unit 8c064904-8c0649c0 @poolalign 32 -round=zero -speed */
/* Number to hexadecimal text. */

extern char g_gbr_fmt_buf[]; /* a text buffer in the GBR block */

/* Writes v in hexadecimal: width digits (0: as many as needed), leading blanks or zeros. */
void text_format_hex(unsigned v, int width, int zero)
{
    register unsigned digit;
    register int digits = width;
    register char *out = g_gbr_fmt_buf;
    register unsigned mask = 0xf0000000;
    if (width == 0)
        digits = 8;
    v <<= (8 - digits) * 4;
    while (digits > 0) {
        digit = (v & mask) >> 28;
        if (digit == 0) {
            if (digits == 1) {
                *out++ = '0';
            } else if (width) {
                if (zero)
                    *out = '0';
                else
                    *out = ' ';
                out++;
            }
        } else {
            zero = 1;
            width = 1;
            *out = digit + '0';
            if (digit >= 10)
                *out += 7;
            out++;
        }
        digits--;
        v <<= 4;
    }
    *out = 0;
}

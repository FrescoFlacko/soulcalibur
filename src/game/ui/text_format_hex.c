/* @unit 8c064904-8c0649c0 @poolalign 32 -round=zero -speed */

extern char g_gbr_fmt_buf[];      /* a text buffer in the GBR block */

/* Writes v in hexadecimal: width digits (0: as many as needed), leading blanks or zeros. */
void text_format_hex(unsigned v, int width, int zero)
{
    register unsigned d;
    register int n = width;
    register char *p = g_gbr_fmt_buf;
    register unsigned mask = 0xf0000000;
    if (width == 0) n = 8;
    v <<= (8 - n) * 4;
    while (n > 0) {
        d = (v & mask) >> 28;
        if (d == 0) {
            if (n == 1) {
                *p++ = '0';
            } else if (width) {
                if (zero) *p = '0'; else *p = ' ';
                p++;
            }
        } else {
            zero = 1;
            width = 1;
            *p = d + '0';
            if (d >= 10) *p += 7;
            p++;
        }
        n--;
        v <<= 4;
    }
    *p = 0;
}

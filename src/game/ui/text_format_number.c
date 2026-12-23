/* @unit 8c0649c0-8c06502a -round=zero -speed */

#define fabs(x) _builtin_fabsf(x)

extern int abs(int v);
extern float libc_floor(float v);
extern int sprintf(char *out, char *fmt, ...);
extern int strlen(char *s);
extern char g_gbr_fmt_buf[];      /* a text buffer in the GBR block */
extern float k_format_int_place_values[];
extern float k_format_float_ten_one[];
extern float k_format_float_decimal_places[];
extern int k_format_int_powers_of_ten[];
extern char k_str_float_overflow[], k_fmt_float_format_template[], k_fmt_float_plain[];

/* The `if (0)` lines make no code: they are matching aids that settle register choices. */

/* Writes v with prec places after the point, width characters wide. */
void text_format_float(float v, int width, int prec)
{
    register int n;
    register int places;
    register char *p;
    register int neg;
    register float rest;
    register int digits;
    register int d;
    register int started;
    unsigned sum;
    float whole;
    register float *ten;
    unsigned t;
    float w;
    register float *tenth;
    int all;
    register float x;
    char *s;
    int len;
    char *stars;
    int half;
    register int r;
    register float f;
    register float y;
    float z;
    float eps;
    char fmt[16], buf[128];

    places = prec;
    p = g_gbr_fmt_buf;
    neg = 0;
    n = width;
    rest = v;
    if (fabs(v) > 999999940.0f) {
        if (width) {
            stars = k_str_float_overflow;
            s = buf;
            if (prec) {
                width--;
            }
            sprintf(fmt, k_fmt_float_format_template, width, prec);
            sprintf(buf, fmt, v);
            len = strlen(buf);
            if (width == 0) {
                if (len > 30) {
                    len = 30;
                }
            } else {
                if (len > width + 2) {
                    s = stars;
                    len = width + 1;
                }
            }
            while (len-- > 0) {
                *p++ = *s++;
            }
            if (0) width++;
        } else {
            sprintf(p, k_fmt_float_plain, v);
            if (0) sprintf(p, k_fmt_float_plain, v);
            return;
        }
    } else {
        if (width == 0) {
            prec = 0;
            n = 9;
            places = 7;
        } else {
            n--;
            if (n - places < (v < 0.0f ? 2 : 1)) {
                places = n - 2;
                if (places < 0) places = -1;
            }
            if (places > 7) {
                places += -7;
                n += places;
                places = 7;
            } else if (places == 0) places = -1;
            n -= places;
        }
        if (v < 0.0f) {
            neg = 1;
            if (n) n--;
            v = -v;
            rest = -rest;
        }
        digits = 0;
        if (v >= 1.0f) {
            started = 0;
            ten = k_format_float_decimal_places + n;
            whole = libc_floor(v) + 0.9f;
            sum = 0;
            f = whole * *ten--;
            while (n-- > 0) {
                if (f < 0.1f) {
                    f = whole * *ten--;
                    if (width) *p++ = ' ';
                    continue;
                }
                if (!started && neg) {
                    *p++ = '-';
                    neg = 0;
                }
                x = libc_floor(f);
                f -= x;
                f *= 10.0f;
                if (digits < 7) d = (int)f;
                else if (digits == 7) d = (int)(f + 0.5f);
                else d = 0;
                if (d == 0) {
                    if (0.99999999f > f) d = 0;
                    else d = 1;
                }
                f = whole * *ten--;
                sum = sum * 10;
                t = d + sum;
                y = (float)t - libc_floor(w = f + 0.1f);
                if (y > 0.99999999f) d = (unsigned)w - sum;
                sum += d;
                if (d) {
                    if (!started && neg) {
                        *p++ = '-';
                        neg = 0;
                    }
                    if (d <= 9) {
                        d += '0';
                        *p = d;
                    } else *p = 'V';
                    p++;
                    started = 1;
                } else if (started || n == 0) {
                    if (neg) {
                        *p++ = '-';
                        neg = 0;
                    }
                    *p++ = '0';
                } else if (width) *p++ = ' ';
                digits++;
            }
        } else goto blank;
        if (digits == 0) {
        blank:
            if (width) {
                while (n > 1) {
                    *p++ = ' ';
                    n--;
                }
            }
            if (neg) *p++ = '-';
            if (n) *p++ = '0';
        }
        rest -= libc_floor(rest);
        if (places >= 0) {
            tenth = k_format_float_ten_one;
            all = 0;
            *p = '.';
            half = (int)(rest * 20.0f);
            eps = 0.000001f;
            p++;
            for (; places-- > 0 && digits < 7;) {
                z = rest * *tenth--;
                d = (int)(z + eps);
                if (d > 9) d = (int)z;
                all *= 10;
                d -= all;
                if (d >= 0) all += d;
                else d = 0;
                if (places == 0 || digits == 6) {
                    if (d < 9) {
                        r = half - d * 2;
                        d += r > 0;
                    }
                }
                if (d == 0) {
                    if (0) ;
                    *p = '0';
                } else *p = d + '0';
                p++;
                digits++;
            }
            if (prec) {
                while (places-- >= 0) *p++ = '0';
            } else *p++ = '0';
        }
    }
    *p = 0;
}

/* Writes v in decimal: width characters (0: as many as needed), leading blanks or zeros. */
void text_format_int(int v, int width, int zero)
{
    register char *p;
    register int n;
    register int neg;
    register float f;
    register int d;
    register float *ten;
    register float *one;
    register int *big;
    register int x;
    register int t;
    register float y;

    neg = 0;
    p = g_gbr_fmt_buf;
    n = width;
    f = (float)v;
    if (width == 0) {
        if (abs(v) <= 99999) n = 7;
        else n = 10;
        n += v < 0;
    }
    if (v < 0) {
        if (width) n--;
        if (zero) *p++ = '-';
        else neg = 1;
        f = -f;
        v = -v;
    }
    if (v <= 99999) {
        for (; n > 7; n--) *p++ = ' ';
        ten = (float *)((int)k_format_int_place_values + n * 4) + 8;
        one = &k_format_int_place_values[9 - n];
        while (n > 0) {
            y = *ten--;
            d = (int)(f * y + 0.00001f);
            f -= (float)d * *one++;
            if (d == 0) {
                if (n == 1) *p++ = '0';
                else if (width) {
                    if (zero) *p++ = '0';
                    else *p++ = ' ';
                }
            } else {
                zero = 1;
                width = 1;
                if (neg) {
                    neg = 0;
                    *p++ = '-';
                }
                if (d > 9) *p++ = 'V';
                else *p++ = d + '0';
            }
            n--;
        }
    } else {
        x = v;
        while (n > 10) {
            *p++ = ' ';
            n--;
        }
        big = k_format_int_powers_of_ten + n;
        while (n > 0) {
            t = *big--;
            d = x / t;
            x %= t;
            if (d == 0) {
                if (n == 1) *p++ = '0';
                else if (width) {
                    if (zero) *p++ = '0';
                    else *p++ = ' ';
                }
            } else {
                zero = 1;
                width = 1;
                if (neg) {
                    neg = 0;
                    *p++ = '-';
                }
                if (d > 9) *p++ = 'V';
                else *p++ = d + '0';
            }
            n--;
        }
    }
    *p = 0;
}

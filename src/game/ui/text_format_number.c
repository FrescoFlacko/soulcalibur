/* @unit 8c0649c0-8c06502a -round=zero -speed */
/* Number to decimal text. */

#define fabs(x) _builtin_fabsf(x)

extern int abs(int v);
extern float libc_floor(float v);
extern int sprintf(char *out, char *fmt, ...);
extern int strlen(char *s);
extern char g_gbr_fmt_buf[]; /* a text buffer in the GBR block */
extern float k_format_int_place_values[];
extern float k_format_float_ten_one[];
extern float k_format_float_decimal_places[];
extern int k_format_int_powers_of_ten[];
extern char k_str_float_overflow[], k_fmt_float_format_template[], k_fmt_float_plain[];

/* The `if (0)` lines make no code: they are matching aids that settle register choices. */

/* Writes v with prec places after the point, width characters wide. */
void text_format_float(float value, int width, int prec)
{
    register int columns;
    register int places;
    register char *out;
    register int neg;
    register float rest;
    register int digits;
    register int digit;
    register int started;
    unsigned sum;
    float whole;
    register float *ten;
    unsigned rounded;
    float w;
    register float *tenth;
    int all;
    register float x;
    char *source;
    int length;
    char *stars;
    int half;
    register int remainder;
    register float scaled;
    register float y;
    float z;
    float eps;
    char number_format[16], buffer[128];

    places = prec;
    out = g_gbr_fmt_buf;
    neg = 0;
    columns = width;
    rest = value;
    if (fabs(value) > 999999940.0f) {
        if (width) {
            stars = k_str_float_overflow;
            source = buffer;
            if (prec) {
                width--;
            }
            sprintf(number_format, k_fmt_float_format_template, width, prec);
            sprintf(buffer, number_format, value);
            length = strlen(buffer);
            if (width == 0) {
                if (length > 30) {
                    length = 30;
                }
            } else {
                if (length > width + 2) {
                    source = stars;
                    length = width + 1;
                }
            }
            while (length-- > 0) {
                *out++ = *source++;
            }
            if (0)
                width++; /* SHC regalloc barrier */
        } else {
            sprintf(out, k_fmt_float_plain, value);
            if (0)
                sprintf(out, k_fmt_float_plain, value); /* SHC regalloc barrier */
            return;
        }
    } else {
        if (width == 0) {
            prec = 0;
            columns = 9;
            places = 7;
        } else {
            columns--;
            if (columns - places < (value < 0.0f ? 2 : 1)) {
                places = columns - 2;
                if (places < 0)
                    places = -1;
            }
            if (places > 7) {
                places += -7;
                columns += places;
                places = 7;
            } else if (places == 0)
                places = -1;
            columns -= places;
        }
        if (value < 0.0f) {
            neg = 1;
            if (columns)
                columns--;
            value = -value;
            rest = -rest;
        }
        digits = 0;
        if (value >= 1.0f) {
            started = 0;
            ten = k_format_float_decimal_places + columns;
            whole = libc_floor(value) + 0.9f;
            sum = 0;
            scaled = whole * *ten--;
            while (columns-- > 0) {
                if (scaled < 0.1f) {
                    scaled = whole * *ten--;
                    if (width)
                        *out++ = ' ';
                    continue;
                }
                if (!started && neg) {
                    *out++ = '-';
                    neg = 0;
                }
                x = libc_floor(scaled);
                scaled -= x;
                scaled *= 10.0f;
                if (digits < 7)
                    digit = (int)scaled;
                else if (digits == 7)
                    digit = (int)(scaled + 0.5f);
                else
                    digit = 0;
                if (digit == 0) {
                    if (0.99999999f > scaled)
                        digit = 0;
                    else
                        digit = 1;
                }
                scaled = whole * *ten--;
                sum = sum * 10;
                rounded = digit + sum;
                y = (float)rounded - libc_floor(w = scaled + 0.1f);
                if (y > 0.99999999f)
                    digit = (unsigned)w - sum;
                sum += digit;
                if (digit) {
                    if (!started && neg) {
                        *out++ = '-';
                        neg = 0;
                    }
                    if (digit <= 9) {
                        digit += '0';
                        *out = digit;
                    } else
                        *out = 'V';
                    out++;
                    started = 1;
                } else if (started || columns == 0) {
                    if (neg) {
                        *out++ = '-';
                        neg = 0;
                    }
                    *out++ = '0';
                } else if (width)
                    *out++ = ' ';
                digits++;
            }
        } else
            goto blank;
        if (digits == 0) {
        blank:
            if (width) {
                while (columns > 1) {
                    *out++ = ' ';
                    columns--;
                }
            }
            if (neg)
                *out++ = '-';
            if (columns)
                *out++ = '0';
        }
        rest -= libc_floor(rest);
        if (places >= 0) {
            tenth = k_format_float_ten_one;
            all = 0;
            *out = '.';
            half = (int)(rest * 20.0f);
            eps = 0.000001f;
            out++;
            for (; places-- > 0 && digits < 7;) {
                z = rest * *tenth--;
                digit = (int)(z + eps);
                if (digit > 9)
                    digit = (int)z;
                all *= 10;
                digit -= all;
                if (digit >= 0)
                    all += digit;
                else
                    digit = 0;
                if (places == 0 || digits == 6) {
                    if (digit < 9) {
                        remainder = half - digit * 2;
                        digit += remainder > 0;
                    }
                }
                if (digit == 0) {
                    if (0)
                        ; /* SHC regalloc barrier */
                    *out = '0';
                } else
                    *out = digit + '0';
                out++;
                digits++;
            }
            if (prec) {
                while (places-- >= 0)
                    *out++ = '0';
            } else
                *out++ = '0';
        }
    }
    *out = 0;
}

/* Writes v in decimal: width characters (0: as many as needed), leading blanks or zeros. */
void text_format_int(int value, int width, int zero)
{
    register char *out;
    register int places;
    register int neg;
    register float rest;
    register int digit;
    register float *ten;
    register float *one;
    register int *big;
    register int x;
    register int power;
    register float y;

    neg = 0;
    out = g_gbr_fmt_buf;
    places = width;
    rest = (float)value;
    if (width == 0) {
        if (abs(value) <= 99999)
            places = 7;
        else
            places = 10;
        places += value < 0;
    }
    if (value < 0) {
        if (width)
            places--;
        if (zero)
            *out++ = '-';
        else
            neg = 1;
        rest = -rest;
        value = -value;
    }
    if (value <= 99999) {
        for (; places > 7; places--)
            *out++ = ' ';
        ten = (float *)((int)k_format_int_place_values + places * 4) + 8;
        one = &k_format_int_place_values[9 - places];
        while (places > 0) {
            y = *ten--;
            digit = (int)(rest * y + 0.00001f);
            rest -= (float)digit * *one++;
            if (digit == 0) {
                if (places == 1)
                    *out++ = '0';
                else if (width) {
                    if (zero)
                        *out++ = '0';
                    else
                        *out++ = ' ';
                }
            } else {
                zero = 1;
                width = 1;
                if (neg) {
                    neg = 0;
                    *out++ = '-';
                }
                if (digit > 9)
                    *out++ = 'V';
                else
                    *out++ = digit + '0';
            }
            places--;
        }
    } else {
        x = value;
        while (places > 10) {
            *out++ = ' ';
            places--;
        }
        big = k_format_int_powers_of_ten + places;
        while (places > 0) {
            power = *big--;
            digit = x / power;
            x %= power;
            if (digit == 0) {
                if (places == 1)
                    *out++ = '0';
                else if (width) {
                    if (zero)
                        *out++ = '0';
                    else
                        *out++ = ' ';
                }
            } else {
                zero = 1;
                width = 1;
                if (neg) {
                    neg = 0;
                    *out++ = '-';
                }
                if (digit > 9)
                    *out++ = 'V';
                else
                    *out++ = digit + '0';
            }
            places--;
        }
    }
    *out = 0;
}

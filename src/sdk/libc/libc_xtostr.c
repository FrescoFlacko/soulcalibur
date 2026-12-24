/* @unit 8c1019e0-8c102148 @fill 00 @shc 5.1r08 -noextra -fpu=mixed -nosize */
enum {
    LEFT = 2,
    ALTERNATE = 4,
    PLUS = 8,
    SPACE = 16,
    SHORTEST = 32
};
typedef struct {
    signed char flags;
    char pad;
    short unused2;
    int width;
    int precision;
    int length;
    char *prefix_end;
    char *text;
    char *suffix;
    int prefix_zeros;
    int zeros;
    int suffix_zeros;
    int spaces;
} FormatSpec;

// Like va_arg in the compiler's <stdarg.h>, this steps over the padding after a
// type whose size isn't a multiple of four.
#define PADDED_SIZE(type) (((sizeof(type) / 4U) + 1U) * 4U)
#define va_arg(ap, type)                                                                     \
    ((ap) = (int)((ap) + sizeof(type)) & 3 ? (ap) + PADDED_SIZE(type) : (ap) + sizeof(type), \
     *(type *)((int)((ap) - sizeof(type)) & 3 ? (ap)-PADDED_SIZE(type) : (ap) - sizeof(type)))

extern unsigned long strlen(const char *text);
extern int _xti(long double value, int digits, unsigned char *integer, int *scale,
                signed char *sign);
extern void _its(const unsigned char *value, char *digits, int n);
void decimal_apply_digit_carry(char *digits, int index);

#define KEEPS_ZEROS(flags) (!((flags)&SHORTEST) || !(!((flags)&SHORTEST) || !((flags)&ALTERNATE)))
#define PAD_FIELD()                                                                 \
    if ((*start == '+' || *start == '-' || *start == ' ') && spec->width > count && \
        spec->pad == '0') {                                                         \
        spec->prefix_end = prefix_end;                                              \
        spec->prefix_zeros = spec->width - count;                                   \
        spec->spaces = 0;                                                           \
    } else if (spec->width > count) {                                               \
        spec->spaces = spec->width - count;                                         \
    } else {                                                                        \
        spec->spaces = 0;                                                           \
    }

void _xtostr(char **arguments, char *text, int conversion, FormatSpec *spec)
{
    unsigned char integer[8];
    char digits[32];
    signed char sign;
    int scale;
    char *start;
    long double value;
    char *prefix_end;
    char *first_digit;
    char *front;
    char *back;
    char *end;
    int digit_count;
    int count;
    int i;
    int first;
    int length;
    int kind;
    int place;
    char sign_flags;
    char swapped;

    value = va_arg(*arguments, float);
    if (spec->precision == -1) {
        spec->precision = 6;
    }
    start = text;
    digits[0] = '0';
    if (value != 0.0L) {
        kind = _xti(value, 17, integer, &scale, &sign);
        if (kind) {
            *text = '\0';
            if (spec->precision > spec->width) {
                spec->spaces = spec->precision;
            } else {
                spec->spaces = spec->width;
            }
            switch (kind) {
            case 1:
                spec->pad = '+';
                break;
            case -1:
                spec->pad = '-';
                break;
            default:
                spec->pad = '*';
                break;
            }
            return;
        }
        _its(integer, digits + 1, 17);
    } else {
        sign = 1;
        digits[1] = '\0';
    }
    for (digit_count = 1; digits[digit_count] == '0'; digit_count++)
        ;
    if (digit_count > 1) {
        length = strlen(digits + digit_count);
        scale += digit_count - 1;
        for (i = 1; i <= length; i++, digit_count++) {
            digits[i] = digits[digit_count];
        }
        digits[i] = '\0';
    }
    digit_count = strlen(first_digit = digits + 1);
    back = first_digit + digit_count;
    back--;
    for (i = 0, front = first_digit; i < digit_count / 2; i++) {
        swapped = *front;
        *front = *back;
        *back = swapped;
        back--;
        front++;
    }
    if (digit_count == 0) {
        digit_count = 1;
        *first_digit = '0';
        scale = 0;
    }
    if (conversion == 'g' || conversion == 'G') {
        spec->flags = spec->flags | SHORTEST;
        place = scale + digit_count - 1;
        if (place < -4 || place > spec->precision) {
            conversion = conversion - 2;
        } else {
            conversion = 'f';
        }
    }
    if (sign == 1) {
        sign_flags = spec->flags & (PLUS | SPACE);
        switch (sign_flags) {
        case PLUS:
            *text++ = '+';
            break;
        case SPACE:
            *text++ = ' ';
            break;
        }
    } else {
        *text++ = '-';
    }
    prefix_end = start + 1;
    if (conversion == 'f') {
        if (scale >= 0) {
            for (i = 0, front = first_digit; i < digit_count; i++) {
                *text++ = *front++;
            }
            spec->text = text;
            spec->zeros = scale;
            count = 0;
            if ((!(spec->flags & SHORTEST) && spec->precision > 0) || (spec->flags & ALTERNATE)) {
                *text++ = '.';
                count++;
            }
            if (KEEPS_ZEROS(spec->flags)) {
                spec->suffix = text;
                spec->suffix_zeros = spec->precision;
                count += spec->precision;
            }
            count += scale;
            count += digit_count;
            PAD_FIELD();
        } else {
            scale += digit_count;
            place = scale + spec->precision;
            if (place < digit_count && place >= 0) {
                decimal_apply_digit_carry(digits, place + 1);
            }
            if (scale > 0) {
                if (digits[0] == '0') {
                    i = 1;
                    first = 1;
                } else {
                    digit_count++;
                    i = 0;
                    first = 0;
                    scale++;
                }
                count = 0;
                while (scale > 0) {
                    *text++ = digits[i];
                    i++;
                    scale--;
                    count++;
                }
                *text++ = '.';
                count++;
                while (i - first < digit_count && spec->precision > 0) {
                    *text++ = digits[i++];
                    spec->precision--;
                    count++;
                }
                if (KEEPS_ZEROS(spec->flags)) {
                    count += spec->precision;
                    spec->text = text;
                    spec->zeros = spec->precision;
                } else {
                    if (text[-1] == '0') {
                        while (text[-1] == '0') {
                            text--;
                            count--;
                        }
                    }
                }
                if (!(spec->flags & ALTERNATE) && text[-1] == '.' &&
                    (spec->zeros == 0 || (spec->flags & SHORTEST))) {
                    count = count - spec->zeros - 1;
                    text--;
                    spec->zeros = 0;
                    spec->text = start;
                }
                PAD_FIELD();
                if (spec->text == start) {
                    spec->text = spec->prefix_end;
                }
            } else {
                if (digits[0] == '0') {
                    i = 1;
                    first = 1;
                } else {
                    i = 0;
                    first = 0;
                    scale++;
                    digit_count++;
                }
                if (scale > 0) {
                    i = 1;
                    *text++ = digits[0];
                } else {
                    *text++ = '0';
                }
                count = 1;
                *text++ = '.';
                count++;
                if (scale < 0) {
                    spec->text = text;
                    if (spec->precision > -scale) {
                        spec->zeros = -scale;
                        count -= scale;
                    } else {
                        spec->zeros = spec->precision;
                        count += spec->precision;
                    }
                    spec->precision += scale;
                }
                while (i - first < digit_count && spec->precision > 0) {
                    *text++ = digits[i++];
                    spec->precision--;
                    count++;
                }
                if (KEEPS_ZEROS(spec->flags)) {
                    if (spec->precision > 0) {
                        spec->suffix = text;
                        spec->suffix_zeros = spec->precision;
                        count += spec->precision;
                    }
                } else {
                    if (text[-1] == '0') {
                        while (text[-1] == '0') {
                            text--;
                            count--;
                        }
                    }
                }
                if (!(spec->flags & ALTERNATE) && text[-1] == '.' &&
                    ((spec->zeros == 0 && spec->suffix_zeros == 0) || (spec->flags & SHORTEST))) {
                    count = count - spec->zeros - spec->suffix_zeros - 1;
                    text--;
                    spec->suffix_zeros = 0;
                    spec->zeros = 0;
                    spec->text = start;
                    spec->suffix = 0;
                }
                PAD_FIELD();
                if (spec->text == start) {
                    spec->text = spec->prefix_end;
                }
            }
        }
    } else {
        if (spec->precision + 1 < digit_count) {
            decimal_apply_digit_carry(digits, spec->precision + 2);
        }
        if (digits[0] == '0') {
            first = 1;
        } else {
            first = 0;
            scale--;
            digit_count++;
        }
        scale += digit_count - first;
        count = 1;
        *text++ = digits[first];
        *text++ = '.';
        count++;
        i = first + 1;
        while (i <= digit_count && spec->precision > 0) {
            *text++ = digits[i];
            count++;
            i++;
            spec->precision--;
        }
        if (KEEPS_ZEROS(spec->flags)) {
            spec->text = text;
            spec->zeros = spec->precision;
            count = count + spec->precision;
        } else {
            if (text[-1] == '0') {
                while (text[-1] == '0') {
                    text--;
                    count--;
                }
            }
        }
        if (!(spec->flags & ALTERNATE) && text[-1] == '.' &&
            (spec->zeros == 0 || (spec->flags & SHORTEST))) {
            count = count - spec->zeros - 1;
            text--;
            spec->text = start;
            spec->zeros = 0;
        }
        if (conversion == 'e') {
            *text++ = 'e';
        } else {
            *text++ = 'E';
        }
        count++;
        if (scale >= 0) {
            *text++ = '+';
        } else {
            *text++ = '-';
            scale = -scale;
        }
        count++;
        if (scale >= 100) {
            text += 2;
            count += 3;
        } else {
            *text++ = '0';
            *text = '0';
            count = count + 2;
        }
        end = text + 1;
        while (scale > 0) {
            *text-- = scale % 10 + '0';
            scale = scale / 10;
        }
        text = end;
        PAD_FIELD();
        if (spec->text == start) {
            spec->text = spec->prefix_end;
        }
    }
    *text = '\0';
}

void decimal_apply_digit_carry(char *digits, int index)
{
    char *place = digits + index;
    char *cursor;
    char *walk;
    char *saved;

    if (*place > '4') {
        cursor = &digits[--index];
        *place = '0';
        saved = cursor;
        (*cursor)++;
        // Taking its address keeps saved on the stack, as in the original.
        cursor = *&saved;
        walk = cursor;
        while (walk > digits) {
            if (*walk > '9') {
                *cursor -= 10;
                cursor[-1] += 1;
            }
            cursor--;
            walk--;
        }
        if (digits[1] > '9') {
            digits[1] -= 10;
            digits[0]++;
        }
    }
}

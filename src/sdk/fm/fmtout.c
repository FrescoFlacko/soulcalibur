/* @unit 8c0ff9b8-8c100384 @fill 00 @shc 5.1r08 -noextra -nosize */
/* C runtime output conversion: the formatter under sprintf and vsprintf. The
   structure follows the Sonic Adventure decompilation's _fmtout.c, checked against this ROM. */
typedef unsigned int u32;
/* where the text goes */
enum {
    TO_STREAM,
    TO_STRING
};
/* FormatSpec flags */
enum {
    STOP = 1, /* invalid directive: the output ends */
    LEFT = 2,
    ALTERNATE = 4,
    PLUS = 8,
    SPACE = 16
};
typedef struct {
    int buffer_state[4];
    signed char flags;
} Stream;
typedef struct {
    int mode;
    void *destination;
    int count;
    int (*put)(int c, Stream *stream);
} FormatOutput;
/* a directive and the zeros and padding its text needs */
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
#define va_arg(ap, type)                                                                  \
    ((ap) = (int)((ap) + sizeof(type)) % 4U ? (ap) + (((sizeof(type) / 4U) + 1U) * 4U)    \
                                            : (ap) + sizeof(type),                        \
     *(type *)((int)((ap) - sizeof(type)) % 4U ? (ap) - (((sizeof(type) / 4U) + 1U) * 4U) \
                                               : (ap) - sizeof(type)))
extern const unsigned char _ctype[]; /* character classes; 4 is a digit */
extern volatile int _errno; /* errno */
extern u32 strlen(const char *text);
extern void *mem_copy_aligned(void *to, const void *from, u32 bytes); /* memcpy */
extern void _xtostr(char **arguments, char *text, int conversion, FormatSpec *parts);
void runtime_format_integer_digits(int value, char *out, int conversion, FormatSpec *spec);
void formatter_stream_write_bytes(const char *text, int length, FormatOutput *output);
void buffer_clear_if_status_one(FormatOutput *output);
int formatter_stream_file_error(FormatOutput *output);

int _fmtout(int mode, int (*put)(int c, Stream *stream), void *destination, const char *format,
            char *arguments)
{
    FormatOutput output_storage;
    FormatSpec parts_storage;
    char buffer[128];
    char *buffer_start;
    int length;
    char zero;
    char *text;
    const char *end;
    int *count_target;
    int digit;
    int emitted;
    int segment;
    int fpscr;
    FormatOutput *output = &output_storage;
    FormatSpec *parts = &parts_storage;

    output->mode = TO_STREAM;
    output->destination = 0;
    output->count = 0;
    parts->flags = 0;
    parts->pad = 0;
    parts->unused2 = 0;
    parts->width = 0;
    parts->precision = 0;
    parts->prefix_end = 0;
    parts->text = 0;
    parts->suffix = 0;
    parts->prefix_zeros = 0;
    parts->zeros = 0;
    parts->suffix_zeros = 0;
    parts->spaces = 0;
    if (mode == TO_STREAM) {
        if (destination == 0) {
            _errno = 1106;
            return -1;
        }
        if (!(((Stream *)destination)->flags & (1 | 2 | 4))) {
            _errno = 1300;
            return -1;
        }
        if (!(((Stream *)destination)->flags & 4) && (((Stream *)destination)->flags & 1)) {
            _errno = 1302;
            return -1;
        }
        if (0) { /* SHC regalloc barrier */
            mode = (int)put;
        }
        output->put = put;
    }
    output->mode = mode;
    output->destination = destination;
    output->count = 0;
    parts->flags = 0;
    zero = '0';
    if (formatter_stream_file_error(output)) {
        return -1;
    }
    buffer_start = &buffer[0];
    while (*format && !formatter_stream_file_error(output) && !(parts->flags & STOP)) {
        if (*format == '%') {
            format++;
            parts->flags = 0;
            parts->prefix_end = buffer;
            parts->text = buffer;
            parts->suffix = 0;
            parts->prefix_zeros = 0;
            parts->zeros = 0;
            parts->suffix_zeros = 0;
            parts->spaces = 0;
            while (*format == '-' || *format == '+' || *format == ' ' || *format == '#') {
                switch (*format) {
                case '-':
                    parts->flags |= LEFT;
                    break;
                case '+':
                    parts->flags |= PLUS;
                    break;
                case ' ':
                    if (!(parts->flags & PLUS)) {
                        parts->flags |= SPACE;
                    }
                    break;
                case '#':
                    parts->flags |= ALTERNATE;
                    break;
                }
                format++;
            }
            parts->pad = ' ';
            if (*format == '0') {
                parts->pad = '0';
                format++;
            }
            parts->width = 0;
            if (*format == '*') {
                parts->width = va_arg(arguments, int);
                if (parts->width < 0) {
                    parts->flags |= LEFT;
                    parts->width = -(unsigned int)parts->width;
                }
                if (parts->width > 512) {
                    parts->flags |= STOP;
                    _errno = 1304;
                }
                format++;
            }
            if (_ctype[(unsigned char)*format] & 4) {
                parts->width = 0;
                while (_ctype[(unsigned char)*format] & 4) {
                    digit = *format - '0';
                    if ((512 - digit) / 10 >= parts->width) {
                        parts->width = (parts->width * 10) + digit;
                    } else {
                        parts->flags |= STOP;
                        _errno = 1304;
                    }
                    format++;
                }
            }
            parts->precision = -1;
            if (*format == '.') {
                if (*++format == '*') {
                    parts->precision = va_arg(arguments, int);
                    if (parts->precision < 0) {
                        parts->precision = -1;
                    }
                    if (parts->precision > 512) {
                        parts->flags |= STOP;
                        _errno = 1304;
                    }
                    format++;
                }
                if (_ctype[(unsigned char)*format] & 4) {
                    parts->precision = 0;
                    while (_ctype[(unsigned char)*format] & 4) {
                        digit = *format - '0';
                        if ((512 - digit) / 10 >= parts->precision) {
                            parts->precision = (parts->precision * 10) + digit;
                        } else {
                            parts->flags |= STOP;
                            _errno = 1304;
                        }
                        format++;
                    }
                }
            }
            parts->length = ' ';
            if (*format == 'h' || *format == 'l' || *format == 'L') {
                parts->length = (int)*format;
                format++;
            }
            switch (*format) {
            case 'd':
            case 'i':
            case 'o':
            case 'u':
            case 'x':
            case 'X': {
                long value;

                if (parts->length == 'l') {
                    value = va_arg(arguments, long);
                } else if (parts->length == 'h') {
                    if (*format == 'u' || *format == 'X' || *format == 'x' || *format == 'o') {
                        value = (unsigned short)va_arg(arguments, int);
                    } else {
                        value = (short)va_arg(arguments, int);
                    }
                } else {
                    if (*format == 'u' || *format == 'X' || *format == 'x' || *format == 'o') {
                        value = va_arg(arguments, unsigned int);
                    } else {
                        value = va_arg(arguments, int);
                    }
                }
                if (parts->precision == -1) {
                    parts->precision = 1;
                }
                runtime_format_integer_digits(value, buffer, *format, parts);
                text = buffer;
                length = strlen(text);
                break;
            }
            case 'f':
            case 'e':
            case 'E':
            case 'g':
            case 'G':
                _xtostr(&arguments, buffer, *format, parts);
                fpscr = _builtin_get_fpscr();
                fpscr = fpscr & ~0x80000;
                _builtin_set_fpscr(fpscr);
                text = buffer;
                length = strlen(text);
                break;
            case 'c':
                *buffer_start = va_arg(arguments, int);
                text = buffer;
                length = 1;
                parts->text = buffer;
                parts->zeros = 0;
                parts->spaces = (int)((unsigned int)parts->width - 1);
                break;
            case 's':
                text = va_arg(arguments, char *);
                length = strlen(text);
                if (parts->precision != -1 && parts->precision < length) {
                    length = parts->precision;
                }
                parts->text = buffer;
                parts->zeros = 0;
                parts->spaces = (int)((unsigned int)parts->width - length);
                break;
            case 'p': {
                long value = (long)va_arg(arguments, void *);

                if (parts->precision == -1) {
                    parts->precision = 1;
                }
                runtime_format_integer_digits(value, buffer, 'x', parts);
                text = buffer;
                length = strlen(text);
                break;
            }
            case 'n':
                count_target = va_arg(arguments, int *);
                *count_target = output->count;
                break;
            case '%':
                *buffer_start = '%';
                text = buffer;
                length = 1;
                parts->text = buffer;
                parts->zeros = 0;
                parts->spaces = (int)((unsigned int)parts->width - 1);
                break;
            default:
                _errno = 1304;
                parts->flags |= STOP;
                break;
            }
            if (*format != 'n' && !(parts->flags & STOP)) {
                if (!(parts->flags & LEFT) && parts->spaces > 0) {
                    while (parts->spaces > 0) {
                        formatter_stream_write_bytes(&parts->pad, 1, output);
                        parts->spaces--;
                    }
                }
                if (parts->prefix_zeros == 0 && parts->zeros == 0 && parts->suffix_zeros == 0) {
                    formatter_stream_write_bytes(text, length, output);
                } else {
                    segment = parts->prefix_end - text;
                    emitted = segment;
                    if (segment > 0) {
                        formatter_stream_write_bytes(text, segment, output);
                    }
                    while (parts->prefix_zeros > 0) {
                        formatter_stream_write_bytes(&zero, 1, output);
                        parts->prefix_zeros--;
                    }
                    segment = parts->text - parts->prefix_end;
                    emitted += segment;
                    if (segment > 0) {
                        formatter_stream_write_bytes(parts->prefix_end, segment, output);
                    }
                    while (parts->zeros > 0) {
                        formatter_stream_write_bytes(&zero, 1, output);
                        parts->zeros--;
                    }
                    formatter_stream_write_bytes(parts->text, length - emitted, output);
                    while (parts->suffix_zeros > 0) {
                        formatter_stream_write_bytes(&zero, 1, output);
                        parts->suffix_zeros--;
                    }
                }
                if ((parts->flags & LEFT) && parts->spaces > 0) {
                    while (parts->spaces > 0) {
                        formatter_stream_write_bytes(&parts->pad, 1, output);
                        parts->spaces--;
                    }
                }
            }
            format++;
        } else {
            for (end = format; *end != '\0' && *end != '%'; end++) {
            }
            formatter_stream_write_bytes(format, end - format, output);
            format = end;
        }
    }
    buffer_clear_if_status_one(output);
    return output->count;
}

void runtime_format_integer_digits(int value, char *out, int conversion, FormatSpec *spec)
{
    char *start;
    u32 base;
    u32 u;
    unsigned char zero;
    int c;

    start = out;
    zero = 0;
    *start = zero;
    switch (conversion) {
    case 'd':
    case 'i':
    case 'u':
        base = 10;
        break;
    case 'o':
        base = 8;
        break;
    case 'x':
    case 'X':
        base = 16;
        break;
    }
    if ((conversion == 'd' || conversion == 'i') && value < 0)
        u = 0u - (u32)value;
    else
        u = value;
    {
        char buf[12];
        int n, len, total, i;
        n = zero;
        len = zero;
        if (u == 0 && spec->precision != 0) {
            buf[0] = '0';
            n = 1;
        } else {
            if (u > 0)
                do {
                    buf[n] = u % base;
                    if (buf[n] <= 9)
                        buf[n] += 48;
                    else {
                        if (conversion == 'x')
                            buf[n] += 87;
                        else
                            buf[n] += 55;
                    }
                    u = u / base;
                    n++;
                } while (u > 0);
        }
        if (spec->flags & 4) {
            switch (conversion) {
            case 'o':
                if (value != 0)
                    buf[n++] = '0';
                break;
            case 'x':
            case 'X':
                if (value != 0) {
                    *out++ = '0';
                    *out++ = conversion;
                    len = 2;
                }
                break;
            }
        }
        len += n;
        {
            int digit_count = n;
            if ((conversion == 'd' || conversion == 'i') && (spec->precision != 0 || value != 0)) {
                if (value >= 0) {
                    if (spec->flags & 8) {
                        len++;
                        *out++ = '+';
                    } else if (spec->flags & 16) {
                        len++;
                        *out++ = ' ';
                    }
                } else {
                    len++;
                    *out++ = '-';
                }
            }
            {
                char *after_sign = start + 1;
                if ((c = *start) == '+' || c == '-' || c == ' ')
                    spec->text = after_sign;
                else if (spec->flags & 4) {
                    switch (conversion) {
                    case 'X':
                    case 'x':
                        spec->text = start + 2;
                        break;
                    case 'o':
                        spec->text = after_sign;
                        break;
                    default:
                        break;
                    }
                } else
                    spec->text = start;
            }
            if (spec->precision > len) {
                total = spec->precision;
                spec->zeros = spec->precision - len;
            } else {
                total = len;
                spec->zeros = zero;
            }
            c = *start;
            if (c == '+' || c == '-' || c == ' ') {
                if (spec->width <= total)
                    goto no_spaces;
                if (spec->pad == '0') {
                    spec->zeros += spec->width - total;
                    spec->spaces = zero;
                    goto write_digits;
                }
            }
            if (spec->width > total)
                spec->spaces = spec->width - total;
            else {
            no_spaces:
                spec->spaces = zero;
            }
        write_digits:
            i = digit_count - 1;
            if (i >= 0)
                do {
                    *(out++) = buf[i--];
                } while (i >= 0);
            *out = zero;
        }
    }
}

void formatter_stream_write_bytes(const char *text, int length, FormatOutput *output)
{
    int i;

    if (output->mode == TO_STRING) {
        mem_copy_aligned(output->destination, text, length);
        output->destination = (char *)output->destination + length;
        output->count += length;
    } else {
        for (i = 0; i < length; i++) {
            if (output->put(*text++, output->destination) == -1) {
                return;
            }
            output->count++;
        }
    }
}

void buffer_clear_if_status_one(FormatOutput *output)
{
    if (output->mode == TO_STRING) {
        *(char *)output->destination = '\0';
    }
}

int formatter_stream_file_error(FormatOutput *output)
{
    if (output->mode == TO_STRING) {
        return 0;
    }
    return ((Stream *)output->destination)->flags & 0x40;
}

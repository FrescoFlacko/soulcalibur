/* @unit 8c100c2c-8c100ef0 @fill 00 @shc 5.1r08 -noextra -macsave=1 -nosize */
#define CTYPE_UPPER 1
#define CTYPE_DIGIT 4
#define CTYPE_ALNUM 7
#define CTYPE_SPACE 0x40
#define CTYPE(c) (_ctype[(int)(c)&0xff])
#define LOWER(c) ((CTYPE(c) & CTYPE_UPPER) ? (c) + 32 : (c))
extern const unsigned char _ctype[];
extern int _errno;
extern int _strchek(char *text, char *start);

long strtol(char *text, char **end, int base)
{
    char *start;
    long result;
    int negative;
    char limit;
    int overflow;
    unsigned long value;
    int digit;

    result = 0;
    negative = 0;
    start = text;
    while (CTYPE(*text) & CTYPE_SPACE) {
        text++;
        if (_strchek(text, start)) {
            return 0;
        }
    }
    if (*text == '+' || *text == '-') {
        if (*text == '-') {
            negative = 1;
        }
        text++;
        if (_strchek(text, start)) {
            return 0;
        }
    }
    if (base == 0) {
        if (*text == '0') {
            text++;
            if (_strchek(text, start)) {
                return 0;
            }
            if (LOWER(*text) == 'x') {
                text++;
                if (_strchek(text, start)) {
                    return 0;
                }
                base = 16;
            } else {
                base = 8;
            }
        } else {
            base = 10;
        }
    } else if (base == 16) {
        if (*text == '0') {
            text++;
            if (LOWER(*text) == 'x') {
                text++;
            }
            if (_strchek(text, start)) {
                return 0;
            }
        }
    }
    if (base >= 2 && base <= 36) {
        if (base > 10) {
            limit = base + 86;
        } else {
            limit = base + 47;
        }
        if ((CTYPE(*text) & CTYPE_ALNUM) && LOWER(*text) <= limit) {
            while (*text == '0') {
                text++;
                if (_strchek(text, start)) {
                    return 0;
                }
            }
            overflow = 0;
            value = 0;
            while ((CTYPE(*text) & CTYPE_ALNUM) && LOWER(*text) <= limit) {
                if (!overflow) {
                    if (CTYPE(*text) & CTYPE_DIGIT) {
                        digit = *text - '0';
                    } else {
                        digit = LOWER(*text) - 87;
                    }
                    if (value > (unsigned long)(negative - digit + 0x7fffffff) / base) {
                        overflow = 1;
                    } else {
                        value = value * base + digit;
                    }
                }
                text++;
                if (_strchek(text, start)) {
                    return 0;
                }
            }
            if (!overflow) {
                if (negative) {
                    value = -value;
                }
                result = value;
            } else {
                _errno = 1100;
                if (!negative) {
                    result = 0x7fffffff;
                } else {
                    result = 0x80000000;
                }
            }
        }
        if (LOWER(*text) == 'u') {
            text++;
            if (LOWER(*text) == 'l') {
                text++;
            }
        }
        if (LOWER(*text) == 'l') {
            text++;
            if (LOWER(*text) == 'u') {
                text++;
            }
        }
        if (_strchek(text, start)) {
            return 0;
        }
    } else {
        _errno = 1200;
    }
    if (end) {
        *end = text;
    }
    return result;
}

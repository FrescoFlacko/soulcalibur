/* @unit 8c064874-8c0648f6 -round=zero -speed */

/* Reads a hexadecimal number and moves the pointer past it and a slash. */
unsigned text_parse_hex(char **text)
{
    unsigned n = 0;
    char *s = *text;
    unsigned c = *s;
    if (c >= 'a' && c <= 'f') c -= 32;
    while (c >= '0' && c <= 'F' && (c <= '9' || c >= 'A')) {
        if (c >= 'A') c -= 'A' - 10;
        else c -= '0';
        n = (n << 4) + c;
        s++; c = *s;
        if (c >= 'a' && c <= 'f') c -= 32;
    }
    if (c == '/') s++;
    *text = s;
    return n;
}

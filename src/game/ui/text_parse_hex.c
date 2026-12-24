/* @unit 8c064874-8c0648f6 -round=zero -speed */

/* Reads a hexadecimal number and moves the pointer past it and a slash. */
unsigned text_parse_hex(char **text)
{
    unsigned value = 0;
    char *next = *text;
    unsigned digit = *next;
    if (digit >= 'a' && digit <= 'f')
        digit -= 32;
    while (digit >= '0' && digit <= 'F' && (digit <= '9' || digit >= 'A')) {
        if (digit >= 'A')
            digit -= 'A' - 10;
        else
            digit -= '0';
        value = (value << 4) + digit;
        next++;
        digit = *next;
        if (digit >= 'a' && digit <= 'f')
            digit -= 32;
    }
    if (digit == '/')
        next++;
    *text = next;
    return value;
}

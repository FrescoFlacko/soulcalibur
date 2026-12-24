/* @unit 8c0fefec-8c0feffc @fill 00 @shc 5.1r08 -noextra */
int strlen(int string)
{
    int length = 0;
    while (*(signed char *)string++)
        ++length;
    return length;
}

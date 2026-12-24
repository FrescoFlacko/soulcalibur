/* @unit 8c10278c-8c1027ac @fill 00 @shc 5.1r08 -noextra */
/* manual: Scan a signed length, stopping at the first nonzero byte. */
int _allzero(const unsigned char *value, int size)
{
    int i;
    for (i = 0; i < size; ++i)
        if (value[i])
            return 0;
    return 1;
}

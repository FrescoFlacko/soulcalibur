/* @unit 8c233a38-8c233a48 @shc 5.1r08 -noextra */
void njMemCopy4(void *dst, const void *src, long num)
{
    do {
        switch (*(unsigned long *)dst = *(const unsigned long *)src) {
        }
        src = (const unsigned long *)src + 1;
        dst = (unsigned long *)dst + 1;
    } while (--num != 0);
}

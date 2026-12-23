/* @unit 8c233a58-8c233a68 @fill nop:00 @shc 5.1r08 -noextra */
void njMemCopy(void *dst, const void *src, long num)
{
    do {
        switch (*(signed char *)dst = *(const signed char *)src) {
        }
        src = (const signed char *)src + 1;
        dst = (signed char *)dst + 1;
    } while (--num != 0);
}

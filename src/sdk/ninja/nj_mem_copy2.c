/* @unit 8c233a48-8c233a58 @shc 5.1r08 -noextra */
void njMemCopy2(void *dst, const void *src, long num)
{
    do {
        switch (*(short *)dst = *(const short *)src) {
        }
        src = (const short *)src + 1;
        dst = (short *)dst + 1;
    } while (--num != 0);
}

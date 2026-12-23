/* @unit 8c23c03e-8c23c04e @shc 5.1r08 -noextra */
/* Kamui: copy size / 4 longs. kmiMemCopy8 branches here when its arguments
   are not all multiples of 8. The empty switch keeps the word in R0.  */
typedef unsigned long KMDWORD;

void kmiMemCopy4(KMDWORD *dst, const KMDWORD *src, KMDWORD size)
{
    size >>= 2;
    do {
        switch (*dst = *src++) {
        }
        dst++;
    } while (--size);
}

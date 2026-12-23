/* @unit 8c103510-8c1035dc @fill 00 @shc 5.1r08 -noextra -macsave=1 */
extern void _add(unsigned char *to, const unsigned char *from, int n);
extern void _mvsto2b(unsigned char *bytes, const unsigned short *half);
typedef unsigned long size_t;
extern void *mem_copy_aligned(void *s1, const void *s2, size_t n); /* memcpy */
extern void *memset(void *s, int c, size_t n);
void _mult(const unsigned char *a, const unsigned char *b,
           unsigned char *product);

void _mult(const unsigned char *a, const unsigned char *b,
           unsigned char *product)
{
    short i;
    short j;
    unsigned short partial;
    unsigned char row[16];
    unsigned short term;
    memset(product, 0, 16);
    for (i = 7; i >= 0; --i) {
        if (b[i] != 0) {
            memset(row, 0, 16);
            for (j = 7; j >= 0; --j) {
                term = a[j] * b[i];
                partial = *(row + i + j + 1);
                partial += term;
                _mvsto2b(row + i + j, &partial);
            }
            if (i == 7) {
                mem_copy_aligned(product + i, row + i, 9);
            } else {
                _add(product + i, row + i, 9);
            }
        }
    }
}

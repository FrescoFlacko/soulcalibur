/* @unit 8c102be0-8c102c04 @fill 00 @shc 5.1r08 -noextra */
extern int mem_copy_aligned(int, int, int); /* memcpy */
extern unsigned char runtime_pow5_table[];

int _pow5(int index, int result)
{
    return mem_copy_aligned(result, ((index << 2) << 1) + (int)runtime_pow5_table, 8);
}

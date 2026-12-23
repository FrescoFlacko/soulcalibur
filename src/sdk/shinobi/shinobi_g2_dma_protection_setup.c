/* @unit 8c101410-8c101448 @fill 00 @shc 5.1r08 -noextra */
typedef unsigned int U32;
extern U32 syG2DmaProtect;

int syG2DmaSetProtect(unsigned int start, unsigned int end)
{
    U32 upper = (start & 0x07f00000) >> 20;
    U32 lower = (end & 0x07f00000) >> 20;
    /* SHC shares the packed value when both stores spell out the expression. */
    *(volatile U32 *)0xa05f78bc = ((upper << 8) | lower) | 0x46590000;
    syG2DmaProtect = ((upper << 8) | lower) | 0x46590000;
    return 0;
}

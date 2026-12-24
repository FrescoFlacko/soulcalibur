/* @unit 8c101448-8c10148c @fill 00 @shc 5.1r08 -noextra */
/* syG2DmaSuspendAll (shinobi): suspend every G2 DMA channel and set the global suspend flag to 1. */
typedef unsigned int U32;
typedef struct {
    U32 words[13];
} G2Channel;
typedef struct {
    U32 reserved;
    G2Channel channel[4];
} G2Work;
/* g2_work */
extern G2Work *sygG2WrkPtr;
/* g2 suspended flag */
extern U32 sygG2DmaSuspendAll;
extern int syG2DmaSuspend(G2Channel *);

int syG2DmaSuspendAll(void)
{
    unsigned int offset;
    G2Channel *ch;
    for (offset = 0; offset < 0xd0; offset += 0x34) {
        ch = (G2Channel *)((char *)sygG2WrkPtr->channel + offset);
        syG2DmaSuspend(ch);
    }
    sygG2DmaSuspendAll = 1;
    return 0;
}

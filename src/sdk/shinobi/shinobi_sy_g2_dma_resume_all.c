/* @unit 8c1013cc-8c101410 @fill 00 @shc 5.1r08 -noextra */
/* syG2DmaResumeAll (shinobi): resume every G2 DMA channel and set the global suspend flag to 0. */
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
extern int syG2DmaResume(G2Channel *);

int syG2DmaResumeAll(void)
{
    unsigned int offset;
    G2Channel *ch;
    for (offset = 0; offset < 0xd0; offset += 0x34) {
        ch = (G2Channel *)((char *)sygG2WrkPtr->channel + offset);
        syG2DmaResume(ch);
    }
    sygG2DmaSuspendAll = 0;
    return 0;
}

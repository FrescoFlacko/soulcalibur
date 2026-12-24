/* @unit 8c0ff498-8c0ff660 @fill 00 @shc 5.1r13 -noextra */
/* syG2SysInit (shinobi): place and clear the G2 work block, reset the four DMA channels, open the protection window and hook the transfer-end interrupts. */
typedef unsigned int U32;
typedef unsigned char U8;
typedef struct {
    int id;
    int state[5];
    int mode;
    int count[2];
    U32 handler;
    int status[3];
} G2Channel;
typedef struct {
    U32 registers;
    G2Channel channel[4];
    int enabled;
    U32 suspended;
    int pending[4];
    int done[4];
    int error[4];
    int total[2];
} G2Work;
/* g2_work */
extern G2Work *sygG2WrkPtr;
/* g2 suspended flag */
extern int sygG2DmaSuspendAll;
/* the work block, before alignment */
extern U8 sygG2WrkImg[];
extern void *memset(void *, int, unsigned int);
extern int syG2DmaReset(G2Channel *);
extern int syG2DmaSetProtect(U32, U32);
extern void syG2DmaEndIntrruptHandler(void *);
extern U32 syChainAddHandler(short, void (*)(void *), U32, void *);

U32 syG2SysInit(void)
{
    int i;

    sygG2WrkPtr = (G2Work *)(((U32)sygG2WrkImg + 31) & ~31);
    memset(sygG2WrkPtr, 0, sizeof(G2Work));
    sygG2WrkPtr->registers = 0xa05f7800;
    sygG2WrkPtr->enabled = 1;
    if (0U) {
    } /* splits the block: gives the ROM registers for the loop constants */
    sygG2WrkPtr->suspended = 0;
    for (i = 0; i < 4; i++) {
        sygG2WrkPtr->channel[i].id = i;
        sygG2WrkPtr->channel[i].status[0] = 0;
        sygG2WrkPtr->channel[i].status[1] = 0;
        sygG2WrkPtr->channel[i].status[2] = 0;
        sygG2WrkPtr->channel[i].state[0] = 0;
        sygG2WrkPtr->channel[i].state[1] = 0;
        sygG2WrkPtr->channel[i].state[2] = 0;
        sygG2WrkPtr->channel[i].state[3] = 0;
        sygG2WrkPtr->channel[i].state[4] = 0;
        sygG2WrkPtr->channel[i].mode = 3;
        sygG2WrkPtr->channel[i].count[0] = 0;
        sygG2WrkPtr->channel[i].count[1] = 0;
        syG2DmaReset(&sygG2WrkPtr->channel[i]);
        sygG2WrkPtr->pending[i] = 0;
        sygG2WrkPtr->error[i] = 0;
        sygG2WrkPtr->done[i] = 0;
    }
    sygG2WrkPtr->total[0] = 0;
    sygG2WrkPtr->total[1] = 0;
    syG2DmaSetProtect(0x0c000000, 0x0cffffff);
    sygG2WrkPtr->enabled = 1;
    sygG2WrkPtr->channel[0].handler =
        syChainAddHandler(0xa60, syG2DmaEndIntrruptHandler, 96, &sygG2WrkPtr->channel[0]);
    sygG2WrkPtr->channel[1].handler =
        syChainAddHandler(0xa80, syG2DmaEndIntrruptHandler, 96, &sygG2WrkPtr->channel[1]);
    sygG2WrkPtr->channel[2].handler =
        syChainAddHandler(0xaa0, syG2DmaEndIntrruptHandler, 96, &sygG2WrkPtr->channel[2]);
    sygG2WrkPtr->channel[3].handler =
        syChainAddHandler(0xac0, syG2DmaEndIntrruptHandler, 96, &sygG2WrkPtr->channel[3]);
    sygG2DmaSuspendAll = 0;
    return 0;
}

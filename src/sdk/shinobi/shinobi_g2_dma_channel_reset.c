/* @unit 8c101300-8c1013cc @fill 00 @shc 5.1r08 -noextra */
/* Adapted from the Dreamcast SDK sdk/shinobi/sy_g2_dma_reset.c excerpt in the SA2 decomp. */
typedef int SYE_G2_ERR;
typedef unsigned int Uint32;
#define FALSE 0
#define NULL 0
#define SYE_G2_ERR_NOTHING 0
struct sy_g2_dma_regs {
    Uint32 g2_adr, root_bus_adr, sz, dir, mode, enable, start, suspend;
};
struct sy_g2_regs { struct sy_g2_dma_regs dma[4]; };
struct sy_g2_dma {
    int type;
    Uint32 g2_adr, root_bus_adr, sz, dir, mode;
    int reserved_18;
    void (*callback)(void *);
    void *callback_1st_arg;
    int end_chain, open, running, transfer_ended;
};
struct sy_g2_work {
    volatile struct sy_g2_regs *regs;
    struct sy_g2_dma dma[4];
};
extern struct sy_g2_work *sygG2WrkPtr;

SYE_G2_ERR syG2DmaReset(struct sy_g2_dma *dma)
{

    volatile struct sy_g2_dma_regs *regs;

    /* This SDK revision leaves the interrupt mask unchanged. */

    sygG2WrkPtr->dma[dma->type].type = dma->type;
    sygG2WrkPtr->dma[dma->type].open = FALSE;
    sygG2WrkPtr->dma[dma->type].running = FALSE;
    sygG2WrkPtr->dma[dma->type].transfer_ended = FALSE;
    sygG2WrkPtr->dma[dma->type].g2_adr = 0;
    sygG2WrkPtr->dma[dma->type].root_bus_adr = 0;
    sygG2WrkPtr->dma[dma->type].sz = 0;
    sygG2WrkPtr->dma[dma->type].dir = 0;
    sygG2WrkPtr->dma[dma->type].mode = 0;
    sygG2WrkPtr->dma[dma->type].reserved_18 = 3;
    sygG2WrkPtr->dma[dma->type].callback = NULL;
    sygG2WrkPtr->dma[dma->type].callback_1st_arg = NULL;
    regs = (volatile struct sy_g2_dma_regs *)&sygG2WrkPtr->regs->dma[dma->type]
               .g2_adr;
    regs->enable = 0;
    return SYE_G2_ERR_NOTHING;
}

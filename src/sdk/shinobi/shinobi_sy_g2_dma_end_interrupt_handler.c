/* @unit 8c101194-8c1011ec @fill 00 @shc 5.1r08 -noextra */
typedef unsigned int Uint32;
struct sy_g2_dma_regs {
    Uint32 g2_adr, root_bus_adr, sz, dir, mode, enable, start, suspend;
};
struct sy_g2_regs {
    struct sy_g2_dma_regs dma[4];
};
struct sy_g2_dma {
    int type;
    Uint32 g2_adr, root_bus_adr, sz, dir, mode;
    int reserved_18;
    void (*callback)(void *);
    void *callback_1st_arg;
    int end_chain, open, running, transfer_ended;
};
struct sy_g2_work {
    struct sy_g2_regs *regs;
    struct sy_g2_dma dma[4];
    int mask_interrupts;
    Uint32 suspended;
    Uint32 transfers_started[4];
    Uint32 transfers_ended[4];
};
extern struct sy_g2_work *sygG2WrkPtr;
extern volatile Uint32 *k_syg2_sb_istnrm; /* sb_istnrm_pointer */

void syG2DmaEndIntrruptHandler(struct sy_g2_dma *dma)
{
    struct sy_g2_dma_regs *regs;
    regs = &sygG2WrkPtr->regs->dma[dma->type];
    regs->enable = 0;
    dma->running = 0;
    dma->transfer_ended = 1;
    sygG2WrkPtr->transfers_ended[dma->type]++;
    *k_syg2_sb_istnrm = 1 << (dma->type + 15);
    if (dma->callback) {
        dma->callback(dma->callback_1st_arg);
    }
}

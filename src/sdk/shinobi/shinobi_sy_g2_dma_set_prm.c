/* @unit 8c102194-8c102200 @shc 5.1r08 -noextra */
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
    Uint32 end_chain, open, running, transfer_ended;
};
struct sy_g2_work {
    struct sy_g2_regs *regs;
    struct sy_g2_dma dma[4];
    int mask_interrupts;
    Uint32 suspended;
    Uint32 transfers_started[4];
    Uint32 transfers_ended[4];
};

int syG2DmaSetPrm(struct sy_g2_dma *dma, Uint32 g2_adr, Uint32 root_bus_adr, Uint32 sz, Uint32 dir,
                  int a, int b, void (*callback)(void *), void *arg)
{
    dma->g2_adr = g2_adr & 0x1fffffe0;
    dma->root_bus_adr = root_bus_adr & 0x1fffffe0;
    dma->sz = (sz & 0x01ffffe0) | 0x80000000;
    dma->dir = dir & 1;
    if (a == 1)
        dma->mode |= 1;
    else
        dma->mode &= ~2;
    if (b == 1)
        dma->mode |= 4;
    else
        dma->mode &= ~1;
    dma->mode &= 7;
    dma->callback = callback;
    dma->callback_1st_arg = arg;
    dma->transfer_ended = 0;
    return 0;
}

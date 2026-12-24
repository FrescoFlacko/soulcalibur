/* @unit 8c102764-8c10278c @fill 00 @shc 5.1r08 -noextra */
typedef unsigned int Uint32;
struct sy_g2_dma_regs {
    Uint32 g2_adr, root_bus_adr, sz, dir, mode, enable, start, suspend;
};
struct sy_g2_regs {
    struct sy_g2_dma_regs dma[4];
};
struct sy_g2_dma {
    int type;
};
struct sy_g2_work {
    struct sy_g2_regs *regs;
};
extern struct sy_g2_work *sygG2WrkPtr;

int syG2DmaIsBusy(struct sy_g2_dma *dma, int *result)
{
    int t = dma->type;
    struct sy_g2_dma_regs *regs = &sygG2WrkPtr->regs->dma[t];

    *result = (regs->start & 1) ? 1 : 0;
    return 0;
}

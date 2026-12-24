/* @unit 8c10215c-8c102194 @fill 00 @shc 5.1r08 -noextra */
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
    volatile struct sy_g2_regs *regs;
};
extern struct sy_g2_work *sygG2WrkPtr;
extern int syG2DmaIsBusy(struct sy_g2_dma *, int *);

int syG2DmaResume(struct sy_g2_dma *dma)
{
    int active;
    volatile struct sy_g2_dma_regs *regs;

    syG2DmaIsBusy(dma, &active);
    if (active == 1) {
        regs = (volatile struct sy_g2_dma_regs *)&sygG2WrkPtr->regs->dma[dma->type].g2_adr;
        regs->suspend = 0;
    }
    return 0;
}

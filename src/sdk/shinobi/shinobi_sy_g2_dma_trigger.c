/* @unit 8c102240-8c1022e8 @shc 5.1r08 -noextra */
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
extern int syG2DmaIsBusy(struct sy_g2_dma *, int *);
extern void shinobi_cache_ocwb();
int syG2DmaTrigger();

int syG2DmaTriger(struct sy_g2_dma *dma, int wait)
{
    return syG2DmaTrigger(dma, wait);
}

int syG2DmaTrigger(void *handle, int wait)
{
    struct sy_g2_dma *dma;
    int busy;
    int ret;
    struct sy_g2_dma_regs *regs;

    ret = 0;
    dma = handle;
    regs = (struct sy_g2_dma_regs *)&sygG2WrkPtr->regs->dma[dma->type].g2_adr;
    syG2DmaIsBusy(handle, &busy);
    if (busy == 1) {
        ret = 0x90180;
    } else {
        shinobi_cache_ocwb(dma->root_bus_adr, dma->sz & 0x7fffffff);
        regs->enable = 0;
        regs->g2_adr = dma->g2_adr;
        regs->root_bus_adr = dma->root_bus_adr;
        regs->sz = dma->sz;
        regs->dir = dma->dir;
        regs->mode = dma->mode | (wait == 0 ? 0 : 2);
        regs->enable = 1;
        dma->running = 1;
        sygG2WrkPtr->transfers_started[dma->type]++;
        regs->start = 1;
    }
    return ret;
}

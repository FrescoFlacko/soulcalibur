/* @unit 8c1011ec-8c101300 @shc 5.1r08 -noextra */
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

extern int _builtin_get_imask(void);
extern void _builtin_set_imask(int);

int syG2DmaOpen(struct sy_g2_dma **out, int type)
{
    int ret = 0;
    int mask;
    struct sy_g2_dma *dma = &sygG2WrkPtr->dma[type];

    if (dma->open == 1) {
        ret = 0x90101;
    } else {
        mask = _builtin_get_imask();
        _builtin_set_imask(15);
        sygG2WrkPtr->dma[dma->type].type = dma->type;
        sygG2WrkPtr->dma[dma->type].open = 0;
        sygG2WrkPtr->dma[dma->type].running = 0;
        sygG2WrkPtr->dma[dma->type].transfer_ended = 0;
        sygG2WrkPtr->dma[dma->type].g2_adr = 0;
        sygG2WrkPtr->dma[dma->type].root_bus_adr = 0;
        sygG2WrkPtr->dma[dma->type].sz = 0;
        sygG2WrkPtr->dma[dma->type].dir = 0;
        sygG2WrkPtr->dma[dma->type].mode = 0;
        sygG2WrkPtr->dma[dma->type].reserved_18 = 3;
        sygG2WrkPtr->dma[dma->type].callback = 0;
        sygG2WrkPtr->dma[dma->type].callback_1st_arg = 0;
        dma->open = 1;
        *out = dma;
        _builtin_set_imask(mask);
    }
    return ret;
}

/* @unit 8c22e018-8c22e370 @fill 00 @shc 5.1r13 -noextra */
typedef unsigned int KMSTATUS;
typedef void (*PKMCALLBACKFUNC)(void *pArgs);
extern KMSTATUS kmSetVSyncCallback(PKMCALLBACKFUNC callback, void *argument);
extern KMSTATUS kmSetHSyncCallback(PKMCALLBACKFUNC callback, void *argument);
typedef unsigned char Uint8;
typedef unsigned short Uint16;
typedef unsigned int Uint32;
typedef struct SYS_CHAIN_ISR_ {
    void (*usrIsr)(void *);
    struct SYS_CHAIN_ISR_ *next;
    void *arg;
    Uint32 priority;
} SYS_CHAIN_ISR;
typedef Uint32 SYCHAIN;
extern SYS_CHAIN_ISR sygChainIsrPool[256];
extern SYS_CHAIN_ISR *sygChainKeyTbl[((0xc00) >> 4)];
void syChainInit(void);
unsigned long syChainAddHandler(short event, void (*usrIsr)(void *),
                          unsigned long priority, void *arg);
void syChainMasterHandler(short event);
void syChainMasterHandlerPVR_V(void *arg);
void syChainMasterHandlerPVR_H(void *arg);
void syChainClx1Handler(short event);

void syChainInit(void)
{
    Uint16 mask = _builtin_get_imask();
    Uint32 i;
    _builtin_set_imask(15);
    for (i = 0; i < 256; i++) {
        sygChainIsrPool[i].priority = 0;
    }
    for (i = 0; i < ((0xc00) >> 4); i++) {
        sygChainKeyTbl[i] = ((void *)0);
    }
    _builtin_set_imask(mask);
}

unsigned long syChainAddHandler(short event, void (*usrIsr)(void *),
                          unsigned long priority, void *arg)
{
    Uint16 mask = _builtin_get_imask();
    SYS_CHAIN_ISR *isr;
    SYS_CHAIN_ISR *before;
    Uint32 i;
    SYCHAIN chain;
    _builtin_set_imask(15);
    isr = sygChainKeyTbl[((event) >> 4)];
    before = isr;
    while (isr != ((void *)0) && isr->priority < (priority | 0x80000000)) {
        before = isr;
        isr = isr->next;
    }
    for (i = 1; i < 256; i++) {
        if (!(sygChainIsrPool[i].priority & 0x80000000)) {
            break;
        }
    }
    if (i < 256) {
        if (isr == ((void *)0) && before == ((void *)0)) {
            if (event < 0x0900) {
                (*(Uint32 *)((Uint32)_builtin_get_vbr() + 0x200 + (((event) - 0x200) >> 3))) = (Uint32)syChainMasterHandler;
            } else if (event == 0x0900) {
                kmSetVSyncCallback(syChainMasterHandlerPVR_V, ((void *)0));
            } else if (event == 0x0920) {
                kmSetHSyncCallback(syChainMasterHandlerPVR_H, ((void *)0));
            } else {
                (*(Uint32 *)((Uint32)_builtin_get_vbr() + 0x200 + (((0x360) - 0x200) >> 3))) = (Uint32)syChainClx1Handler;
            }
            sygChainKeyTbl[((event) >> 4)] = &sygChainIsrPool[i];
            sygChainIsrPool[i].next = ((void *)0);
            sygChainIsrPool[i].usrIsr = usrIsr;
            sygChainIsrPool[i].arg = arg;
            sygChainIsrPool[i].priority = priority | 0x80000000;
            if (((event) >> 8) == 0xa) {
                (*(Uint32 *)0xa05f6920) |= 1 << (((Uint8)(event) >> 5) + 12);
            } else if (((event) >> 8) == 0xb) {
                (*(Uint32 *)0xa05f6924) |= 1 << ((Uint8)(event) >> 5);
            }
        } else if (isr == sygChainKeyTbl[((event) >> 4)]) {
            sygChainIsrPool[i].next = isr;
            sygChainKeyTbl[((event) >> 4)] = &sygChainIsrPool[i];
            sygChainIsrPool[i].usrIsr = usrIsr;
            sygChainIsrPool[i].arg = arg;
            sygChainIsrPool[i].priority = priority | 0x80000000;
        } else {
            before->next = &sygChainIsrPool[i];
            sygChainIsrPool[i].next = isr;
            sygChainIsrPool[i].usrIsr = usrIsr;
            sygChainIsrPool[i].arg = arg;
            sygChainIsrPool[i].priority = priority | 0x80000000;
        }
        chain = i;
    } else {
        chain = 0;
    }
    _builtin_set_imask(mask);
    return chain;
}

void syChainMasterHandler(short event)
{
    SYS_CHAIN_ISR *isr = sygChainKeyTbl[((event) >> 4)];
    while (isr != ((void *)0)) {
        isr->usrIsr(isr->arg);
        isr = isr->next;
    }
}

void syChainMasterHandlerPVR_V(void *arg)
{
    SYS_CHAIN_ISR *isr;
    _builtin_set_imask(6);
    isr = sygChainKeyTbl[((0x0900) >> 4)];
    while (isr != ((void *)0)) {
        isr->usrIsr(isr->arg);
        isr = isr->next;
    }
}

void syChainMasterHandlerPVR_H(void *arg)
{
    SYS_CHAIN_ISR *isr;
    _builtin_set_imask(6);
    isr = sygChainKeyTbl[((0x0920) >> 4)];
    while (isr != ((void *)0)) {
        isr->usrIsr(isr->arg);
        isr = isr->next;
    }
}

void syChainClx1Handler(short event)
{
    Uint32 pending;
    int source;
    switch (((event) >> 4)) {
    case ((0x320) >> 4):
        break;
    case ((0x360) >> 4):
        _builtin_set_imask(4);
        pending = ((*(Uint32 *)0xa05f6900) & (*(Uint32 *)0xa05f6920)) >> 12;
        if (pending != 0) {
            for (source = 0; (1 << source) != (1 << 7); source++) {
                if (pending & (1 << source)) {
                    syChainMasterHandler(0x0a00 +
                                         (source << 5));
                }
            }
        } else {
            pending = (*(Uint32 *)0xa05f6904) & (*(Uint32 *)0xa05f6924);
            for (source = 0; (1 << source) != (1 << 4);
                 source++) {
                if (pending & (1 << source)) {
                    syChainMasterHandler(0x0b00 +
                                         (source << 5));
                }
            }
        }
        break;
    case ((0x3a0) >> 4):
        break;
    }
}

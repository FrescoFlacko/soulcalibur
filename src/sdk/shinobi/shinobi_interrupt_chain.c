/* @unit 8c22e370-8c22e4dc @fill 00 @shc 5.1r08 -noextra */
typedef unsigned int KMSTATUS;
typedef void (*PKMCALLBACKFUNC)(void *pArgs);
extern KMSTATUS kmSetVSyncCallback(PKMCALLBACKFUNC callback, void *argument);
extern KMSTATUS kmSetHSyncCallback(PKMCALLBACKFUNC callback, void *argument);
typedef unsigned char Uint8;
typedef unsigned short Uint16;
typedef short Sint16;
typedef unsigned int Uint32;
typedef Sint16 SY_CHAIN_EVENT;
typedef struct SYS_CHAIN_ISR_ {
    void (*usrIsr)(void *);
    struct SYS_CHAIN_ISR_ *next;
    void *arg;
    Uint32 priority;
} SYS_CHAIN_ISR;
extern void syIntBrkRteRte(void);
extern SYS_CHAIN_ISR sygChainIsrPool[256];
extern SYS_CHAIN_ISR *sygChainKeyTbl[((0xc00) >> 4)];
void syChainDeleteHandler(unsigned long chain);

void syChainDeleteHandler(unsigned long chain)
{
    Uint16 mask = _builtin_get_imask();
    Uint32 i;
    _builtin_set_imask(15);
    for (i = 1; i < 256; i++) {
        if (sygChainIsrPool[i].next == &sygChainIsrPool[chain] &&
            (sygChainIsrPool[i].priority & 0x80000000)) {
            break;
        }
    }
    if (i != 256) {
        sygChainIsrPool[i].next = sygChainIsrPool[chain].next;
        sygChainIsrPool[chain].priority = 0;
    } else {
        for (i = 1; i < ((0xc00) >> 4); i++) {
            if (sygChainKeyTbl[i] == &sygChainIsrPool[chain]) {
                sygChainKeyTbl[i] = sygChainIsrPool[chain].next;
                sygChainIsrPool[chain].priority = 0;
                if (sygChainKeyTbl[i] == ((void *)0)) {
                    if (i == ((0x0900) >> 4)) {
                        kmSetVSyncCallback(((void *)0), ((void *)0));
                    } else if (i == ((0x0920) >> 4)) {
                        kmSetHSyncCallback(((void *)0), ((void *)0));
                    } else {
                        SY_CHAIN_EVENT event = ((i) << 4);
                        if (((event) >> 8) == 0xa) {
                            (*(Uint32 *)0xa05f6920) &= ~(1 << (((Uint8)(event) >> 5) + 12));
                        } else if (((event) >> 8) == 0xb) {
                            (*(Uint32 *)0xa05f6924) &= ~(1 << ((Uint8)(event) >> 5));
                        }
                        (*(Uint32 *)((Uint32)_builtin_get_vbr() + 0x200 +
                                     (((((i) << 4)) - 0x200) >> 3))) = (Uint32)syIntBrkRteRte;
                    }
                }
                break;
            }
        }
        if (i == ((0xc00) >> 4)) {
        }
    }
    _builtin_set_imask(mask);
}

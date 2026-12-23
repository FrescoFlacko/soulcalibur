/* @unit 8c2204ec-8c220604 @fill 00 @shc 5.1r08 -noextra */
/* Adapted from the corresponding SA2 Shinobi SDK translation unit. */

void syChainInit(void);
int syG2SysInit(void *prm_ptr); /* syG2SysInit */
void syCacheInit_P2_(unsigned long form);
void syTmrInit(void);
extern void *sygIntStack;
void syIntInit(unsigned long mode, void *stack);
void sySqInit(void); /* store_queue_mmu_init */
void sySqFinish(void); /* store_queue_mmu_finish */
struct register_setting {
    unsigned long address;
    unsigned long value;
};
void shinobi_disable_cpu_caches(void);
void shinobi_initialize_bus_registers(void);
void syHwCacheFinish(void);
extern const unsigned long sygCacheForm;
extern const unsigned long sygIntMode;
extern const struct register_setting sygHwRegs[];

void syHwInit(void)
{
    shinobi_initialize_bus_registers();
    syIntInit(sygIntMode, sygIntStack);
    sySqInit();
    ((void (*)(unsigned long))((unsigned long)syCacheInit_P2_ | 0xa0000000))(sygCacheForm);
    syTmrInit();
}

/* syHwInit2 */
void syHwInit2(void)
{
    syChainInit();
    syG2SysInit(((void *)0));
}

void syHwFinish(void)
{
    long mask;
    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    sySqFinish();
    syHwCacheFinish();
    _builtin_set_imask(mask);
}

void syHwCacheFinish(void)
{
    void (*func)(void) = shinobi_disable_cpu_caches;
    void (*uncached)(void) = (void (*)(void))((unsigned long)(func) | 0xa0000000);
    uncached();
}

void shinobi_disable_cpu_caches(void)
{
    long i;
    (*(volatile unsigned long *)0xff00001c) = 0;
    for (i = 0; i < 512; i++) {
        (*(volatile unsigned long *)(0xf4000000 + ((i) << 5))) = 0;
    }
    (*(volatile unsigned long *)0xff00001c) = 0x800;
    (*(volatile unsigned long *)0xff00001c) = 0;
}

void shinobi_initialize_bus_registers(void)
{
    const struct register_setting *setting;
    (*(volatile unsigned short *)0xffd00000) = 0;
    (*(volatile unsigned short *)0xffd00004) = 0;
    (*(volatile unsigned short *)0xffd00008) = 0;
    (*(volatile unsigned short *)0xffd0000c) = 0;
    for (setting = sygHwRegs;; setting++) {
        if (setting->address == 0) {
            break;
        }
        *(volatile unsigned long *)setting->address = setting->value;
    }
}

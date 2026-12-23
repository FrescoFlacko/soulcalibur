/* @unit 8c240100-8c24011c @shc 5.1r08 -noextra */
/* Maple driver work-area accessors (shinobi maple API): mpdrv_nopcount, mpdrv_get_swapmode. */
struct mpdrv_work {
    char pad[0xFBC];
    long value;
};
/* mpdrv_work: the driver's work-area pointer */
extern struct mpdrv_work *_mp;

void mpdrv_autoflash(long value)
{
    _mp->value = value;
}

long mpdrv_get_autoflash(void)
{
    return _mp->value;
}

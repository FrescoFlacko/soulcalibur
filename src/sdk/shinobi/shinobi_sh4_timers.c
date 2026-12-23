/* @unit 8c21fd98-8c220144 @fill 00 @shc 5.1r08 -noextra */
typedef unsigned char Uint8;
typedef signed char Sint8;
typedef unsigned short Uint16;
typedef short Sint16;
typedef unsigned int Uint32;
typedef void (*timer_func)(void *arg);
extern timer_func sy_tmr_int1_func;
extern void *sy_tmr_int1_arg;
extern timer_func sy_tmr_gen_func;
extern void *sy_tmr_gen_arg;
void syTmrInit(void);
unsigned long syTmrGetCount(void);
unsigned long syTmrDiffCount(unsigned long count1, unsigned long count2);
unsigned long syTmrCountToMicro(unsigned long count);
unsigned long syTmrMicroToCount(unsigned long micro);
long syTmrInt1Set(unsigned long count, void (*func)(void *), void *arg);
long syTmrInt1SetEx(unsigned long count, void (*func)(void *), void *arg,
                      unsigned short clock);
void syTmrInt1Cancel(void);
void shinobi_timer_one_shot_handler(void);
void shinobi_timer_gen_handler(void);
void syTmrGenStart(void);
void syTmrGenStop(void);
void syTmrGenSetInt(void (*func)(void *), void *arg);
void syTmrGenCancelInt(void);
void syTmrGenSetClock(unsigned short clock);
void syTmrGenSetCount(unsigned long count);
unsigned long syTmrGenGetCount(void);
unsigned long syTmrGenCountToMicro(unsigned long count, unsigned short clock);
unsigned long syTmrGenMicroToCount(unsigned long micro, unsigned short clock);
unsigned long syTmrGenDiffCount(unsigned long count1, unsigned long count2);

void syTmrInit(void)
{
    (*(volatile Uint8 *)0xffd80000) = 0;
    (*(volatile Sint8 *)0xffd80004) &= ~0x1;
    (*(volatile Uint16 *)0xffd80010) = 2;
    (*(volatile Uint32 *)0xffd80008) = 0xffffffff;
    (*(volatile Uint32 *)0xffd8000c) = 0xffffffff;
    (*(volatile Sint8 *)0xffd80004) |= 0x1;
}

unsigned long syTmrGetCount(void)
{
    return 0xffffffff - (Uint32)(*(volatile Uint32 *)0xffd8000c);
}

unsigned long syTmrDiffCount(unsigned long count1, unsigned long count2)
{
    return count2 - count1;
}

unsigned long syTmrCountToMicro(unsigned long count)
{
    return ((count / 100) * (64 * 2)) +
           ((count % 100) * (64 * 2) / 100);
}

/* syTmrMicroToCount */
unsigned long syTmrMicroToCount(unsigned long micro)
{
    return ((micro / (64 * 2)) * 100) +
           ((micro % (64 * 2)) * 100 / (64 * 2));
}

/* syTmrInt1Set */
long syTmrInt1Set(unsigned long count, void (*func)(void *), void *arg)
{
    return syTmrInt1SetEx(count, func, arg, 2);
}

long syTmrInt1SetEx(unsigned long count, void (*func)(void *), void *arg,
                      unsigned short clock)
{
    if ((*(volatile Sint8 *)0xffd80004) & 0x2) {
        return (-1);
    }
    (*(volatile Uint8 *)0xffd80000) = 0;
    (*(volatile Sint8 *)0xffd80004) &= ~0x2;
    (*(volatile Sint16 *)0xffd8001c) = clock;
    if (func != ((void *)0)) {
        (*(Uint32 *)((Uint32)_builtin_get_vbr() + 0x200 + (((0x420) - 0x200) >> 3))) = (Uint32)shinobi_timer_one_shot_handler;
        sy_tmr_int1_func = func;
        sy_tmr_int1_arg = arg;
        (*(volatile Sint16 *)0xffd8001c) |= 0x20;
        (*(volatile Sint16 *)0xffd00004) = ((*(volatile Sint16 *)0xffd00004) & ~0x0f00) | 0x0f00;
        (*(volatile Sint16 *)0xffd8001c) &= ~0x100;
    }
    (*(volatile Uint32 *)0xffd80014) = count;
    (*(volatile Uint32 *)0xffd80018) = count;
    (*(volatile Sint8 *)0xffd80004) |= 0x2;
    if (func == ((void *)0)) {
        while (!((*(volatile Sint16 *)0xffd8001c) & 0x100)) {
        }
        (*(volatile Sint8 *)0xffd80004) &= ~0x2;
        (*(volatile Sint16 *)0xffd8001c) &= ~0x100;
    }
    return 0;
}

/* syTmrInt1Cancel */
void syTmrInt1Cancel(void)
{
    (*(volatile Sint8 *)0xffd80004) &= ~0x2;
    (*(volatile Sint16 *)0xffd8001c) &= ~0x20;
}

void shinobi_timer_one_shot_handler(void)
{
    (*(volatile Sint8 *)0xffd80004) &= ~0x2;
    (*(volatile Sint16 *)0xffd8001c) &= ~0x20;
    (*(volatile Sint16 *)0xffd8001c) &= ~0x100;
    sy_tmr_int1_func(sy_tmr_int1_arg);
}

void shinobi_timer_gen_handler(void)
{
    (*(volatile Sint8 *)0xffd80004) &= ~0x4;
    (*(volatile Sint16 *)0xffd80028) &= ~0x20;
    (*(volatile Sint16 *)0xffd80028) &= ~0x100;
    sy_tmr_gen_func(sy_tmr_gen_arg);
}

/* syTmrGenStart */
void syTmrGenStart(void)
{
    (*(volatile Uint8 *)0xffd80000) = 0;
    (*(volatile Sint8 *)0xffd80004) |= 0x4;
}

/* syTmrGenStop */
void syTmrGenStop(void)
{
    (*(volatile Sint8 *)0xffd80004) &= ~0x4;
}

void syTmrGenSetInt(void (*func)(void *), void *arg)
{
    Sint8 started;
    started = (*(volatile Sint8 *)0xffd80004);
    (*(volatile Sint8 *)0xffd80004) &= ~0x4;
    if (func != ((void *)0)) {
        (*(Uint32 *)((Uint32)_builtin_get_vbr() + 0x200 + (((0x440) - 0x200) >> 3))) = (Uint32)shinobi_timer_gen_handler;
        sy_tmr_gen_func = func;
        sy_tmr_gen_arg = arg;
        (*(volatile Sint16 *)0xffd80028) |= 0x20;
        (*(volatile Sint16 *)0xffd00004) = ((*(volatile Sint16 *)0xffd00004) & ~0x00f0) | 0x00f0;
        (*(volatile Sint16 *)0xffd80028) &= ~0x100;
    }
    (*(volatile Sint8 *)0xffd80004) = started;
    if (func == ((void *)0)) {
        (*(volatile Uint8 *)0xffd80000) = 0;
        (*(volatile Sint8 *)0xffd80004) |= 0x4;
        while (!((*(volatile Sint16 *)0xffd80028) & 0x100)) {
        }
        (*(volatile Sint8 *)0xffd80004) &= ~0x4;
        (*(volatile Sint16 *)0xffd80028) &= ~0x100;
    }
}

/* syTmrGenCancelInt */
void syTmrGenCancelInt(void)
{
    Sint8 started;
    started = (*(volatile Sint8 *)0xffd80004);
    (*(volatile Sint8 *)0xffd80004) &= ~0x4;
    (*(volatile Sint16 *)0xffd80028) &= ~0x20;
    (*(volatile Sint8 *)0xffd80004) = started;
}

void syTmrGenSetClock(unsigned short clock)
{
    Sint8 started;
    if (clock != 0 && clock != 1 &&
        clock != 2 && clock != 3 &&
        clock != 4) {
        clock = 2;
    }
    started = (*(volatile Sint8 *)0xffd80004);
    (*(volatile Sint8 *)0xffd80004) &= ~0x4;
    (*(volatile Sint16 *)0xffd80028) = ((*(volatile Sint16 *)0xffd80028) & ~0x7) | clock;
    (*(volatile Sint8 *)0xffd80004) = started;
}

/* syTmrGenSetCount */
void syTmrGenSetCount(unsigned long count)
{
    Sint8 started;
    started = (*(volatile Sint8 *)0xffd80004);
    (*(volatile Sint8 *)0xffd80004) &= ~0x4;
    (*(volatile Uint32 *)0xffd80020) = 0xffffffff;
    (*(volatile Uint32 *)0xffd80024) = -count;
    (*(volatile Sint8 *)0xffd80004) = started;
}

/* syTmrGenGetCount */
unsigned long syTmrGenGetCount(void)
{
    return 0xffffffff - (Uint32)(*(volatile Uint32 *)0xffd80024);
}

unsigned long syTmrGenCountToMicro(unsigned long count, unsigned short clock)
{
    Uint32 length;
    switch (clock) {
    case 0:
        length = (4 * 2);
        break;
    case 1:
        length = (16 * 2);
        break;
    case 3:
        length = (256 * 2);
        break;
    case 4:
        length = (1024 * 2);
        break;
    default:
        length = (64 * 2);
        break;
    }
    return ((count / 100) * length) +
           ((count % 100) * length / 100);
}

unsigned long syTmrGenMicroToCount(unsigned long micro, unsigned short clock)
{
    Uint32 length;
    switch (clock) {
    case 0:
        length = (4 * 2);
        break;
    case 1:
        length = (16 * 2);
        break;
    case 3:
        length = (256 * 2);
        break;
    case 4:
        length = (1024 * 2);
        break;
    default:
        length = (64 * 2);
        break;
    }
    return ((micro / length) * 100) +
           ((micro % length) * 100 / length);
}

/* shinobi_sy_tmr_gen_diff_count */
unsigned long syTmrGenDiffCount(unsigned long count1, unsigned long count2)
{
    return syTmrDiffCount(count1, count2);
}

/* @unit 8c224280-8c224300 @fill 0900:0900:0900 @poolalign 32 @shc 5.1r08 -noextra */
/* Kamui strip buffer queries: overflow mode, palette bank and the clip register. */
typedef unsigned int U32;
extern volatile U32 kmiDeviceRegionsStale;
extern volatile U32 kmiUseAnotherModifier;
extern volatile U32 kmiAnotherModifierList;
extern volatile U32 kmiVsyncWaitCount;
extern U32 kmiReadRegister(U32 offset);

int kmUseAnotherModifier(U32 mode)
{
    int result = 11;

    if (mode & 1) {
        kmiUseAnotherModifier = 1;
        kmiAnotherModifierList = mode;
        result = 0;
    } else {
        kmiUseAnotherModifier = 0;
    }
    kmiDeviceRegionsStale = 3;
    return result;
}

int kmSetWaitVsyncCount(int count)
{
    kmiVsyncWaitCount = count - 1;
    return 0;
}

int kmGetGunTriggerPos(U32 *low, U32 *high)
{
    U32 value = kmiReadRegister(0xc4);

    *low = value & 0x3ff;
    *high = (value >> 16) & 0x3ff;
    return 0;
}

/* @unit 8c21fa10-8c21fa54 @fill 00 @shc 5.1r08 -noextra */
void kdSetGunTrigger(int trigger);
void kdSetGunCallback(void *callback); /* kdSetGunCallback */

void pdGunSetTrigger(int trigger)
{
    switch (trigger) {
    case 0:
        kdSetGunTrigger(0);
        break;
    case 6:
        kdSetGunTrigger(1);
        break;
    case 12:
        kdSetGunTrigger(2);
        break;
    case 18:
        kdSetGunTrigger(3);
        break;
    }
}

/* pd_gun_forward_callback */
void pdGunSetCallback(void *callback)
{
    kdSetGunCallback(callback);
}

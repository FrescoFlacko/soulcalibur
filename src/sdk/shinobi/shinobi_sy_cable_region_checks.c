/* @unit 8c0fe074-8c0fe100 @shc 5.1r08 -noextra */
struct BroadcastConfig {
    char reserved[12];
    signed char region;
};
extern void kbCfgIni(int);
extern void *kbCfgGetId(void);
extern int syCblCheckCable(void);

int syCblCheckBroadcast(void)
{
    int broadcast;
    struct BroadcastConfig *config;

    kbCfgIni(0);
    config = kbCfgGetId();
    switch (config->region) {
    case '1':
        broadcast = 1;
        break;
    case '2':
        broadcast = 2;
        break;
    case '3':
        broadcast = 3;
        break;
    case '0':
    default:
        broadcast = 0;
        break;
    }
    return broadcast;
}

int syCblCheck(void)
{
    int cable = syCblCheckCable();
    int broadcast = syCblCheckBroadcast();

    if (cable == 0)
        return 1;
    switch (broadcast) {
    case 1:
    case 3:
        return 2;
    case 2:
    case 0:
    default:
        return 0;
    }
}

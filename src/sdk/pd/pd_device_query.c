/* @unit 8c21ece8-8c21ed54 @fill 00 @shc 5.1r08 -noextra */
typedef struct {
    unsigned char reserved[18];
    unsigned char state[2];
} DeviceInfo;
extern DeviceInfo *kdGetDeviceInfo(int);
extern unsigned char k_pd_lcd_parent_ports[]; /* device_routing */
extern unsigned char k_pd_lcd_directions[]; /* device_matrix */

/* manual: select the routed device state and combine both device states. */
int pdLcdGetDirection(int port)
{
    DeviceInfo *first;
    DeviceInfo *second;
    int offset;
    second = (first = kdGetDeviceInfo(k_pd_lcd_parent_ports[port]), kdGetDeviceInfo(port));
    switch (port) {
    case 2:
    case 8:
    case 14:
    case 20:
        offset = 1;
        break;
    default:
        offset = 0;
        break;
    }
    return k_pd_lcd_directions[(first->state[offset] << 2) + second->state[0]];
}

/* peripheral_lcd_exit */
void pdLcdExit(void)
{
}

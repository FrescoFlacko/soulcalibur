/* @unit 8c22db6c-8c22dbd0 @fill 00 @shc 5.1r08 -noextra */
/* Shinobi maple peripherals: device identity record and held buttons. */
typedef struct {
    unsigned int id;
    unsigned int support;
    unsigned int on;
    unsigned int off_to_y2[6];
    void *status;
    unsigned char *extra;
    unsigned int old;
    unsigned int *info;
} PdPeripheral;
typedef struct {
    int head[5];
    int status;
} PdDevice;
typedef struct {
    unsigned int header[2];
    char *data;
} MapleFrame;
extern unsigned char pdgKbdData[][8];
extern PdPeripheral *pdGetPeripheral(unsigned int port);

void pd_kbd_read_data(int port, PdPeripheral *per, MapleFrame *frame, PdDevice *device)
{
    unsigned char *out;
    unsigned char *q;
    char *in;
    int i;

    in = frame->data;
    per->support = 0;
    per->id = 0;
    in += 8;
    per->status = &device->status;
    out = pdgKbdData[port];
    per->extra = out;
    q = out;
    out[0] = *in++;
    q += 2;
    out[1] = *in++;
    i = 6;
    do {
        *q++ = *in++;
    } while (--i);
}

unsigned char *pdKbdGetData(unsigned int port)
{
    PdPeripheral *per;

    per = pdGetPeripheral(port);
    if (per->info[0] & 0x40) {
        return per->extra;
    }
    return 0;
}

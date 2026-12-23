/* @unit 8c2452fe-8c2453a0 @fill 00 @shc 5.1r08 -noextra */
typedef unsigned short Uint16;
typedef int Sint32;
typedef unsigned int Uint32;

typedef struct {
    Uint32 id;
    Uint32 size;
    Uint32 type;
    Uint16 width;
    Uint16 height;
} NJS_PVRT;

extern Sint32 njTexFread();
extern void njTexFseek();

Uint32 njGetFileTexType(void)
{
    volatile Uint32 id;
    volatile Sint32 size;
    volatile NJS_PVRT hdr;

    do {
        if (njTexFread(&id, 4) < 0)
            return -1;
        switch (id) {
        case 0x54525650:
            njTexFseek(-4, 1);
            if (njTexFread(&hdr, 16) < 0)
                return -1;
            break;
        default:
            if (njTexFread(&size, 4) < 0)
                return -1;
            njTexFseek(size, 1);
            break;
        }
    } while (id != 0x54525650);
    njTexFseek(0, 0);
    return hdr.type;
}

Sint32 njCheckPaletteType(Uint32 type)
{
    switch (type) {
    case 0x500:
    case 0x600:
    case 0x700:
    case 0x800:
        return 1;
    }
    return 0;
}

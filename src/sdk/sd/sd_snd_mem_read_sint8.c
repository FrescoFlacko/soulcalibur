/* @unit 8c23ee2c-8c23ee68 @shc 5.1r08 -noextra */
typedef signed char Sint8;
typedef int Sint32;
typedef unsigned int Uint32;

extern Sint32 sdSndMemReadUint32();

Sint32 sdSndMemReadSint8(Sint32 adr, Sint8 *val)
{
    Sint8 buf[4];
    Uint32 ofs;

    if (adr < 0x200000) {
        ofs = adr & 3;
        adr &= ~3;
        sdSndMemReadUint32(adr, buf);
        *val = buf[ofs];
    }
    return 0;
}

/* @unit 8c23ee68-8c23eea4 @shc 5.1r08 -noextra */
typedef unsigned char Uint8;
typedef int Sint32;
typedef unsigned int Uint32;

extern Sint32 sdSndMemReadUint32();

Sint32 sdSndMemReadUint8(Sint32 adr, Uint8 *val)
{
    Uint8 buf[4];
    Uint32 ofs;

    if (adr < 0x200000) {
        ofs = adr & 3;
        adr &= ~3;
        sdSndMemReadUint32(adr, buf);
        *val = buf[ofs];
    }
    return 0;
}

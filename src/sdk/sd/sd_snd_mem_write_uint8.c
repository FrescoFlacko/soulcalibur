/* @unit 8c244280-8c2442d0 @shc 5.1r08 -noextra */
typedef unsigned char Uint8;
typedef int Sint32;
typedef unsigned int Uint32;

extern Sint32 sdSndMemReadUint32(), sdSndMemWriteUint32();

Sint32 sdSndMemWriteUint8(Sint32 adr, Uint8 val)
{
    Uint8 buf[4];
    Sint32 ofs;
    Uint32 top;

    if (adr < 0x200000) {
        top = adr;
        ofs = top & 3;
        top &= ~3;
        sdSndMemReadUint32(top, buf);
        buf[ofs] = val;
        sdSndMemWriteUint32(top, *(Uint32 *)buf);
    }
    return 0;
}

/* @unit 8c22a8a4-8c22a8dc @shc 5.1r08 -noextra */
typedef int Sint32;
typedef unsigned int Uint32;

extern Sint32 syG2Read();

Sint32 sdSndMemReadUint32(Sint32 adr, Uint32 *val)
{
    if (adr < 0x200000)
        syG2Read(adr + 0xa0800000, val, 4, 1, 0, 0);
    return 0;
}

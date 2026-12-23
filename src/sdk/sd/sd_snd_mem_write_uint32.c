/* @unit 8c22a8dc-8c22a91c @shc 5.1r08 -noextra */
typedef int Sint32;
typedef unsigned int Uint32;

extern Sint32 syG2Write();

Sint32 sdSndMemWriteUint32(Sint32 adr, Uint32 val)
{
    if (adr < 0x200000)
        syG2Write(&val, adr + 0xa0800000, 4, 1, 0, 0);
    return 0;
}

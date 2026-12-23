/* @unit 8c23edf4-8c23ee2c @shc 5.1r08 -noextra */
typedef int Sint32;

extern Sint32 syG2Read();

Sint32 sdSndMemReadSint32(Sint32 adr, Sint32 *val)
{
    if (adr < 0x200000)
        syG2Read(adr + 0xa0800000, val, 4, 1, 0, 0);
    return 0;
}

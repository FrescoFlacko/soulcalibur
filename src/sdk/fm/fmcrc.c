/* @unit 8c24430c-8c244348 @fill 00 @shc 5.1r08 -noextra */
typedef unsigned short Uint16;
extern const Uint16 crctbl[256];
unsigned int fmcalccrc(int size, const unsigned char *data);

unsigned int fmcalccrc(int size, const unsigned char *data)
{
    Uint16 crc = 0xffff;
    while (--size >= 0) {
        crc = (crc << 8) ^ crctbl[(crc >> 8) ^ *data++];
    }
    return ~crc & 0xffffUL;
}

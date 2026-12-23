/* @unit 8c0ff2f4-8c0ff318 @shc 5.1r08 -noextra */
/* Low-level cable detection: PCTRA cable bits and their decoded value. */
int syCblCheckCableType(void);

int syCblCheckCable(void)
{
    unsigned int cable;

    cable = 3 & ((unsigned int)syCblCheckCableType() >> 8);
    return cable;
}

int syCblCheckCableType(void)
{
    unsigned short cable;

    cable = *(unsigned short *)0xFF800030;
    return cable & 0x300;
}

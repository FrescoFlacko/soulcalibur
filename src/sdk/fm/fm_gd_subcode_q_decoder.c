/* @unit 8c22bb6c-8c22bd44 @fill 00 @shc 5.1r08 -noextra */
extern const short k_gd_subcode_crc_table[256]; /* gd_subcode_crc16_table */

int gd_subcode_crc16_update(int crc, const unsigned char *bytes, int count)
{
    const unsigned char *p = bytes;
    const short *table = k_gd_subcode_crc_table;
    register const int mask = 0xff00;
    while (count-- > 0) {
        crc =
            (((unsigned short)crc << 8) & mask) ^ table[(((unsigned short)crc >> 8) & 0xff) ^ *p++];
    }
    return crc;
}

int gd_subcode_crc16_verify(const unsigned char *bytes, unsigned short expected)
{
    unsigned short crc = ~gd_subcode_crc16_update(0, bytes, 10);
    if (expected != crc)
        return -1;
    return 0;
}

int gd_subcode_bcd_decode(signed char value)
{
    return 10 * ((value & 0xf0) >> 4) + (value & 0xf);
}

int gd_subcode_msf_to_frames(const signed char *bytes)
{
    int minutes = gd_subcode_bcd_decode(*bytes++);
    int seconds = gd_subcode_bcd_decode(*bytes++);
    int frames = gd_subcode_bcd_decode(*bytes);
    return (minutes * 60 + seconds) * 75 + frames;
}

struct SubcodeChannels {
    unsigned char p[12];
    signed char q[12];
};

int gdDecSubcode(const signed char *input, int *output)
{
    struct SubcodeChannels channels;
    signed char *q;
    const signed char *samples;
    int i;
    signed char *q_byte;
    int bit;

    if (input[0] != 0)
        return -1;
    if ((input[2] << 8) + input[3] != 100)
        return -2;
    samples = input + 4;
    for (i = 0; i < 12; ++i) {
        channels.p[i] = 0;
        channels.q[i] = 0;
        for (bit = 7; bit >= 0; --bit) {
            q_byte = &channels.q[i];
            if (bit == 7)
                *q_byte |= (*samples++ & 64) << 1;
            else
                *q_byte |= (*samples++ & 64) >> (6 - bit);
        }
        if ((channels.q[0] & 15) != 1)
            return -5;
    }
    q = channels.q;
    if (gd_subcode_crc16_verify((unsigned char *)q,
                                ((unsigned char)q[10] << 8) | (unsigned char)q[11]) != 0)
        return -3;
    output[0] = gd_subcode_bcd_decode(channels.q[1]);
    output[1] = gd_subcode_bcd_decode(channels.q[3]);
    output[2] = gd_subcode_bcd_decode(channels.q[4]);
    output[3] = gd_subcode_bcd_decode(channels.q[5]);
    output[4] = ((unsigned int)channels.q[0] << 24) | gd_subcode_msf_to_frames(&channels.q[7]);
    output[5] = gd_subcode_bcd_decode(channels.q[2]);
    return 0;
}

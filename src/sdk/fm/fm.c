/* @unit 8c23f014-8c23f774 @fill 00 @shc 5.1r08 -noextra */
extern const char fm_flash_magic[];
typedef unsigned char Uint8;
typedef signed char Sint8;
typedef unsigned short Uint16;
typedef short Sint16;
typedef unsigned int Uint32;
typedef int Sint32;
typedef struct SYS_BT_FL_BLK_INFO {
    Sint32 fmaddr;
    Sint32 size;
} SY_BT_FL_BLKINFO;
extern Sint32 syBtFlGetInfo(Sint32 part, SY_BT_FL_BLKINFO *info);
extern Sint32 syBtFlRead(Sint32 address, void *buffer, Sint32 size);
extern Sint32 syBtFlWrite(Sint32 address, void *buffer, Sint32 size);
extern Sint32 syBtFlDeleteSct(Sint32 address);
typedef struct FMS_BLK_HDR {
    char format_id[16];
    Sint8 blockno;
    Sint8 type;
    Sint8 reserved[64 - 18];
} FM_BLKHDR;
typedef struct FMS_PKT_NRM {
    Uint16 offset;
    Uint8 data[60];
    Uint16 chk;
} FM_PKTN;
typedef struct FMS_WORKAREA {
    Sint16 fmblock;
    Sint16 fmtype;
    Sint32 blk_adr;
    Sint32 blk_size;
    void *blk_buf;
    Sint32 blk_fre_adr;
    Sint32 blk_pat_adr;
    Sint32 blk_pat_size;
    Sint32 exec_mode;
    Sint32 exec_stat;
    Sint32 exec_flag;
    Sint32 exec_ofs;
    Sint32 exec_err;
    void *exec_buf;
    union {
        FM_PKTN packet;
        FM_BLKHDR header;
    } pkt_buf;
} FM_WRK;
extern Uint32 fmcalccrc(Sint32 size, const Uint8 *data);
extern FM_WRK *fm_mng;
extern FM_WRK fm_mng_work; /* fm_mng_work */
int fm_mng_bytes_equal(const char *left, const char *right, long count);
void fm_mng_copy_words(const void *source, void *destination,
                             long bytes);
void fm_mng_copy_bytes(const unsigned char *from, unsigned char *to, long count);
void fm_mng_fill_erased(char *cache, long bytes);
long audio_bitmap_count_leading_zeros(const unsigned char *map, long map_packets);
long flash_build_free_block_bitmap(long used, char *map, long map_packets);
int fm_mng_clear_blank_block(FM_WRK *work, FM_PKTN *packet);
long fm_mng_load_partition(FM_WRK *work);
long fm_mng_rewrite_partition(FM_WRK *work);
long fm_mng_append_block(FM_WRK *work);
long fm_mng_read_block(FM_WRK *work);
long fm_mng_write_step(FM_WRK *work);
long fmMngInit(long bank, void *workspace);
long fmMngFormat(long format);
long fmMngRead(long offset, void *buf);
long fmMngWrite(long offset, void *buf);
long fmMngExecServer(void);
long fmMngGetErr(void);
void fmMngFinish(void);
long fmMngRefresh(void);
long fmMngGetFree(void);

int fm_mng_bytes_equal(const char *left, const char *right, long count)
{
    while (count-- > 0) {
        if (*left++ != *right++) {
            return (0);
        }
    }
    return (1);
}

void fm_mng_copy_words(const void *source, void *destination,
                             long bytes)
{
    const Sint32 *from = source;
    Sint32 *to = destination;
    bytes /= 4;
    while (bytes-- > 0) {
        *to++ = *from++;
    }
}

void fm_mng_copy_bytes(const unsigned char *from, unsigned char *to, long count)
{
    while (count-- > 0) {
        *to++ = *from++;
    }
}

void fm_mng_fill_erased(char *cache, long bytes)
{
    for (; bytes > 0; bytes--) {
        *cache++ = -1;
    }
}

long audio_bitmap_count_leading_zeros(const unsigned char *map, long map_packets)
{
    Sint32 count = 0;
    Sint32 bytes;
    for (bytes = map_packets * 64; bytes > 0; bytes--) {
        Sint8 bits = *map++;
        Sint32 bit;
        for (bit = 8; bit > 0; bit--) {
            if (bits & 0x80) {
                return count;
            }
            bits <<= 1;
            count++;
        }
    }
    return count;
}

long flash_build_free_block_bitmap(long used, char *map, long map_packets)
{
    Sint32 bytes;
    Sint32 bit;
    for (bytes = map_packets * 64; bytes > 0; bytes--) {
        if (used >= 8) {
            *map++ = 0;
            used -= 8;
        } else if (used > 0) {
            Uint8 bits;
            for (bit = 0; bit < 8; bit++) {
                bits <<= 1;
                if (used > 0) {
                    used--;
                } else {
                    bits |= 1;
                }
            }
            *map++ = bits;
        } else {
            *map++ = -1;
        }
    }
    return 0;
}

int fm_mng_clear_blank_block(FM_WRK *work, FM_PKTN *packet)
{
    Uint8 *at = packet->data;
    Sint32 count;
    Uint16 crc;
    for (count = 60; count > 0; count--) {
        if (*at++ != 0xff) {
            return (0);
        }
    }
    crc = fmcalccrc((64 - 2), (Uint8 *)packet);
    if (packet->chk != crc) {
        return (0);
    }
    at = (Uint8 *)packet;
    for (count = 64; count > 0; count--) {
        *at++ = 0xff;
    }
    return (1);
}

long fm_mng_load_partition(FM_WRK *work)
{
    Sint32 address = work->blk_adr;
    Uint8 *cache = work->blk_buf;
    Sint32 result;
    Sint32 map_offset;
    Sint32 remaining;
    Sint32 read_address;
    Uint16 crc;
    FM_PKTN *packet;
    result = syBtFlRead(address, cache, 64);
    if (result == (-1)) {
        return (-1);
    }
    map_offset = (work->blk_pat_adr + 1) * 64;
    result = syBtFlRead(address + map_offset, cache + map_offset,
                        work->blk_pat_size * 64);
    if (result == (-1)) {
        return (-1);
    }
    work->blk_fre_adr = remaining =
        audio_bitmap_count_leading_zeros(cache + map_offset, work->blk_pat_size);
    read_address = address + 64;
    if (work->fmtype == 0) {
        packet = &work->pkt_buf.packet;
        for (; remaining > 0; remaining--, read_address += 64) {
            result = syBtFlRead(read_address, packet, 64);
            if (result == (-1)) {
                return (-1);
            }
            if (packet->offset == 0xffff) {
                break;
            }
            crc = fmcalccrc((64 - 2), (Uint8 *)packet);
            if (packet->chk == crc && packet->offset < work->blk_pat_adr) {
                fm_mng_copy_words(
                    packet, cache + ((packet->offset + 1) * 64),
                    64);
            }
        }
        return 0;
    }
    return (-6);
}

long fm_mng_rewrite_partition(FM_WRK *work)
{
    Sint32 address = work->blk_adr;
    Sint32 write_address;
    Sint32 map_offset;
    Sint32 result;
    Sint32 used;
    Sint32 remaining;
    FM_PKTN *packet;
    if (work->fmtype == 0) {
        packet = work->blk_buf;
        write_address = address;
        result = syBtFlWrite(address, packet++, 64);
        if (result != 64) {
            return (-2);
        }
        write_address += 64;
        used = 0;
        for (remaining = work->blk_pat_adr; remaining > 0;
             remaining--, packet++) {
            if (packet->offset != 0xffff) {
                if (!fm_mng_clear_blank_block(work, packet)) {
                    result =
                        syBtFlWrite(write_address, packet, 64);
                    if (result != 64) {
                        return (-2);
                    }
                    write_address += 64;
                    used++;
                }
            }
        }
        map_offset = (work->blk_pat_adr + 1) * 64;
        flash_build_free_block_bitmap(used, (Sint8 *)packet, work->blk_pat_size);
        result = syBtFlWrite(address + map_offset, packet,
                             work->blk_pat_size * 64);
        if (result != work->blk_pat_size * 64) {
            return (-2);
        }
        work->blk_fre_adr = used;
        return 0;
    }
    return (-6);
}

long fm_mng_append_block(FM_WRK *work)
{
    FM_PKTN *packet;
    Sint32 result;
    Sint32 byte_offset;
    Sint32 map_offset;
    Uint16 crc;
    if (work->fmtype == 0) {
        packet = &work->pkt_buf.packet;
        packet->offset = work->exec_ofs;
        fm_mng_copy_bytes(work->exec_buf, packet->data, 60);
        crc = fmcalccrc((64 - 2), (Uint8 *)packet);
        packet->chk = crc;
        byte_offset = (work->exec_ofs + 1) * 64;
        fm_mng_copy_words(packet, (Uint8 *)work->blk_buf + byte_offset,
                         64);
        if (work->blk_fre_adr >= work->blk_pat_adr) {
            return (-10);
        }
        map_offset = (work->blk_pat_adr + 1) * 64;
        flash_build_free_block_bitmap(work->blk_fre_adr + 1,
                       (Sint8 *)work->blk_buf + map_offset, work->blk_pat_size);
        result = syBtFlWrite(work->blk_adr + map_offset,
                             (Uint8 *)work->blk_buf + map_offset,
                             work->blk_pat_size * 64);
        if (result != work->blk_pat_size * 64) {
            return (-2);
        }
        byte_offset = (work->blk_fre_adr + 1) * 64;
        work->blk_fre_adr++;
        result = syBtFlWrite(work->blk_adr + byte_offset, packet,
                             64);
        if (result != 64) {
            return (-2);
        }
        return 0;
    }
    return (-6);
}

long fm_mng_read_block(FM_WRK *work)
{
    FM_PKTN *slot;
    Uint16 crc;
    if (work->fmtype == 0) {
        slot = (FM_PKTN *)((Uint8 *)work->blk_buf + ((work->exec_ofs + 1) << 6));
        fm_mng_copy_bytes(slot->data, work->exec_buf, 60);
        if (slot->offset != 0xffff) {
            crc = fmcalccrc((64 - 2), (Uint8 *)slot);
            if (slot->chk != crc) {
                return (-4);
            }
        }
        return 0;
    }
    return (-6);
}

long fm_mng_write_step(FM_WRK *work)
{
    Sint32 result;
    Sint32 appended;
    switch (work->exec_flag) {
    case 0:
        appended = fm_mng_append_block(work);
        if (appended == (-10)) {
            work->exec_flag = 1;
            result = 1;
        } else {
            result = appended;
        }
        break;
    case 1:
        result = syBtFlDeleteSct(work->blk_adr);
        if (result == (-1)) {
            result = (-3);
        } else {
            work->exec_flag = 2;
            result = 1;
        }
        break;
    case 2:
        result = fm_mng_rewrite_partition(work);
        break;
    default:
        result = (-2);
        break;
    }
    return result;
}

long fmMngInit(long bank, void *workspace)
{
    SY_BT_FL_BLKINFO info;
    Sint32 result;
    FM_BLKHDR *header;
    if (bank < 1 || bank >= 5) {
        return (-7);
    }
    fm_mng = &fm_mng_work;
    syBtFlGetInfo(bank, &info);
    fm_mng->fmblock = bank;
    fm_mng->blk_adr = info.fmaddr;
    fm_mng->blk_size = info.size;
    fm_mng->blk_pat_size =
        (fm_mng->blk_size + (32768 - 1)) >>
        15;
    fm_mng->blk_pat_adr = (fm_mng->blk_size >> 6) -
                                fm_mng->blk_pat_size - 1;
    fm_mng->blk_buf = workspace;
    fm_mng->exec_mode = 0;
    fm_mng->exec_stat = 0;
    fm_mng->exec_err = 0;
    result = syBtFlRead(fm_mng->blk_adr, &fm_mng->pkt_buf,
                        64);
    if (result == (-1)) {
        return (-1);
    }
    header = &fm_mng->pkt_buf.header;
    result =
        fm_mng_bytes_equal(header->format_id, fm_flash_magic,
                          16 - 4);
    if (!result) {
        return (-8);
    }
    if (fm_mng->fmblock != header->blockno) {
        return (-8);
    }
    fm_mng->fmtype = header->type;
    if (fm_mng->fmtype != 0 &&
        fm_mng->fmtype != 1) {
        return (-8);
    }
    fm_mng_fill_erased(fm_mng->blk_buf, fm_mng->blk_size);
    result = fm_mng_load_partition(fm_mng);
    if (result != 0) {
        return result;
    }
    return 0;
}

long fmMngFormat(long format)
{
    FM_BLKHDR *header;
    Sint32 result;
    if (fm_mng == ((void *)0)) {
        return (-11);
    }
    if (format != 0 && format != 1) {
        return (-6);
    }
    result = syBtFlDeleteSct(fm_mng->blk_adr);
    if (result != 0) {
        return (-3);
    }
    header = &fm_mng->pkt_buf.header;
    fm_mng_copy_bytes((const Uint8 *)fm_flash_magic, (Uint8 *)header->format_id,
                     16);
    fm_mng->fmtype = format;
    header->type = format;
    header->blockno = fm_mng->fmblock;
    result = syBtFlWrite(fm_mng->blk_adr, header, 18);
    if (result != 18) {
        return (-2);
    }
    fm_mng_fill_erased(fm_mng->blk_buf, fm_mng->blk_size);
    result = fm_mng_load_partition(fm_mng);
    if (result != 0) {
        return result;
    }
    return 0;
}

long fmMngRead(long offset, void *buf)
{
    if (fm_mng == ((void *)0)) {
        return (-11);
    }
    if (fm_mng->exec_mode != 0) {
        return (-9);
    }
    if (offset < 0 || offset >= fm_mng->blk_pat_adr) {
        return (-5);
    }
    fm_mng->exec_mode = 1;
    fm_mng->exec_stat = 2;
    fm_mng->exec_ofs = offset;
    fm_mng->exec_buf = buf;
    return 0;
}

long fmMngWrite(long offset, void *buf)
{
    if (fm_mng == ((void *)0)) {
        return (-11);
    }
    if (fm_mng->exec_mode != 0) {
        return (-9);
    }
    if (offset < 0 || offset >= fm_mng->blk_pat_adr) {
        return (-5);
    }
    fm_mng->exec_mode = 2;
    fm_mng->exec_stat = 2;
    fm_mng->exec_ofs = offset;
    fm_mng->exec_buf = buf;
    fm_mng->exec_flag = 0;
    return 0;
}

long fmMngExecServer(void)
{
    if (fm_mng == ((void *)0)) {
        return 0;
    }
    switch (fm_mng->exec_mode) {
    case 0:
        break;
    case 1: {
        Sint32 result = fm_mng_read_block(fm_mng);
        fm_mng->exec_mode = 0;
        if (result != 0) {
            fm_mng->exec_stat = 3;
        } else {
            fm_mng->exec_stat = 1;
        }
        fm_mng->exec_err = result;
        break;
    }
    case 2: {
        Sint32 result = fm_mng_write_step(fm_mng);
        if (result == 1) {
            break;
        }
        fm_mng->exec_mode = 0;
        if (result != 0) {
            fm_mng->exec_stat = 3;
        } else {
            fm_mng->exec_stat = 1;
        }
        fm_mng->exec_err = result;
        break;
    }
    default:
        fm_mng->exec_mode = 0;
        fm_mng->exec_stat = 0;
        break;
    }
    return fm_mng->exec_stat;
}

/* shinobi_fm_mng_get_err */
long fmMngGetErr(void)
{
    if (fm_mng == ((void *)0)) {
        return (-11);
    }
    return fm_mng->exec_err;
}

/* shinobi_fm_mng_finish */
void fmMngFinish(void)
{
    fm_mng = ((void *)0);
}

long fmMngRefresh(void)
{
    Sint32 result;
    if (fm_mng == ((void *)0)) {
        return (-11);
    }
    result = syBtFlDeleteSct(fm_mng->blk_adr);
    if (result == (-1)) {
        result = (-3);
    } else {
        result = fm_mng_rewrite_partition(fm_mng);
    }
    return result;
}

/* fm_mng_remaining_blocks */
long fmMngGetFree(void)
{
    if (fm_mng == ((void *)0)) {
        return (-11);
    }
    return fm_mng->blk_pat_adr - fm_mng->blk_fre_adr;
}

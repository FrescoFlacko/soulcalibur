/* @unit 8c221240-8c221624 @fill EE @shc 5.1r08 -noextra */
/* Adapted from the Katana SDK backup utility in SA2 sdk/backup/vmsutil.c. */

typedef unsigned char Uint8;
typedef unsigned short Uint16;
typedef unsigned int Uint32;
typedef int Sint32;
typedef struct {
    char vms_comment[18];
    char btr_comment[34];
    Uint8 game_name[16];
    void *icon_palette;
    void *icon_data;
    Uint16 icon_num;
    Uint16 icon_speed;
    void *visual_data;
    Uint16 visual_type;
    Uint16 reserved;
    void *save_data;
    Uint32 save_size;
} BUS_BACKUPFILEHEADER;
typedef unsigned long size_t;
extern void *mem_copy_aligned(void *s1, const void *s2, size_t n); /* memcpy */
extern void *memset(void *s, int c, size_t n);
struct image_header {
    char vms_comment[16];
    char btr_comment[32];
    char game_name[16];
    Uint16 icon_num;
    Uint16 icon_speed;
    Uint16 visual_type;
    Uint16 crc;
    Uint32 save_size;
    Uint8 reserved_4c[20];
    Uint16 palette[16];
};
extern Uint32 vms_icon_sizes[3 + 1];
extern Uint32 vms_visual_sizes[3 + 1];
int buMakeBackupFileImage(void *buffer, const BUS_BACKUPFILEHEADER *header);
int buCalcBackupFileSize(unsigned int icon_num, unsigned int visual_type,
                            unsigned int save_size);
int buAnalyzeBackupFileImage(BUS_BACKUPFILEHEADER *header, void *buffer);
unsigned short buCalcCRC(const void *buffer, unsigned int size);

int buMakeBackupFileImage(void *buffer, const BUS_BACKUPFILEHEADER *header)
{
    struct image_header *image;
    Sint32 i;
    char *to;
    const char *from;
    Uint32 icon_bytes;
    Uint32 visual_bytes;
    Uint32 size;
    Uint32 icon_offset;
    Uint32 palette_offset;
    Uint32 visual_offset;
    Uint32 save_offset;
    if (header->icon_num == 0) {
        return ((Sint32)0xffffff00);
    }
    if (header->icon_num > 3) {
        return ((Sint32)0xffffff00);
    }
    if (header->visual_type > 3) {
        return ((Sint32)0xffffff00);
    }
    if (header->icon_palette == ((void *)0)) {
        return ((Sint32)0xffffff00);
    }
    if (header->icon_data == ((void *)0)) {
        return ((Sint32)0xffffff00);
    }
    if (header->visual_type != 0 &&
        header->visual_data == ((void *)0)) {
        return ((Sint32)0xffffff00);
    }
    image = buffer;
    memset(image, 0, 96);
    memset(image->vms_comment, ' ', sizeof(image->vms_comment));
    memset(image->btr_comment, ' ', sizeof(image->btr_comment));
    memset(image->game_name, 0, sizeof(image->game_name));
    to = image->vms_comment;
    from = header->vms_comment;
    for (i = 0; i < 16; i++) {
        if (!*from) {
            break;
        }
        *to++ = *from++;
    }
    to = image->btr_comment;
    from = header->btr_comment;
    for (i = 0; i < 32; i++) {
        if (!*from) {
            break;
        }
        *to++ = *from++;
    }
    to = image->game_name;
    from = (const char *)header->game_name;
    for (i = 0; i < 16; i++) {
        if (!*from) {
            break;
        }
        *to++ = *from++;
    }
    icon_bytes = vms_icon_sizes[header->icon_num & 3];
    visual_bytes = vms_visual_sizes[header->visual_type & 3];
    size = icon_bytes + visual_bytes + header->save_size +
           sizeof(struct image_header);
    image->icon_speed = header->icon_speed;
    image->icon_num = header->icon_num;
    palette_offset = 96;
    icon_offset = sizeof(struct image_header);
    if (header->visual_type == 0 ||
        header->visual_data == ((void *)0)) {
        image->visual_type = 0;
        visual_offset = 0;
    } else {
        image->visual_type = header->visual_type;
        visual_offset = icon_bytes + sizeof(struct image_header);
    }
    if (header->save_size == 0 || header->save_data == ((void *)0)) {
        image->save_size = 0;
        save_offset = 0;
    } else {
        image->save_size = header->save_size;
        save_offset = icon_bytes + visual_bytes + sizeof(struct image_header);
    }
    if (icon_bytes) {
        mem_copy_aligned((char *)buffer + palette_offset, header->icon_palette,
               sizeof(image->palette));
        mem_copy_aligned((char *)buffer + icon_offset, header->icon_data, icon_bytes);
    }
    if (visual_bytes) {
        mem_copy_aligned((char *)buffer + visual_offset, header->visual_data,
               visual_bytes);
    }
    if (header->save_size) {
        mem_copy_aligned((char *)buffer + save_offset, header->save_data,
               header->save_size);
    }
    if (size % 512) {
        memset((char *)buffer + size, 0,
               512 - (size % 512));
    }
    image->crc = buCalcCRC(buffer, size);
    return (size / 512) + ((size % 512) ? 1 : 0);
}

int buCalcBackupFileSize(unsigned int icon_num, unsigned int visual_type,
                            unsigned int save_size)
{
    Uint32 size;
    if (icon_num == 0) {
        return ((Sint32)0xffffff00);
    }
    if (icon_num > 3) {
        return ((Sint32)0xffffff00);
    }
    if (visual_type > 3) {
        return ((Sint32)0xffffff00);
    }
    size = vms_icon_sizes[icon_num] + vms_visual_sizes[visual_type] + save_size +
           sizeof(struct image_header);
    return (size / 512) + ((size % 512) ? 1 : 0);
}

int buAnalyzeBackupFileImage(BUS_BACKUPFILEHEADER *header, void *buffer)
{
    struct image_header *image;
    Sint32 i;
    char *to;
    char *from;
    Uint32 icon_bytes;
    Uint32 visual_bytes;
    Uint32 size;
    Uint16 crc;
    Uint16 saved_crc;
    image = buffer;
    if (image->icon_num == 0) {
        return ((Sint32)0xffffff21);
    }
    if (image->icon_num > 3) {
        return ((Sint32)0xffffff21);
    }
    if (image->visual_type > 3) {
        return ((Sint32)0xffffff21);
    }
    if (image->save_size > 0xe1000) {
        return ((Sint32)0xffffff21);
    }
    icon_bytes = vms_icon_sizes[image->icon_num];
    visual_bytes = vms_visual_sizes[image->visual_type];
    size = icon_bytes + visual_bytes + image->save_size +
           sizeof(struct image_header);
    if (size > 0xe1000) {
        return ((Sint32)0xffffff21);
    }
    to = header->vms_comment;
    from = image->vms_comment;
    for (i = 0; i < 16; i++) {
        *to++ = *from++;
    }
    *to = 0;
    to = header->btr_comment;
    from = image->btr_comment;
    for (i = 0; i < 32; i++) {
        *to++ = *from++;
    }
    *to = 0;
    to = (char *)header->game_name;
    from = image->game_name;
    for (i = 0; i < 16; i++) {
        *to++ = *from++;
    }
    *to = 0;
    header->icon_speed = image->icon_speed;
    header->icon_num = image->icon_num;
    from = (char *)buffer;
    header->icon_palette = (char *)buffer + 96;
    from += sizeof(struct image_header);
    header->icon_data = from;
    from += icon_bytes;
    header->visual_type = image->visual_type;
    if (image->visual_type == 0) {
        header->visual_data = ((void *)0);
    } else {
        header->visual_data = from;
        from += visual_bytes;
    }
    header->save_size = image->save_size;
    if (image->save_size == 0) {
        header->save_data = ((void *)0);
    } else {
        header->save_data = from;
    }
    /* This SDK revision checks the CRC even when the stored CRC is zero. */
    saved_crc = image->crc;
    image->crc = 0;
    crc = buCalcCRC(buffer, size);
    image->crc = saved_crc;
    if (crc != saved_crc) {
        return ((Sint32)0xffffff20);
    }
    return 0;
}

unsigned short buCalcCRC(const void *buffer, unsigned int size)
{
    Uint32 i;
    Sint32 bit;
    Uint32 crc;
    const char *next;
    next = buffer;
    crc = 0;
    for (i = 0; i < size; i++) {
        crc ^= (Uint32)*next++ << 8;
        for (bit = 0; bit < 8; bit++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc = crc << 1;
            }
        }
    }
    return crc;
}

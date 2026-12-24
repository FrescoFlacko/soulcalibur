/* @unit 8c0b6c00-8c0b6f20 -round=zero -speed */
/* Packs and unpacks save blocks: the data is XORed with a rolling 16-bit key, followed by a
   2-byte check sum and the scrambled 8-byte signature.  Also sizes the option pages and the
   save picture. */

#define SAVE_SUM_SEED 0xa2f1 /* start value of the check sum */
#define SAVE_SUM_XOR 0xeb7d /* hides the check sum in the block */
#define SAVE_SUM_SIZE 2
#define SAVE_SIGNATURE_SIZE 8 /* g_save_scramble_key and its final zero */

typedef struct {
    int count;
    int flags;
    int unk_08;
    float y;
    int unk_10[2];
    int *entries;
} Page;

typedef struct {
    int unk_00, width, height, data;
} Image;

typedef struct {
    int unk_00[5];
    int unit;
    int size;
    int unk_1C[11];
    int unk_48[2];
} StageState;

extern char g_save_scramble_key[];
extern Page g_option_pages[];
extern Image g_save_layout[];
extern StageState g_option_menu;
extern void save_calc_file_blocks(void);

/* XOR a string with a rolling key. */
unsigned char *save_scramble_string(unsigned char *out, unsigned char *in, unsigned short key)
{
    register unsigned int letter;
    int rolled;

    while ((letter = *in++) != 0) {
        letter ^= key;
        rolled = key;
        rolled = (rolled >> 5) | (rolled << 11);
        key = rolled * 5 + 1;
        *out++ = letter;
    }
    *out = 0;
    return out;
}

/* Decode a save block; returns -1 if it is damaged.  Three passes, each with its own copy of
   the rolling key: check the sum, check the signature, then write the plain data. */
int save_decode_block(register unsigned char *out, unsigned char *in, int size)
{
    unsigned short sum;
    unsigned int check;
    int data_rolled;
    register unsigned short sum_key;
    unsigned char *from;
    unsigned int data_byte;
    register unsigned short name_start;
    register unsigned int stored_sum;
    register int sum_left;
    register unsigned short data_key;
    register int name_rolled;
    register unsigned int name_byte;
    register int sum_rolled;
    unsigned char *signature;
    register unsigned int expected;
    register unsigned int sum_byte;
    register int packed_sum;
    register int left;
    register unsigned short name_key;

    /* Pass 1: the stored sum gives the key; add up the plain bytes. */
    sum_left = size;
    name_start = in[size] + (in[size + 1] << 8);
    packed_sum = name_start;
    sum_key = ((packed_sum >> 3) | (packed_sum << 13)) ^ SAVE_SUM_XOR;
    from = in;
    sum = SAVE_SUM_SEED;
    for (; sum_left > 0; sum_left--) {
        sum_byte = *from++;
        sum_byte ^= sum_key;
        sum_rolled = (sum_key >> 1) | (sum_key << 15);
        sum_key = sum_rolled * 5 + 1;
        sum_byte &= 0xff;
        sum += sum_byte * 7;
    }
    stored_sum = *from++;
    stored_sum |= *from++ << 8;
    check = (unsigned short)((stored_sum >> 3) | (stored_sum << 13));
    check ^= SAVE_SUM_XOR;
    if (check != sum)
        return -1;

    /* Pass 2: the signature uses the stored sum, still packed, as its key. */
    signature = (unsigned char *)g_save_scramble_key;
    name_key = name_start;
    do {
        name_byte = *from++;
        expected = *signature++;
        name_byte ^= name_key;
        name_byte &= 0xff;
        name_rolled = (name_key >> 5) | (name_key << 11);
        name_key = name_rolled * 5 + 1;
        if (name_byte != expected)
            return -1;
    } while (*signature);

    /* Pass 3: unpack the data. */
    data_key = check;
    for (left = size; left > 0; left--) {
        data_byte = *in++;
        data_byte ^= data_key;
        data_byte &= 0xff;
        data_rolled = (data_key >> 1) | (data_key << 15);
        data_key = data_rolled * 5 + 1;
        *out++ = data_byte;
    }
    return 0;
}

/* The sum and the signature follow the data.  Inlined by -speed. */
static int packed_size(register int size)
{
    return size + SAVE_SUM_SIZE + SAVE_SIGNATURE_SIZE;
}

/* Encode a save block; returns its packed size. */
int save_encode_block(unsigned char *out, register unsigned char *in, int size)
{
    register int sum_left;
    register int left;
    register unsigned short sum = SAVE_SUM_SEED;
    register int rolled;
    register unsigned int sum_byte;
    unsigned char *signature;
    register int hidden_sum;
    register unsigned char *sum_from;
    register int packed_sum;
    register unsigned char *to;
    register unsigned short key;
    register unsigned int data_byte;
    register unsigned short name_key;
    register unsigned char *from;

    sum_from = in;
    for (sum_left = size; sum_left > 0; sum_left--) {
        sum_byte = *sum_from++;
        sum += sum_byte * 7;
    }
    to = out;
    from = in;
    key = sum;
    left = size;
    for (; left > 0; left--) {
        data_byte = *from++;
        data_byte ^= key;
        rolled = (key >> 1) | (key << 15);
        key = rolled * 5 + 1;
        *to++ = data_byte;
    }
    sum ^= SAVE_SUM_XOR;
    hidden_sum = sum;
    packed_sum = (hidden_sum << 3) | (hidden_sum >> 13);
    *to = packed_sum;
    to++;
    *to = (unsigned short)packed_sum >> 8;
    to++;
    signature = to;
    name_key = packed_sum;
    save_scramble_string(signature, (unsigned char *)g_save_scramble_key, name_key);
    return packed_size(size);
}

/* Count the menu entries of each page and add up the save image size. */
void option_init_pages(void)
{
    register int pages_left;
    register Image *image;
    register Page *page;
    register int total;
    register int row_height;
    register int *entry;
    register StageState *menu;

    page = g_option_pages;
    pages_left = 7;
    do {
        entry = page->entries;
        total = 0;
        while (*entry) {
            total++;
            entry++;
        }
        page->count = total;
        if (page->flags & 2) {
            if (page->flags & 4)
                row_height = 24;
            else
                row_height = 16;
            page->y = (300 - total * row_height) / total + row_height;
        }
        page++;
    } while (--pages_left);
    image = g_save_layout;
    menu = &g_option_menu;
    total = 0;
    for (; image->data; image++)
        total += image->width * image->height;
    menu->unit = 0;
    menu->size = total + 10;
    menu->unk_48[0] = 0;
    save_calc_file_blocks();
}

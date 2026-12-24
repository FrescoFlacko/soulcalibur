/* @unit 8c0f26e0-8c0f29c0 -round=zero -speed */
/* Rankings: builds the web page that sends the records to the ranking site. */

#define UPLOAD_TIME_ATTACK 0
#define UPLOAD_SURVIVAL 1
#define UPLOAD_EXTRA_SURVIVAL 2

extern char g_ranking_sixbit_alphabet[];
extern char g_ranking_sixbit_zero_chars[];
extern char g_system_console_id[];
extern char g_ranking_upload_html_head[];
extern char g_ranking_upload_html_tail[];
extern int rand(void);
extern void *memset(void *p, int c, unsigned int n);
extern void *mem_copy_aligned(void *dst, const void *src, unsigned int n); /* memcpy */
extern int character_is_unlocked(int id);
extern int ranking_get_time_attack_time(int id);
extern int ranking_get_survival_wins(int id);
extern int ranking_get_extra_survival_wins(int id);

int ranking_encode_sixbit(int value)
{
    value %= 64;
    if (value == 0)
        return g_ranking_sixbit_zero_chars[rand() % 4];
    return g_ranking_sixbit_alphabet[value];
}

void ranking_encode_word(register unsigned int v, char *out)
{
    out[0] = ranking_encode_sixbit(v & 0x3F);
    out[1] = ranking_encode_sixbit((v & 0xFC0) >> 6);
    out[2] = ranking_encode_sixbit((v & 0x3F000) >> 12);
    out[3] = ranking_encode_sixbit((v & 0xFC0000) >> 18);
    out[4] = ranking_encode_sixbit((v & 0x3F000000) >> 24);
    out[5] = ranking_encode_sixbit((v & 0xC0000000) >> 30 & 3);
}

int ranking_build_upload_page(char *out, char *text)
{
    unsigned int id_high;
    int sum;
    int length;
    int i, k, result;
    unsigned int id_low;

    text[0] = '1';
    text[1] = '0';
    id_high = g_system_console_id[0] << 16 | g_system_console_id[1] << 8 | g_system_console_id[2];
    id_low = g_system_console_id[3] << 16 | g_system_console_id[4] << 8 | g_system_console_id[5];
    ranking_encode_word(id_high, text + 2);
    ranking_encode_word(id_low, text + 8);
    length = 14;
    for (i = 0; i < 21; i++) {
        if (i == 10 || i == 0)
            continue;
        if (character_is_unlocked(i))
            text[length] = ranking_encode_sixbit(rand() % 32 + 32);
        else
            text[length] = ranking_encode_sixbit(rand() % 32);
        length++;
    }
    for (k = 0; k < 3; k++) {
        sum = 0;
        for (i = 0; i < 21; i++) {
            if (i == 10 || i == 0)
                continue;
            switch (k) {
            case UPLOAD_TIME_ATTACK:
                result = ranking_get_time_attack_time(i);
                break;
            case UPLOAD_SURVIVAL:
                result = ranking_get_survival_wins(i);
                break;
            case UPLOAD_EXTRA_SURVIVAL:
                result = ranking_get_extra_survival_wins(i);
                break;
            }
            sum += result;
            ranking_encode_word(result, text + length);
            length += 6;
        }
        ranking_encode_word(sum, text + length);
        ranking_encode_word(-1, (length += 6) + text);
        length += 6;
    }
    memset(out, 0, 64);
    i = 64;
    mem_copy_aligned(out + i, g_ranking_upload_html_head, 317);
    i += 317;
    mem_copy_aligned(out + i, text, length);
    i += length;
    mem_copy_aligned(out + i, g_ranking_upload_html_tail, 65);
    i += 65;
    return i;
}

int ranking_get_upload_page_size(void)
{
    return 857;
}

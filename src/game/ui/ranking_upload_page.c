/* @unit 8c0f26e0-8c0f29c0 -round=zero -speed */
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

int ranking_encode_sixbit(int n)
{
    n %= 64;
    if (n == 0)
        return g_ranking_sixbit_zero_chars[rand() % 4];
    return g_ranking_sixbit_alphabet[n];
}

void ranking_encode_word(register unsigned int v, char *s)
{
    s[0] = ranking_encode_sixbit(v & 0x3F);
    s[1] = ranking_encode_sixbit((v & 0xFC0) >> 6);
    s[2] = ranking_encode_sixbit((v & 0x3F000) >> 12);
    s[3] = ranking_encode_sixbit((v & 0xFC0000) >> 18);
    s[4] = ranking_encode_sixbit((v & 0x3F000000) >> 24);
    s[5] = ranking_encode_sixbit((v & 0xC0000000) >> 30 & 3);
}

int ranking_build_upload_page(char *out, char *s)
{
    unsigned int a;
    int sum;
    int n;
    int i, k, r;
    unsigned int b;

    s[0] = '1';
    s[1] = '0';
    a = g_system_console_id[0] << 16 | g_system_console_id[1] << 8 | g_system_console_id[2];
    b = g_system_console_id[3] << 16 | g_system_console_id[4] << 8 | g_system_console_id[5];
    ranking_encode_word(a, s + 2);
    ranking_encode_word(b, s + 8);
    n = 14;
    for (i = 0; i < 21; i++) {
        if (i == 10 || i == 0)
            continue;
        if (character_is_unlocked(i))
            s[n] = ranking_encode_sixbit(rand() % 32 + 32);
        else
            s[n] = ranking_encode_sixbit(rand() % 32);
        n++;
    }
    for (k = 0; k < 3; k++) {
        sum = 0;
        for (i = 0; i < 21; i++) {
            if (i == 10 || i == 0)
                continue;
            switch (k) {
            case 0:
                r = ranking_get_time_attack_time(i);
                break;
            case 1:
                r = ranking_get_survival_wins(i);
                break;
            case 2:
                r = ranking_get_extra_survival_wins(i);
                break;
            }
            sum += r;
            ranking_encode_word(r, s + n);
            n += 6;
        }
        ranking_encode_word(sum, s + n);
        ranking_encode_word(-1, (n += 6) + s);
        n += 6;
    }
    memset(out, 0, 64);
    i = 64;
    mem_copy_aligned(out + i, g_ranking_upload_html_head, 317);
    i += 317;
    mem_copy_aligned(out + i, s, n);
    i += n;
    mem_copy_aligned(out + i, g_ranking_upload_html_tail, 65);
    i += 65;
    return i;
}

int ranking_get_upload_page_size(void)
{
    return 857;
}

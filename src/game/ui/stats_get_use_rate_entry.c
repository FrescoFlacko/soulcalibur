/* @unit 8c0e2b60-8c0e2d00 -round=zero -speed */
/* Entry of the use rate list; also replaces special and banned initials. */
#include "game/save.h"

extern char g_ranking_default_name[], g_ranking_name_list_end[], g_ranking_wrong_name_debug_fmt[];

extern int text_compare_initials(char *a, char *b);
extern void debug_log_stub(char *fmt, ...);

void stats_get_use_rate_entry(RatePair *out, int index)
{
    out->id = g_character_stats.use_rates[index].id;
    out->rate = g_character_stats.use_rates[index].rate;
}

int ranking_filter_name(char *name)
{
    register int i = 0;
    register int length = 0;

    if (*name == 0)
        strcpy(name, g_ranking_default_name);
    while (text_compare_initials(g_ranking_secret_initials[i], g_ranking_name_list_end)) {
        if (strcmp(name, g_ranking_secret_initials[i]) == 0) {
            strcpy(name, g_ranking_secret_initials_result[i]);
            length = strlen(name);
            break;
        }
        i++;
    }
    i = 0;
    while (text_compare_initials(g_ranking_banned_initials[i], g_ranking_name_list_end)) {
        if (strcmp(name, g_ranking_banned_initials[i]) == 0) {
            if (0)
                debug_log_stub(g_ranking_wrong_name_debug_fmt); /* SHC regalloc barrier */
            while (0)
                ; /* SHC regalloc barrier */
            i = rand() / 697;
            strcpy(name, g_ranking_replacement_initials[i]);
            length = strlen(name);
            break;
        }
        i++;
    }
    return length;
}

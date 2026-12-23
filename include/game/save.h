/* Saved progress at 8C336820: rankings, per-character records, unlock flags and the arcade line-up. */
#ifndef BAND6_SAVE_H
#define BAND6_SAVE_H

#include "game/opening_setup.h"

typedef struct {
    unsigned int score;
    unsigned char id;
    char unk_5;
    char name[6];
} RankEntry;

typedef struct {
    unsigned short wins, losses, draws;
    short pad_6;
} KeyRecord;

typedef struct {
    short use_count;
    short arcade_clears;
} CharCount;

typedef struct {
    RankEntry arcade_ranking[22];
    RankEntry unk_108[22];
    RankEntry time_attack_ranking[22];
    RankEntry survival_ranking[22];
    RankEntry extra_survival_ranking[22];
    KeyRecord battle_records[21];
    char pad_5D0[0x5D8 - 0x5D0];
    CharCount character_counts[21];
    char pad_62C[0x630 - 0x62C];
    unsigned int play_time;
    int extra_modes_unlocked;
    int modes_seen;
    int stages_seen;
    int stages_unlocked;
    int items_unlocked;
    int exhibitions_seen;
    unsigned char cast[0x20];    /* line-up in use: characters */
    unsigned char cast_costumes[0x20];    /* and their costumes */
    unsigned char saved_cast[0x20];    /* the saved line-up */
    unsigned char saved_cast_costumes[0x20];
    char pad_6CC[0x70C - 0x6CC];
    int cast_type;                    /* line-up: 0 default, 1 clear, 2 saved */
} SaveState;

typedef struct {
    int pad_0;
    int pad_4;
    int value;
} KeyMode;

typedef struct {
    int id;
    float rate;
} RatePair;

typedef struct {
    int id;
    unsigned int count;
} CountPair;

typedef struct {
    RatePair use_rates[21];
    RatePair win_rates[21];
} RateTable;

extern SaveState g_save_records;
extern RateTable g_character_stats;
extern KeyMode g_option_item_opening_type[];
extern KeyMode g_option_item_opening_loop[];
extern int g_opening_cast_type;
extern int g_opening_default_cast[];
extern int g_opening_cast_play_count;
extern int g_ranking_character_order[];         /* the characters in ranking order */
extern char g_character_initials[][4];       /* default ranking names */
extern char *g_ranking_secret_initials[];
extern char *g_ranking_secret_initials_result[];
extern char *g_ranking_banned_initials[];
extern char *g_ranking_replacement_initials[];
extern int g_system_mode;
extern int g_opening_face_characters[];
extern int g_opening_scene_costumes[];
extern int g_opening_scene_by_character[];
extern int g_opening_scene_characters[];

extern int character_is_unlocked(int id);
extern int character_count_unlocked(void);
extern int character_pick_random_no_repeat(Fighter *p, int mask);
extern int character_get_rival(int id);
extern void fighter_clear_character_history(Fighter *p);
extern void ranking_set_board(int n);
extern void math_sort_int_pairs(CountPair *p, int n, int dir);
extern void math_sort_float_pairs(RatePair *p, int n, int dir);
extern char *strcpy(char *dst, char *src);
extern int strcmp(char *a, char *b);
extern int strlen(char *s);
extern int rand(void);

#endif

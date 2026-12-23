/* Character and stage select at 8c0e2f00-8c0e9000. */
#ifndef BAND6_SELECT_H
#define BAND6_SELECT_H

#include "game/opening_setup.h"

typedef struct {
    unsigned short held;
    unsigned short trigger;
    unsigned short pad_4;
    unsigned short repeat;
} Pad;

#define PAD_START 0x0004
#define PAD_UP 0x1000
#define PAD_DOWN 0x2000
#define PAD_LEFT 0x0800
#define PAD_RIGHT 0x0400

typedef struct {
    Pad *pad;
    int side;
    int flags;
    int state;
    void (*func)(void);
    short fighter;                  /* what the cursor is on */
    short costume;
    short weapon;
    short pad_1A;
    short pad_1C;
    short locked_costume;
    char is_metal;
    char pad_21[0x24 - 0x21];
    int col;
    int row;
    int team_cursor;
    int team_cursor_max;
    int pick_unusable;
    float pad_38;
    int pad_3C;
    char pad_40[0x44 - 0x40];
    short fighters[8];              /* the team picked so far */
    short costumes[8];
    short weapons[8];
    char metal_flags[8];
    int count;
    int size;
    int random_start;
    int unk_88;
    int unk_8C;
    int unk_90;
    int stage_step;
    int unk_98;
} Pick;

typedef struct {
    char *unk_000;
    int nfighter;
    unsigned char open[22][3];      /* costume unlocked */
    char pad_04A[0x4C - 0x4A];
    int time_left;
    int unk_050;
    char pad_054[0x60 - 0x54];
    int wait_time;
    Pick pick[2];
    Pick *cur;
    Pick *other;
    int last_control_type[2];
    int last_side;
    int random_allowed;
    int stage;
    int stage_variant;
    char pad_1BC[0x1C0 - 0x1BC];
    int ncol[2];
    int nrow;
    int grid[2][11];
    char pad_224[0x96C - 0x224];
    int stage_list[20];
    int nstage;
    int stage_slide_frame;
    int full_panels;
    int screen_kind;
    int panel_mode;
    int draw_background_on;
    char pad_9D4[0x9D8 - 0x9D4];
    int new_marks_on;
    void (*moved)(void);
    int (*usable)(void);
    void (*get_use_count)(void);
    int preview_state;
    int preview_stage;
    int preview_macroblock;
    int preview_step;
} Select;

typedef struct {
    int fighter[2][8];
    int costume[2][8];
    int weapons[2][8];
    int n[2];
    int random_start[2];
    int bout_opponents[2][8];
    unsigned int bout_results[2][8];
    float damage_dealt[2];
    unsigned int ring_outs[2];
} Teams;

typedef struct {
    char pad_000[0x64];
    int mode;
    char pad_068[0x154 - 0x68];
    int unk_154;
    char pad_158[0x33C - 0x158];
    int streak_side;
} GameMode;

typedef struct {
    char pad_000[0x118];
    int paused;
    char pad_11C[0x480 - 0x11C];
    int unk_480;
} DebugWork;

extern Select g_mode_work;
extern GameMode g_match;
extern DebugWork g_system;
extern int g_system_paused;
extern int g_win_streak_side;

extern int rand(void);
extern void fighter_clear_character_history(Fighter *p);
extern int character_pick_random(Fighter *p, int mask);
extern void fighter_push_character_history(Fighter *p, int n);
extern int stage_get_variant_id(int stage, int variant);
extern int stage_is_unlocked(int id);
extern void bgm_fade_in(int n);
extern void bgm_play(int n);
extern void sound_play_se(int kind, int number, int arg, int voice);
extern void showcase_unlock_pad(void);
extern void stage_pick_random_released(void);
extern int save_is_metal_mode_unlocked(void);

#endif

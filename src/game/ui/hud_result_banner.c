/* @unit 8c01d400-8c01dc80 -round=zero -speed */
#include "game/battle.h"

typedef struct { short unk_00[10]; short rival; short rival_stage; short unk_18[2]; short second_rival; short second_rival_stage; short unk_20[4]; } CharacterSetup;
typedef struct { int offset; int size; } FilePart;
typedef struct { int level; int step; int base; int data; int end; } Load;
typedef struct { char head[0x2c8000]; char area[2][0x262000]; } Arena;

extern signed char g_character_list_all[], g_random_character_pool_1[], g_random_character_pool_2[], g_random_character_pool_3[], g_random_character_pool_4[], g_random_character_pool_5[], g_random_character_pool_6[], g_random_character_pool_7[];
extern ColorWork g_scratch_work;
extern int rand(void);
extern int fighter_character_history_has(Fighter *f, int id);
extern void fighter_clear_character_history(Fighter *f);
extern void fighter_push_character_history(Fighter *f, int id);
extern System g_system;
extern GameState g_match;
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern short g_player_ports[2];
extern char k_fmt_now_loading[], k_fmt_press_start_to_exit[], k_fmt_view_results_l_r[], k_fmt_view_results_c_z[], k_fmt_result_banner[];
extern signed char g_character_select_order[];
extern signed char g_home_stage_by_character_order[];
extern CharacterSetup g_character_setup_table[];
extern int g_system_blink_32;
extern int g_system_tick;
extern int g_rival_is_alternative;
extern int g_bgm_track_name;
extern char k_fmt_bgm_name[];
extern Load g_mode_work;
extern int g_work_ram;
extern unsigned short g_ending_bgm_table[];
extern int archive_read_file(int kind, int a, int b, int buf, int c, int *done);
extern void bgm_play();
extern Fighter g_fighters[2];
extern unsigned short g_unlock_reward_table[];
extern void pause_menu_close(void);
extern void game_reset_session(void);
extern void input_set_soft_reset_enabled();
extern void mode_change();
extern void mode_set_return_mode();
extern int save_count_cleared_characters(void);
extern int save_is_inferno_unlocked(void);

int character_is_unlocked(int id);

void hud_draw_now_loading(void)
{
    register int v1;
    GameState *v0;
    text_printf_centered(320.0f, 432.0f, k_fmt_now_loading, 0xffe8e8e8);
    v0 = &g_match;
    v0 = v0;
    v0->subtitle_state = 0;
    v0->subtitle_text = 0;
    v1 = 0;
    v0->subtitle_time = v1;
}

int input_get_trigger_label_ports(void)
{
    int tmp;
    register int tmp2;
    int tmp3;
    System *sys;
    register int n = 0;
    register short *id;

    sys = &g_system;
    id = g_player_ports;
    tmp = 0;
    if (sys->key[id[tmp]] & 0x80)
        n = 1;
    tmp2 = 0x80;
    if (sys->key[id[1]] & tmp2)
        n = n | 2;
    return n;
}

void replay_draw_exit_prompt(int n)
{
    register char *text = g_system_blink_32 ? k_fmt_press_start_to_exit : 0;

    switch (n) {
    case 7:
        if (text == 0)
            return;
        if (g_system_tick & 0x40) {
            int k = input_get_trigger_label_ports();
            char *a = k_fmt_view_results_l_r;
            char *b = k_fmt_view_results_c_z;
            switch (k) {
            case 0:
                text = a;
                break;
            case 3:
                text = b;
                break;
            default:
                text = g_system_tick & 0x80 ? a : b;
                break;
            }
        }
    }
    if (text)
        text_printf_centered(320.0f, 420.0f, text);
}

void hud_draw_result_banner(char *text, int raised, int y)
{
    text_printf_centered(320.0f, 240.0f + (float)(y - (raised != 0) * 60 + 80) * 1.0909091f, k_fmt_result_banner, 1.0f, 0xffe8e8e8, 11, 2000.00013f, text);
}

int character_get_home_stage_by_order(int i)
{
    return g_home_stage_by_character_order[i];
}

int character_get_id_by_order(int i)
{
    return g_character_select_order[i];
}

int character_get_rival(int i)
{
    CharacterSetup *p = &g_character_setup_table[i];
    int a = p->rival;
    int b = p->second_rival;

    g_rival_is_alternative = 0;
    if (*g_match.pad[3] & 0x40)
        return a;
    if (b && character_is_unlocked(b)) {
        g_rival_is_alternative = 1;
        return b;
    }
    return a;
}

int character_get_rival_stage(int i)
{
    CharacterSetup *p = &g_character_setup_table[i];

    if (g_rival_is_alternative)
        return p->second_rival_stage;
    return p->rival_stage;
}

void hud_draw_bgm_name(void)
{
    char buf[256];
    System *sys = &g_system;

    if (sys->unk_00F0 || !sys->demo_kind)
        text_printf_centered(320.0f, 400.0f, k_fmt_bgm_name, 0xff00e800, 2000.00013f, g_bgm_track_name);
}

#define ALIGN32(x) ((x) + 31 & -32)
#define ABS(x) ((x) < 0 ? -(x) : (x))

void ending_load_start(Fighter *f)
{
    int buf;
    int *p;
    System *sys;
    Load *load;

    buf = ALIGN32((int)(((Arena *)g_work_ram)->area + f->opponent_side));
    sys = &g_system;
    sys->busy[0] = 0;
    sys->load_end = archive_read_file(7, 0, 0, buf, 0, &sys->busy[0]);
    load = &g_mode_work;
    load->base = buf;
    buf += 0x20000;
    sys->busy[1] = 0;
    sys->second_load_end = archive_read_file(7, f->character.i_5C30, 0, buf, 0, &sys->busy[1]);
    load->data = buf;
    load->end = 0;
}

static int part_size(FilePart *part)
{
    return ABS(part->size);
}

int ending_load_poll(void)
{
    System *sys = &g_system;
    Load *load;
    register int *p = &sys->busy[0];

    if (*p)
        *p = 0;
    load = &g_mode_work;
    p = &sys->busy[1];
    if (*p) {
        FilePart *part;

        *p = 0;
        load->end = ALIGN32(load->data + ((part = (FilePart *)sys->second_load_end)->size < 0 ? -part->size : part->size));
    }
    if (load->end)
        return 1;
    return 0;
}

void ending_play_bgm(Fighter *f)
{
    bgm_play(g_ending_bgm_table[f->character.i_5C30]);
}

void input_set_active_pad(Fighter *f)
{
    g_match.pad[3] = &f->gamepad_held.w_7878;
}

void pause_give_up(void)
{
    Fighter *f = &g_fighters[g_system.pause_player];
    Fighter *opp = f->opponent;

    pause_menu_close();
    f->defeat_kind = 6;
    opp->round_wins = opp->unk_7CC0 = opp->rounds_to_win - 1;
}

void mode_return_to_scene(int n)
{
    int t = g_match.rule;

    game_reset_session();
    g_match.rule = t;
    input_set_soft_reset_enabled(0);
    mode_change(32);
    mode_set_return_mode(n);
}

int unlock_get_reward(int i)
{
    if (i > 20)
        i = 20;
    return g_unlock_reward_table[i];
}

/* the same lookup as 8C01D884, inlined here */
static int item_id_at(int i)
{
    int k = i > 20 ? 20 : i;

    return g_unlock_reward_table[k];
}

int character_is_unlocked(int id)
{
    int n = save_count_cleared_characters() < 20 ? save_count_cleared_characters() : 20;
    int i;

    switch (id) {
    case 2:
    case 7:
    case 8:
    case 9:
    case 14:
    case 15:
    case 16:
    case 20:
        for (i = 0; i <= n; i++) {
            if (item_id_at(i) == id)
                return 1;
        }
        break;
    case 19:
        if (save_is_inferno_unlocked())
            return 1;
        break;
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 11:
    case 12:
    case 13:
    case 17:
    case 18:
        return 1;
    }
    return 0;
}

int character_is_unlocked_for_ai(int id)
{
    return character_is_unlocked(id);
}

int character_is_unlocked_for_demo(int id)
{
    return character_is_unlocked(id);
}

int character_count_unlocked(void)
{
    int i;
    int n = 0;

    for (i = 0; i < 32; i++) {
        if (character_is_unlocked(i))
            n++;
    }
    return n;
}

#define TEST(bit, cond) if (flags & (bit) && (cond)) ok = 0

/* Random character from one of the lists, filtered by the flags. The `if (0)` lines emit no code; they only set
 * the compiler's register order. */
int character_pick_random(Fighter *f, int flags)
{
    signed char list[32];
    signed char *p = list;
    signed char *src;
    int n = 0;
    signed char *base = p;
    ColorWork *w;
    int skip;

    switch ((flags >> 5) & 7) {
    default:
        src = g_character_list_all;

        if (0) f = f->opponent; /* SHC regalloc barrier */
        break;
    case 1:
        src = g_random_character_pool_1;

        break;
    case 2:
        src = g_random_character_pool_2;
        if (0) w->has_last_pick = 1; /* SHC regalloc barrier */
        break;
    case 3:
        src = g_random_character_pool_3;

        break;
    case 4:
        src = g_random_character_pool_4;

        break;
    case 5:
        src = g_random_character_pool_5;

        break;
    case 6:
        src = g_random_character_pool_6;

        break;
    case 7:
        src = g_random_character_pool_7;

        break;
    }
    skip = flags & 31;

    for (; *src != 127; src++) {
        int ok = 1;

        signed char id = *src;

        if (flags & 0x4000)
            if (id == 20 || id == 19)
                ok = 0;

        if (flags & 0x2000)
            if (!character_is_unlocked(id))
                ok = 0;
        if (flags & 0x1000)
            if (fighter_character_history_has(f, id) == 1)
                ok = 0;
        if (flags & 0x800)
            if (id == 19)
                ok = 0;
        if (flags & 0x400)
            if (id == f->opponent->character.i_5C30)
                ok = 0;

        if (flags & 0x200)
            if (id == g_match.player_fighter->character.i_5C30)
                ok = 0;
        if (id == skip)
            ok = 0;
        if (ok) {
            *p++ = id;
            n++;
        }
    }
    w = &g_scratch_work;
    if (n == 0)
        w->has_last_pick = 1;
    else
        w->has_last_pick = 0;
    return base[(int)((float)(rand() & 0x7fff) * (float)n * 0.000030517578125f)];
}

int character_pick_random_no_repeat(Fighter *f, int flags)
{
    register int id = character_pick_random(f, flags);
    ColorWork *w;

    if ((w = &g_scratch_work)->has_last_pick != 0) {
        int last = w->last_pick;
        fighter_clear_character_history(f);
        while ((id = character_pick_random(f, flags)) == last)
            ;
    }
    fighter_push_character_history(f, id);
    w->last_pick = id;
    return id;
}

/* @unit 8c01d400-8c01dc80 -round=zero -speed */
/* Banners and prompts after a fight, loading the ending, rivals, and which characters are
   unlocked. */
#include "game/battle.h"
#include "game/sc_ui_defs.h"

typedef struct {
    short unk_00[10];
    short rival;
    short rival_stage;
    short unk_18[2];
    short second_rival;
    short second_rival_stage;
    short unk_20[4];
} CharacterSetup;
typedef struct {
    int offset;
    int size;
} FilePart;
typedef struct {
    int level;
    int step;
    int base;
    int data;
    int end;
} Load;
typedef struct {
    char head[0x2c8000];
    char area[2][0x262000];
} Arena;

extern signed char g_character_list_all[], g_random_character_pool_1[], g_random_character_pool_2[],
    g_random_character_pool_3[], g_random_character_pool_4[], g_random_character_pool_5[],
    g_random_character_pool_6[], g_random_character_pool_7[];
extern ColorWork g_scratch_work;
extern int rand(void);
extern int fighter_character_history_has(Fighter *f, int id);
extern void fighter_clear_character_history(Fighter *f);
extern void fighter_push_character_history(Fighter *f, int id);
extern System g_system;
extern GameState g_match;
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern short g_player_ports[2];
extern char k_fmt_now_loading[], k_fmt_press_start_to_exit[], k_fmt_view_results_l_r[],
    k_fmt_view_results_c_z[], k_fmt_result_banner[];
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
    register int no_subtitle;
    GameState *game;
    text_printf_centered(SC_SCREEN_CENTER_X, 432.0f, k_fmt_now_loading, SC_COLOR_WHITE);
    game = &g_match;
    game = game;
    game->subtitle_state = 0;
    game->subtitle_text = 0;
    no_subtitle = 0;
    game->subtitle_time = no_subtitle;
}

int input_get_trigger_label_ports(void)
{
    int first;
    register int key_down;
    int unused_index;
    System *sys;
    register int ports = 0;
    register short *id;

    sys = &g_system;
    id = g_player_ports;
    first = 0;
    if (sys->key[id[first]] & 0x80)
        ports = 1;
    key_down = 0x80;
    if (sys->key[id[1]] & key_down)
        ports = ports | 2;
    return ports;
}

void replay_draw_exit_prompt(int rule)
{
    register char *text = g_system_blink_32 ? k_fmt_press_start_to_exit : 0;

    switch (rule) {
    case SC_RULE_TEAM_BATTLE:
        if (text == 0)
            return;
        if (g_system_tick & 0x40) {
            int k = input_get_trigger_label_ports();
            char *pad_text = k_fmt_view_results_l_r;
            char *stick_text = k_fmt_view_results_c_z;
            switch (k) {
            case 0:
                text = pad_text;
                break;
            case 3:
                text = stick_text;
                break;
            default:
                text = g_system_tick & 0x80 ? pad_text : stick_text;
                break;
            }
        }
    }
    if (text)
        text_printf_centered(SC_SCREEN_CENTER_X, 420.0f, text);
}

void hud_draw_result_banner(char *text, int raised, int y)
{
    text_printf_centered(SC_SCREEN_CENTER_X,
                         240.0f + (float)(y - (raised != 0) * 60 + 80) * 1.0909091f,
                         k_fmt_result_banner, 1.0f, SC_COLOR_WHITE, 11, 2000.00013f, text);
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
    CharacterSetup *character_setup = &g_character_setup_table[i];
    int rival = character_setup->rival;
    int second_rival = character_setup->second_rival;

    g_rival_is_alternative = 0;
    if (*g_match.pad[3] & 0x40)
        return rival;
    if (second_rival && character_is_unlocked(second_rival)) {
        g_rival_is_alternative = 1;
        return second_rival;
    }
    return rival;
}

int character_get_rival_stage(int i)
{
    CharacterSetup *character_setup = &g_character_setup_table[i];

    if (g_rival_is_alternative)
        return character_setup->second_rival_stage;
    return character_setup->rival_stage;
}

void hud_draw_bgm_name(void)
{
    char buffer[256];
    System *sys = &g_system;

    if (sys->unk_00F0 || !sys->demo_kind)
        text_printf_centered(SC_SCREEN_CENTER_X, 400.0f, k_fmt_bgm_name, SC_COLOR_GREEN,
                             2000.00013f, g_bgm_track_name);
}

#define ALIGN32(x) ((x) + 31 & -32)
#define ABS(x) ((x) < 0 ? -(x) : (x))

void ending_load_start(Fighter *fighter)
{
    int buffer;
    int *unused_flag;
    System *sys;
    Load *load;

    buffer = ALIGN32((int)(((Arena *)g_work_ram)->area + fighter->opponent_side));
    sys = &g_system;
    sys->busy[0] = 0;
    sys->load_end = archive_read_file(7, 0, 0, buffer, 0, &sys->busy[0]);
    load = &g_mode_work;
    load->base = buffer;
    buffer += 0x20000;
    sys->busy[1] = 0;
    sys->second_load_end =
        archive_read_file(7, fighter->character.i_5C30, 0, buffer, 0, &sys->busy[1]);
    load->data = buffer;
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
    register int *busy = &sys->busy[0];

    if (*busy)
        *busy = 0;
    load = &g_mode_work;
    busy = &sys->busy[1];
    if (*busy) {
        FilePart *part;

        *busy = 0;
        load->end = ALIGN32(load->data + ((part = (FilePart *)sys->second_load_end)->size < 0
                                              ? -part->size
                                              : part->size));
    }
    if (load->end)
        return 1;
    return 0;
}

void ending_play_bgm(Fighter *fighter)
{
    bgm_play(g_ending_bgm_table[fighter->character.i_5C30]);
}

void input_set_active_pad(Fighter *fighter)
{
    g_match.pad[3] = &fighter->gamepad_held.w_7878;
}

void pause_give_up(void)
{
    Fighter *fighter = &g_fighters[g_system.pause_player];
    Fighter *opp = fighter->opponent;

    pause_menu_close();
    fighter->defeat_kind = SC_DEFEAT_GIVE_UP;
    opp->round_wins = opp->unk_7CC0 = opp->rounds_to_win - 1;
}

void mode_return_to_scene(int mode)
{
    int rule = g_match.rule;

    game_reset_session();
    g_match.rule = rule;
    input_set_soft_reset_enabled(0);
    mode_change(SC_MODE_AUTOSAVE_INIT);
    mode_set_return_mode(mode);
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
    int cleared = save_count_cleared_characters() < 20 ? save_count_cleared_characters() : 20;
    int i;

    switch (id) {
    case SC_CHAR_SEUNG_MINA:
    case SC_CHAR_SIEGFRIED:
    case SC_CHAR_ROCK:
    case SC_CHAR_HWANG:
    case SC_CHAR_LIZARDMAN:
    case SC_CHAR_YOSHIMITSU:
    case SC_CHAR_EDGE_MASTER:
    case SC_CHAR_CERVANTES:
        for (i = 0; i <= cleared; i++) {
            if (item_id_at(i) == id)
                return 1;
        }
        break;
    case SC_CHAR_INFERNO:
        if (save_is_inferno_unlocked())
            return 1;
        break;
    case SC_CHAR_MITSURUGI:
    case SC_CHAR_TAKI:
    case SC_CHAR_MAXI:
    case SC_CHAR_VOLDO:
    case SC_CHAR_SOPHITIA:
    case SC_CHAR_IVY:
    case SC_CHAR_KILIK:
    case SC_CHAR_XIANGHUA:
    case SC_CHAR_NIGHTMARE:
    case SC_CHAR_ASTAROTH:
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
    int count = 0;

    for (i = 0; i < 32; i++) {
        if (character_is_unlocked(i))
            count++;
    }
    return count;
}

#define TEST(bit, cond)          \
    if (flags & (bit) && (cond)) \
    ok = 0

/* Random character from one of the lists, filtered by the flags. The `if (0)` lines emit no code; they only set
 * the compiler's register order. */
int character_pick_random(Fighter *fighter, int flags)
{
    signed char list[32];
    signed char *candidate = list;
    signed char *source;
    int count = 0;
    signed char *base = candidate;
    ColorWork *w;
    int skip;

    switch ((flags >> 5) & 7) {
    default:
        source = g_character_list_all;

        if (0)
            fighter = fighter->opponent; /* SHC regalloc barrier */
        break;
    case 1:
        source = g_random_character_pool_1;

        break;
    case 2:
        source = g_random_character_pool_2;
        if (0)
            w->has_last_pick = 1; /* SHC regalloc barrier */
        break;
    case 3:
        source = g_random_character_pool_3;

        break;
    case 4:
        source = g_random_character_pool_4;

        break;
    case 5:
        source = g_random_character_pool_5;

        break;
    case 6:
        source = g_random_character_pool_6;

        break;
    case 7:
        source = g_random_character_pool_7;

        break;
    }
    skip = flags & 31;

    for (; *source != 127; source++) {
        int allowed = 1;

        signed char id = *source;

        if (flags & 0x4000)
            if (id == SC_CHAR_CERVANTES || id == SC_CHAR_INFERNO)
                allowed = 0;

        if (flags & 0x2000)
            if (!character_is_unlocked(id))
                allowed = 0;
        if (flags & 0x1000)
            if (fighter_character_history_has(fighter, id) == 1)
                allowed = 0;
        if (flags & 0x800)
            if (id == SC_CHAR_INFERNO)
                allowed = 0;
        if (flags & 0x400)
            if (id == fighter->opponent->character.i_5C30)
                allowed = 0;

        if (flags & 0x200)
            if (id == g_match.player_fighter->character.i_5C30)
                allowed = 0;
        if (id == skip)
            allowed = 0;
        if (allowed) {
            *candidate++ = id;
            count++;
        }
    }
    w = &g_scratch_work;
    if (count == 0)
        w->has_last_pick = 1;
    else
        w->has_last_pick = 0;
    return base[(int)((float)(rand() & SC_RAND_MAX) * (float)count * 0.000030517578125f)];
}

int character_pick_random_no_repeat(Fighter *fighter, int flags)
{
    register int id = character_pick_random(fighter, flags);
    ColorWork *w;

    if ((w = &g_scratch_work)->has_last_pick != 0) {
        int last = w->last_pick;
        fighter_clear_character_history(fighter);
        while ((id = character_pick_random(fighter, flags)) == last)
            ;
    }
    fighter_push_character_history(fighter, id);
    w->last_pick = id;
    return id;
}

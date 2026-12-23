/* @unit 8c029e40-8c02d1a0 -round=zero -speed */
#include "game/battle.h"


typedef struct { char *text; unsigned int color; } Label;
extern Label g_mission_condition_label_table[2][10];

typedef struct { char unk_0[24]; unsigned short angle; } Spin;
typedef struct Meter { float v; char pad[60]; } Meter;
typedef struct {
    int val;
    char pad[60];
} Elem64;

extern Fighter g_fighters[2];
extern System g_system;
extern GameState g_match;
extern Select g_battle_mode_work;
extern void mission_notice_init(void);
extern int g_system_skin_override[2];
extern int costume_get_weapon_variant(Fighter *f);
extern void game_time_set(void *p, int a, int n, int b);
extern int g_mission_condition_id;
extern int g_forced_counter_type;
extern float g_ring_edge_margin;
extern Fighter *g_main_player;
extern void fighter_push_character_history(Fighter *f, int n);
extern Fighter *g_rival_fighter;
extern unsigned short character_pick_random(Fighter *f, int n);
extern int costume_get_count(int move);
extern void fighter_clear_character_history(Fighter *f);
extern int rand(void);
extern void fighter_set_life(Fighter *f, float x);
extern float g_stage_effect_depth;
extern float g_mission_wind_angle;
extern int g_mission_condition_flags[2];
extern int g_system_game_frame;
extern void wind_set_direction_angle(float x);
extern float math_wrap_half_turn(float x);
extern float math_fixed12_to_float(int a);
extern void fighter_start_move(Fighter *f, int n);
extern Meter g_mission_edge_fuse[2];
extern int g_match_scene;
extern short *g_stage_center_point;
extern float math_atan2_turns(float x, float z);
extern void effect_spawn_contact_flash(Fighter *f, int n);
extern void charge_reset(Fighter *f);
extern Elem64 g_mission_revival_timers[];
int mission_condition_affects(Fighter *f, int mask, int side);

void mission_set_time_rule(Fighter *f, int a, unsigned int b);
void mission_build_both_teams(void);
void mission_set_ring_edge_rules(Fighter *f, int a);
void mission_set_condition(Fighter *f, int code);

void mission_clear_effects(void)
{
    Fighter *f;

    for (f = &g_fighters[0]; f <= &g_fighters[1]; f++) {
        f->motion_rate = 1.0f;
        f->unk_86BC = 0.0f;
        f->unk_86C0 = 0;
        f->mission_hit_count = 0;
        f->unk_86C8 = 0;
        f->life_steal_on = 0;
        f->floor_slippery = 0;
        g_system.fighter_draw_flags[f->side] = 1;
    }
    g_match.mission_condition = 0;
    g_match.mission_target_kind = 0;
    g_match.unk_0398 = 0;
    g_match.unk_039C = 0;
}

void mission_start(RowTable *rt)
{
    Fighter *f = g_match.player_fighter;
    Fighter *opp = f->opponent;

    f->rounds_survived = opp->rounds_survived = 0;
    g_battle_mode_work.head.rows = rt;
    g_match.stage_id = rt->stage_id;
    mission_clear_effects();
    mission_build_both_teams();
    mission_notice_init();
    mission_set_ring_edge_rules(f, rt->ring_edge_rules);
    mission_set_condition(f, rt->condition);
    mission_set_time_rule(f, rt->seconds, rt->time_rule);
}

void mission_set_player_member(Fighter *f)
{
    Select *sel = &g_battle_mode_work;
    int i = f->opponent->round_wins;

    f->character.i_5C30 = sel->player_team_characters[i];
    f->costume = sel->player_team_costumes[i];
    f->locked_style = sel->player_team_styles[i];
    if (g_system_skin_override[f->side])
        f->costume |= 0x80000000;
}

void mission_set_enemy_member(Fighter *f)
{
    Fighter *opp = f->opponent;
    int last = opp->round_wins < opp->rounds_to_win - 1 ? opp->round_wins : opp->rounds_to_win - 1;

    f->character.i_5C30 = g_battle_mode_work.enemy_team_characters[last];
    f->costume = g_battle_mode_work.enemy_team_costumes[last];
    f->locked_style = g_battle_mode_work.enemy_team_styles[last];
    if (g_battle_mode_work.enemy_team_metal[last]) {
        f->costume |= 0x80000000;
        g_system.skin_override[f->side] = 1;
    } else {
        g_system.skin_override[f->side] = 0;
    }
    f->weapon_variant = costume_get_weapon_variant(f);
}

void mission_check_member_change(void)
{
    Fighter *f = g_fighters;
    int i;

    for (i = 0; i < 2; i++, f++) {
        int a = f->character.i_5C30;
        int b = f->costume;
        int c = f->weapon_variant;
        int d = f->locked_style;

        if (f->control_type == 0)
            mission_set_player_member(f);
        else
            mission_set_enemy_member(f);
        if (a == f->character.i_5C30 && b == f->costume && c == f->weapon_variant && d == f->locked_style)
            ;
        if (a != f->character.i_5C30)
            f->rounds_since_entry = 0;
        f->character.i_5C30 = a;
        f->costume = b;
        f->weapon_variant = c;
        f->locked_style = d;
    }
}

void mission_set_time_rule(Fighter *f, int a, unsigned int b)
{
    Select *sel = &g_battle_mode_work;

    sel->mission_seconds = a;
    sel->time_up_result = b >> 4 & 15;
    sel->round_time_rule = b & 15;
    sel->added_seconds = b >> 8 & 255;
    sel->round_time_ready = 0;
}

void mission_init_round_time(void)
{
    Select *sel = &g_battle_mode_work;
    int n = sel->round_time_rule;

    if (sel->round_time_ready == 0) {
        GameState *gs = &g_match;

        if (gs->round_number == 1)
            n = 0;
        switch (n) {
        case 0:
            game_time_set(&gs->clock, 0, sel->mission_seconds, 0);
            gs->round_seconds = sel->mission_seconds;
            break;
        case 1:
            game_time_set(&gs->clock, 0, sel->added_seconds, 0);
            gs->round_seconds = sel->added_seconds;
            break;
        case 2: {
            int max = 99;
            int v = gs->clock_seconds + sel->added_seconds;

            v = v > max ? max : v;
            game_time_set(&gs->clock, 0, v, 0);
            gs->round_seconds = v;
            break;
        }
        case 3:
            break;
        }
        sel->round_time_ready = 1;
    }
}

void mission_init_round_state(void);
void mission_decode_condition_target(Fighter *f, unsigned int bits, int *kind, int *side);

void mission_init_round_state(void)
{
    Fighter *f;
    int i;
    unsigned int j;

    switch (g_mission_condition_id) {
    case 10:
        g_battle_mode_work.condition_counts[0] = g_battle_mode_work.condition_counts[1] = 0;
        break;
    }
    g_battle_mode_work.enemy_defeats = 0;
    for (f = g_fighters; f <= &g_fighters[1]; f++) {
        f->motion_rate = 1.0f;
        f->unk_86BC = 0.0f;
        f->unk_86C0 = 0;
        f->mission_hit_count = 0;
        f->unk_86C8 = 0;
        f->life_steal_on = 0;
        f->floor_slippery = 0;
        g_system.fighter_draw_flags[f->side] = 1;
    }
    for (i = 0; i < 2; i++) {
        g_battle_mode_work.drift[i].x = g_battle_mode_work.drift[i].y = g_battle_mode_work.drift[i].z = 0.0f;
        g_battle_mode_work.drift_decay[i] = 1.0f;
        g_battle_mode_work.max_attack_level[i] = 0;
        for (j = 0; j < 16; j++) {
            g_battle_mode_work.condition_counters[i][j] = 0;
            g_battle_mode_work.condition_values[i][j] = 0.0f;
        }
    }
    g_battle_mode_work.condition_values[0][1] = g_battle_mode_work.condition_values[1][1] = 1.0f;
    g_ring_edge_margin = 0.0f;
    g_forced_counter_type = -1;
}

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define RAND(n) ((int)((float)(rand() & 0x7fff) * (n) * 0.000030517578125f))

void mission_set_enemy_ai_level(Fighter *f)
{
    Row16 *row = g_battle_mode_work.head.rows->row16;
    int v;

    row += f->opponent->round_wins;
    v = row->codes[1];
    f->ai_difficulty = v & 0xff;
    f->ai_stage = MAX((v >> 8 & 0xff) - 1, 0);
}

void mission_decode_character_code(Fighter *f, unsigned short code, unsigned short *a, unsigned short *b)
{
    int kind;

    if (code & 0xfe00)
        code = 0x8000;
    kind = code;
    switch (kind) {
    case 0x8000:
    case 0xc0:
        return;
    default:
        break;
    }
    kind &= 0xe0;
    code &= 31;
    if (kind & 32)
        code = g_main_player->character.i_5C30;
    if (!(kind & 0xc0)) {
        *a = code;
        *b = 0;
    } else {
        switch (code) {
        case 16:
            code = 12;
            break;
        case 19:
            code = 17;
            break;
        }
        *b = code;
        if (kind & 0x80)
            *a = 16;
        else
            *a = 19;
    }
    fighter_push_character_history(f, *a);
}

unsigned short mission_pick_random_character(Fighter *f, unsigned short n, unsigned short *moves)
{
    unsigned short r = 16;

    while (r == 16 || r == 19)
        r = character_pick_random(f, n);
    return r;
}

int mission_find_opposing_costume(Fighter *f, int n)
{
    unsigned short *from, *to;
    int i;

    if (f->control_type == 1) {
        from = g_battle_mode_work.player_team_characters;
        to = g_battle_mode_work.player_team_costumes;
    } else {
        from = g_battle_mode_work.enemy_team_characters;
        to = g_battle_mode_work.enemy_team_costumes;
    }
    for (i = 0; i < f->rounds_to_win; i++, from++, to++)
        if (n == *from)
            return *to + 1;
    return 0;
}

void mission_build_team(Fighter *f, unsigned short *codes, unsigned short *moves, unsigned short *levels, unsigned short *kinds, unsigned short *flags)
{
    Fighter *opp = f->opponent;
    int free = f->control_type == 1;
    int i;

    fighter_clear_character_history(f);
    for (i = 0; i < 8; i++) {
        moves[i] = 1;
        levels[i] = 0;
        kinds[i] = 0;
        flags[i] = 0;
    }
    opp->rounds_to_win = 0;
    {
        unsigned short *from = codes;
        unsigned short *move = moves;
        unsigned short *kind = kinds;

        while (*from != 0 && opp->rounds_to_win < 8) {
            int code = *from & ~0x100;
            from++;

            mission_decode_character_code(f, code, move, kind);
            opp->rounds_to_win++;
            move++;
            kind++;
        }
    }
    {
        unsigned short *from = codes;
        unsigned short *move = moves;
        unsigned short *kind = kinds;

        for (i = 0; i < opp->rounds_to_win; i++, from++, move++, kind++) {
            int code = *from & ~0x100;

            switch (code) {
            default:
                if (*from & 0xfe00) {
                    *move = mission_pick_random_character(f, code, moves);
                    *kind = 0;
                    fighter_push_character_history(f, *move);
                }
                break;
            case 0xc0:
                *move = move[-1];
                *kind = kind[-1];
                fighter_push_character_history(f, *move);
                break;
            }
        }
    }
    {
        unsigned short *from = codes;
        unsigned short *level = levels;
        unsigned short *flag = flags;
        unsigned short *move = moves;

        for (i = 0; i < opp->rounds_to_win; i++, move++, from++, level++, flag++) {
            int n = costume_get_count(*move);

            if (!free) {
                if (n > f->costume)
                    *level = f->costume;
                else
                    *level = ((int)((float)(rand() & 0x7fff) * 2.0f) & 16) >> 4;
            } else {
                int last;

                if ((last = mission_find_opposing_costume(f, *move)) != 0) {
                    last--;
                    *level = last;
                    while (*level == last)
                        *level = RAND((float)n);
                } else
                    *level = RAND((float)n);
            }
            if (*from & 0x100)
                *flag = 1;
            else
                *flag = 0;
        }
    }
}

void mission_build_both_teams(void)
{
    unsigned short code[8];
    register unsigned short *to;
    register Row8 *row8;
    register Row16 *row16;
    register int i;

    g_fighters[0].costume &= 0x7fffffff;
    g_fighters[1].costume &= 0x7fffffff;
    row8 = g_battle_mode_work.head.rows->row8;
    to = code;
    for (i = 0; i < 8; i++, row8++)
        *to++ = row8->code;
    mission_build_team(g_main_player, code, g_battle_mode_work.player_team_characters, g_battle_mode_work.player_team_costumes, g_battle_mode_work.player_team_styles, g_battle_mode_work.player_team_metal);
    row16 = g_battle_mode_work.head.rows->row16;
    to = code;
    for (i = 0; i < 8; i++, row16++)
        *to++ = row16->codes[0];
    mission_build_team(g_rival_fighter, code, g_battle_mode_work.enemy_team_characters, g_battle_mode_work.enemy_team_costumes, g_battle_mode_work.enemy_team_styles, g_battle_mode_work.enemy_team_metal);
}

Row16 *mission_get_enemy_row(Fighter *f)
{
    return &g_battle_mode_work.head.rows->row16[f->opponent->round_wins];
}

short mission_get_start_life(Fighter *f)
{
    int i = f->opponent->round_wins;
    RowTable *t = g_battle_mode_work.head.rows;

    if (f->control_type == 0)
        return t->row8[i].start_life;
    else
        return t->row16[i].start_life;
}

short mission_get_next_round_life(Fighter *f)
{
    int i = f->opponent->round_wins;
    RowTable *t = g_battle_mode_work.head.rows;

    if (f->control_type == 0)
        return t->row8[i].next_round_life;
    else
        return t->row16[i].next_round_life;
}

#pragma inline(row16)
static Row16 *row16(Fighter *f)
{
    return &g_battle_mode_work.head.rows->row16[f->opponent->round_wins];
}

void mission_init_life_and_power(Fighter *f)
{
    unsigned short a = mission_get_start_life(f);
    unsigned short b = mission_get_next_round_life(f);
    float t;

    if (f->rounds_survived == 0)
        t = a;
    else if (!(b & 0x8000))
        t = b;
    else
        t = 0.0f;
    if (t > 0.0f)
        fighter_set_life(f, t);
    if (f->control_type == 0) {
        f->defense_scale = f->attack_scale = 1.0f;
    } else {
        Row16 *row = row16(f);

        f->defense_scale = row->defense_scale;
        f->attack_scale = row->attack_scale;
    }
}

void mission_grant_round_recovery(Fighter *f)
{
    unsigned short b = mission_get_next_round_life(f);

    if (b & 0x8000)
        f->life_recovery = b & 0x7fff;
}

void mission_set_ring_edge_rules(register Fighter *f, register int bits)
{
    register Fighter *opp = f->opponent;

    f->ring_edge_rules = 1;
    opp->ring_edge_rules = 1;
    if (bits & 2)
        f->ring_edge_rules &= ~1;
    if (bits & 8)
        f->ring_edge_rules |= 2;
    if (bits & 1)
        opp->ring_edge_rules &= ~1;
    if (bits & 4)
        opp->ring_edge_rules |= 2;
}

void mission_decode_condition_target(Fighter *f, unsigned int bits, int *kind, int *side)
{
    Fighter *opp = f->opponent;

    bits >>= 29;
    if (bits & 4) {
        *kind = 4;
        switch (bits & ~4) {
        case 1:
            *side = f->side;
            break;
        case 2:
            *side = opp->side;
            break;
        case 3:
        case 0:
            *side = (int)((float)(rand() & 0x7fff) * 0.0030517578125f) & 1;
            break;
        }
    } else {
        *kind = bits;
        *side = -1;
    }
}

int mission_condition_affects(Fighter *f, int mask, int side)
{
    if (side != -1) {
        if (side == f->side)
            return 1;
        else
            return 0;
    } else {
        if (f->control_type == 0) {
            if (mask & 1)
                return 1;
            else
                return 0;
        } else {
            if (mask & 2)
                return 1;
            else
                return 0;
        }
    }
}

#define MIN(a, b) ((a) > (b) ? (b) : (a))

void mission_set_condition(Fighter *f, int code)
{
    GameState *gs = &g_match;

    mission_decode_condition_target(f, code, &gs->mission_target_kind, &gs->mission_target_side);
    gs->mission_condition = code & 0xfff;
    mission_init_round_state();
    if (gs->mission_condition == 31)
        g_mission_wind_angle = 0.0f;
}

void mission_apply_low_life_speed(Fighter *f, int on)
{
    float t;

    if (on) {
        if (g_match.scene != 1) {
            f->motion_rate = 1.0f;
            return;
        }
        t = (240.0f - f->life) / 240.0f;
        /* Prevent frontend folding of (1.5f - 1.0f); ROM evaluates 1.5f + (-1.0f) at runtime */
        f->motion_rate = 1.0f + (MIN(1.5f, 2.0f) - 1.0f) * t;
        f->mission_glow = 1;
        if (f->motion_rate > 1.0f)
            g_mission_condition_flags[f->side] |= 4;
    } else
        f->motion_rate = 1.0f;
}

void mission_apply_quicksand(Fighter *f, int on)
{
    GameState *gs = &g_match;
    float t;

    g_stage_effect_depth = 0.98f;
    g_match.set[1].key[4].unk_0000 = 3187;
    switch (g_match.scene) {
    case 4:
        return;
    case 5:
        return;
    case 0:
        return;
    }
    if (f->airborne || !on)
        f->height_offset += 0.03f;
    else if (f->is_running)
        f->height_offset += 0.01f;
    else
        f->height_offset -= 0.001f;
    f->height_offset = MIN(f->height_offset, 0.0f);
    f->height_offset = MAX(-0.3f, f->height_offset);
    if (f->airborne == 0 && f->air_flags == 0) {
        t = -f->height_offset / 0.3f;
        f->motion_rate = 1.0f - t * (1.0f - 0.7f);
        g_mission_condition_flags[f->side] |= 8;
    }
}


void mission_apply_poison_quicksand(Fighter *f, int on)
{
    GameState *gs = &g_match;
    int mode;
    float t;

    g_stage_effect_depth = 0.98f;
    g_match.set[1].key[4].unk_0000 = 3187;
    switch (g_match.scene) {
    case 4:
        return;
    case 5:
        return;
    case 0:
        return;
    case 24:
        if (f->defeat_kind)
            return;
        break;
    }
    if (f->airborne || !on)
        f->height_offset += 0.1f;
    else if (f->is_running)
        f->height_offset += 0.03f;
    else
        f->height_offset -= 0.005f;
    f->height_offset = MIN(f->height_offset, 0.0f);
    f->height_offset = MAX(-0.5f, f->height_offset);
    if (f->airborne == 0 && f->air_flags == 0 && f->defeat_kind == 0) {
        t = -f->height_offset / 0.5f;
        f->pending_damage += t * 0.25f;
        if (t > 0.0f) {
            g_mission_condition_flags[f->side] |= 1;
            f->mission_glow = 4;
        } else {
            f->mission_glow = 0;
        }
    }
}

void mission_apply_wind_push(Fighter *f, int on, float r)
{
    float s, c;
    int a;

    if (on) {
        GameState *gs = &g_match;

        if (gs->scene == 1 && f->throw_role == 0 && f->opponent->throw_role == 0) {
            a = (int)(gs->fighter_angle * 65536.0f);
            if (f->side != 0)
                a -= 0x8000;
            fsca(a, &s, &c);
            f->pos.x += r * c;
            f->pos.z += r * s;
        }
    }
}

void mission_apply_poison(Fighter *f, int on, float x)
{
    if (on) {
        f->mission_glow = 2;
        g_mission_condition_flags[f->side] |= 1;
        if (g_match.scene == 1 && f->defeat_kind == 0)
            f->pending_damage += x;
    }
}

void mission_apply_life_regen(Fighter *f, int on)
{
    if (on) {
        f->mission_glow = 3;
        g_mission_condition_flags[f->side] |= 2;
        if (g_match.scene == 1 && f->defeat_kind == 0)
            f->life_recovery += 0.15f;
    }
}

void mission_apply_down_is_death(Fighter *f, int on)
{
    f->attack_scale = 0.0f;
    if (f->lying && f->life > 0.0f)
        f->pending_damage = 300.0f;
}

float mission_get_hit_limit_damage(void)
{
    return 15.0f;
}

void mission_apply_life_steal(Fighter *f, int on, float x)
{
    f->life_steal_on = 0;
    if (on && g_match.scene == 1) {
        Select *sel = &g_battle_mode_work;

        f->life_steal_on = 1;
        sel->life_steal_scale = x;
        sel->condition_labels[f->side] |= 128;
    }
}

void mission_steal_life(Fighter *f, float x)
{
    if (x > 1.0f && f->defeat_kind == 0) {
        Select *sel = &g_battle_mode_work;

        f->life_recovery += x * sel->life_steal_scale;
        sel->condition_counters[f->side][6] = 44;
    }
}

void mission_apply_invisible_body(Fighter *f, int on)
{
    int side = f->side;

    if (on)
        g_system.fighter_draw_flags[side] = 76;
    else
        g_system.fighter_draw_flags[side] = 1;
}

void mission_apply_invisible_weapon(Fighter *f, int on)
{
    int side = f->side;

    if (on)
        g_system.fighter_draw_flags[side] = 74;
    else
        g_system.fighter_draw_flags[side] = 1;
}

void mission_apply_charge_heal(Fighter *f, int on)
{
    float x = 0.0f;

    if (on) {
        float y = 0.32f;
        switch (f->charge_state) {
        case 6:
            x = 0.65f;
            break;
        case 7:
        case 8:
            x = y;
            break;
        }
        if (x > 0.0f && g_system_game_frame & 8)
            g_mission_condition_flags[f->side] |= 16;
        if (g_match.scene == 1)
            f->life_recovery += x;
    }
}

void mission_apply_charge_speed(Fighter *f, int on)
{
    Select *sel = &g_battle_mode_work;
    register float *p = &sel->condition_values[f->side][1];
    register float one;
    float k;

    one = 1.0f;
    if (!on) {
        f->motion_rate = one;
        return;
    }
    if (f->reaction || f->throw_role)
        f->motion_rate = one;
    k = 0.999999f;
    switch (f->charge_state) {
    case 6:
        f->motion_rate = f->charge_level * 1.5f;
        *p = one;
        break;
    case 7:
    case 8:
        *p = k;
        break;
    }
    f->motion_rate *= *p;
    f->motion_rate = f->motion_rate < one ? one : f->motion_rate;
    if (f->motion_rate > one)
        sel->condition_labels[f->side] |= 4;
}

void mission_apply_wavering_speed(Fighter *f, int on)
{
    float *p = &g_battle_mode_work.condition_values[f->side][2];
    float s, c;

    if (!on || f->throw_role || g_match.scene != 1) {
        f->motion_rate = 1.0f;
        *p = 0.0f;
    }
    *p += 0.001f;
    fsca((int)(*p * 65536.0f), &s, &c);
    f->motion_rate = s * 0.30000002f + 1.1f;
}

#pragma inline(mission_apply_knockback_scale, mission_force_counter_type)
void mission_apply_knockback_scale(Fighter *f, int on, float x)
{
    if (!on)
        f->knockback_scale = 1.0f;
    else
        f->knockback_scale = x;
}

void mission_force_counter_type(Fighter *f, int on, int n)
{
    if (!on) {
        g_match.forced_counter_type = -1;
        return;
    }
    g_match.forced_counter_type = n;
}

void mission_apply_max_attack_level(Fighter *f, int on)
{
    Select *sel = &g_battle_mode_work;

    if (!on) {
        sel->max_attack_level[f->side] = 0;
        return;
    }
    f->attack_power = 15;
    sel->max_attack_level[f->side] = 1;
}

#define RANDF() ((float)(rand() & 0x7fff) * 0.000030517578125f)

void mission_update_wind_direction(void)
{
    wind_set_direction_angle(g_mission_wind_angle + 0.25f);
}

void mission_apply_shifting_wind(register Fighter *f)
{
    Vec4 *v = &g_battle_mode_work.drift[f->side];
    int hit = f->airborne;
    register GameState *gs = &g_match;
    float acc, max, d;
    float s, c;

    gs->wind_update = mission_update_wind_direction;
    switch (gs->scene) {
    case 1:
    case 22:
        break;
    default:
        v->x = v->y = v->z = 0.0f;
        return;
    }
    if (f->ringout_state) {
        v->x = v->y = v->z = 0.0f;
        return;
    }
    {
        if (f->throw_role || f->opponent->throw_role)
            hit = 0;
        if (hit) {
            acc = 0.002f;
            max = 0.3f;
        } else {
            acc = 0.001f;
            max = 0.01f;
        }
        g_battle_mode_work.wind_phase += 0.0000166666654f;
        if (RANDF() < 0.0f)
            g_battle_mode_work.wind_phase = math_wrap_half_turn(RANDF());
        fsca((int)(g_battle_mode_work.wind_phase * 65536.0f), &s, &c);
        v->x += acc * s;
        v->z += acc * c;
        d = sqrt(v->x * v->x + v->z * v->z);
        if (d > max) {
            float x, z;

            d = max / d;
            x = v->x * d;
            z = v->z * d;

            if (hit) {
                v->x = x;
                v->z = z;
            } else {
                v->x -= (v->x - x) * 0.2f;
                v->z -= (v->z - z) * 0.2f;
            }
        }
        v->w = 1.0f;
    }
}

void mission_apply_slippery_floor(Fighter *f, int on)
{
    if (0) f->floor_slippery = on; /* SHC regalloc barrier */
    f->floor_slippery = 0;
    if (on)
        f->floor_slippery = 1;
}

void mission_update_slide(Fighter *f)
{
    register Select *sel = &g_battle_mode_work;
    register Vec4 *v = &sel->drift[f->side];

    if (g_match.mission_condition == 27) {
        switch (g_match.scene) {
        case 1:
        case 22:
            break;
        default:
            v->x = v->z = 0.0f;
            return;
        }
        if (f->ringout_state)
            f->floor_slippery = 0;
        if (f->floor_slippery) {
            float dx = f->last_move_x - v->x;
            register float dz = f->last_move_z - v->z;
            float a = sqrt(dx * dx + dz * dz);
            float k;
            float b = sqrt(v->x * v->x + v->z * v->z);

            dx -= v->x;
            dz -= v->z;
            if (a > b)
                k = 0.025f;
            else
                k = 0.01f;
            v->x += k * dx;
            v->z += k * dz;
            sel->drift_decay[f->side] = 0.9999999f;
            if (f->throw_role)
                v->w = 0.0f;
            else if (f->airborne == 0)
                v->w = 1.0f;
            else
                v->w = 0.0f;
        } else {
            v->x = v->z = 0.0f;
        }
    }
}

float fighter_load_ground_friction(Fighter *f)
{
    f->ground_friction = math_fixed12_to_float(((Spin *)f->profile)->angle);
    return 0.921875f;
}

int mission_has_deadly_rats(void)
{
    GameState *gs = &g_match;

    if (gs->rule == 8 && gs->mission_condition == 14)
        return 1;
    return 0;
}

int mission_can_be_tripped(Fighter *f)
{
    if (g_match.scene != 1)
        return 0;
    if (f->defeat_kind)
        return 0;
    if (f->lying)
        return 0;
    if (f->throw_role)
        return 0;
    if (f->airborne)
        return 0;
    if (f->move_number == 0x11C0)
        return 0;
}

void mission_apply_rat_trip(Fighter *f, int on)
{
    if (mission_can_be_tripped(f) && g_battle_mode_work.condition_counters[f->side][0]) {
        f->damage = 5.0f;
        fighter_start_move(f, 0x11C0);
        g_battle_mode_work.condition_counters[f->side][0] = 0;
    }
}


#define ratio(t, k) ((0.0f > (t) ? 0.0f : (t)) / (k))

void mission_apply_explosive_edge(Fighter *f, int on)
{
    Meter *m = &g_mission_edge_fuse[f->side];
    float t;
    float s, c;

    g_ring_edge_margin = 2.5f;
    if (on == 0)
        return;
    if (g_match_scene == 1) {
        t = ratio(-f->edge_distance + 2.5f, 2.5f);
        t = t * t;
        m->v += t;
        if (t > 0.0f && m->v >= 0.5f && f->airborne == 0 && f->throw_role == 0) {
            short *pos;
            float scale;
            float x, z, a;

            effect_spawn_contact_flash(f, 20);
            fighter_start_move(f, 0x11d4);
            charge_reset(f);
            f->pending_damage = 40.0f;
            scale = 1000.0f;
            pos = g_stage_center_point;
            x = pos[0] / scale - f->root_matrix->x;
            z = pos[1] / scale - f->root_matrix->z;
            a = math_atan2_turns(x, z);
            fsca((int)(a * 65536.0f), &s, &c);
            f->velocity_x = s * 0.1f;
            f->velocity_z = c * 0.1f;
            m->v = 0.0f;
        }
    }
}

int mission_check_parry_immunity(Fighter *f)
{
    if (g_match.mission_condition == 20) {
        if (f->control_type == 1)
            return 1;
        return -1;
    }
    return 0;
}

int mission_filter_hit(Fighter *f)
{
    Fighter *opp = f->opponent;
    int is_p2 = f->control_type == 1;
    int side = mission_condition_affects(f, g_match.mission_target_kind, g_match.mission_target_side);

    switch (g_match.mission_condition) {
    case 20:
        if (is_p2)
            return -1;
        break;
    case 21:
        if (is_p2) {
            if (opp->is_running == 0)
                goto ret_m1;
        }
        break;
    case 22:
        if (is_p2) {
            switch (opp->charge_state) {
            case 7:
            case 8:
                break;
            default:
                return -1;
            }
        }
        break;
    case 24:
        if (!is_p2)
            return 0;
        if (f->incoming_damage == 0.0f)
            return -1;
        if (opp->attack_power >= 15)
            return 0;
        if (f->incoming_attack_code & 24) {
        ret_m1:
            return -1;
        }
        break;
    case 12:
        if (side) {
            if (f->airborne == 0 || f->throw_role != 0)
                return 1;
        }
        break;
    case 11:
        if (!side)
            return 0;
        if (f->throw_role != 0)
            return 0;
        if (opp->attack_power >= 15)
            return 0;
        if (f->incoming_attack_code & 24)
            return 1;
        if (f->incoming_attack_code == 36)
            return 1;
        return 0;
    case 15:
        if (f->control_type == 1) {
            if (g_mission_revival_timers[f->side].val > 0)
                return 2;
        }
        return 0;
    case 10:
        if (f->mission_hit_count > 0)
            return 2;
        break;
    }
    return 0;
}

int mission_can_control_fighter(Fighter *f)
{
    if (f->control_type == 0) {
        if (f->defeat_kind)
            goto no;
        goto yes;
    }
    if (f->defeat_kind || g_battle_mode_work.condition_counters[f->side][4] > 0) {
no:
        return 0;
    }
yes:
    return 1;
}

extern void ai_init(Fighter *f);

void mission_track_circled_directions(Fighter *f)
{
    Fighter *opp = f->opponent;

    if (f->control_type == 0) {
        if (g_match.scene == 0) {
            g_battle_mode_work.condition_counters[f->side][2] = 0;
            opp->ai_behavior = 1;
            ai_init(opp);
        }
        g_battle_mode_work.condition_counters[f->side][2] |= 1 << (((int)(g_match.fighter_angle * 65536.0f) & 0xf000) >> 12);
    }
}

void mission_init_run_attack_rule(Fighter *f)
{
    Fighter *opp = f->opponent;

    if (f->control_type == 0 && g_match.scene == 0) {
        opp->ai_behavior = 1;
        ai_init(opp);
    }
}

void mission_init_charge_attack_rule(Fighter *f)
{
    Fighter *opp = f->opponent;

    if (f->control_type == 0 && g_match.scene == 0) {
        opp->ai_behavior = 0;
        opp->ai_difficulty = 0;
        opp->ai_stage = 1;
        ai_init(opp);
    }
}

void mission_init_unblockable_rule(Fighter *f)
{
    Fighter *opp = f->opponent;

    if (f->control_type == 0 && g_match.scene == 0) {
        opp->ai_behavior = 3;
        ai_init(opp);
    }
}

extern int g_system_blink_8;
extern int g_mission_throw_direction_order[4];
extern char *g_mission_throw_ok_labels[4];
extern char k_fmt_four_throws_text_setup[];
extern void text_printf(char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);

void mission_update_four_throws(Fighter *f)
{
    Fighter *opp = f->opponent;
    int hit = -1;
    int i;
    float x, y;

    if (f->control_type)
        return;
    if (g_match_scene == 0) {
        opp->ai_behavior = 1;
        ai_init(opp);
    }
    if (f->throw_role == 1) {
        int bit;

        hit = ((int)(f->motion_base_turn * 65536.0f) & 0xf000) >> 14;
        bit = 1 << hit;
        if (!(g_battle_mode_work.condition_counters[f->side][3] & bit)) {
            opp->life -= 60.0f;
            g_battle_mode_work.condition_counters[f->side][3] |= bit;
        }
    }
    x = f->side == 0 ? 120.0f : 520.0f;
    y = 108.0f;
    text_printf(k_fmt_four_throws_text_setup, 1.0f, 0xffe8e8e8);
    for (i = 0; i < 4; i++) {
        int dir = g_mission_throw_direction_order[i];

        if (g_battle_mode_work.condition_counters[f->side][3] & 1 << dir) {
            if (dir != hit || g_system_blink_8)
                text_printf_centered(x, y, g_mission_throw_ok_labels[dir]);
        }
        y += 22.0f;
    }
}

void mission_init_guard_impact_rule(Fighter *f)
{
    Fighter *opp = f->opponent;

    if (f->control_type == 0 && g_match_scene == 0) {
        opp->ai_behavior = 22;
        ai_init(opp);
    }
}

extern int g_system_paused;
extern int g_mission_time_rule;
extern int g_match_result_kind;
extern char k_fmt_hit_left[], k_fmt_hits_left[], k_str_mission_blank[];
extern int sprintf(char *buf, char *fmt, ...);
void mission_draw_condition_labels(Fighter *f);
void mission_update_revival(Fighter *f);

void mission_apply_condition(Fighter *f)
{
#define gs (&g_match)
    int on = mission_condition_affects(f, gs->mission_target_kind, gs->mission_target_side);
    Fighter *opp = f->opponent;
    int side = f->side;
    Select *sel = &g_battle_mode_work;

    {
        /* unused reads: the ROM still loads the opponent pointer */
        float unused;

        unused = opp->motion_rate;
        unused = opp->life;
    }
    sel->condition_labels[side] = 0;
    f->mission_glow = 0;
    switch (gs->mission_condition) {
    case 15:
        mission_update_revival(f);
        break;
    case 1:
        mission_apply_low_life_speed(f, on);
        break;
    case 35:
        mission_apply_wavering_speed(f, on);
        if (on) {
            float v = f->motion_rate;

            if (v != 1.0f) {
                if (v < 1.0f)
                    sel->condition_labels[f->side] |= 8;
                else
                    sel->condition_labels[f->side] |= 4;
            }
        }
        break;
    case 2:
        mission_apply_quicksand(f, on);
        break;
    case 8:
        mission_apply_poison_quicksand(f, on);
        break;
    case 3:
        mission_apply_wind_push(f, on, 0.02f);
        break;
    case 4:
        mission_apply_poison(f, on, 0.07f);
        break;
    case 7:
        if (f->airborne == 0)
            mission_apply_poison(f, on, 0.13f);
        break;
    case 6:
        mission_apply_poison(f, on, 0.07f);
        if (on) {
            f->motion_rate = 1.3f;
            sel->condition_labels[f->side] |= 4;
        } else
            f->motion_rate = 1.0f;
        break;
    case 33:
        mission_apply_poison(f, on, 0.08f);
        mission_apply_charge_heal(f, on);
        break;
    case 34:
        mission_apply_charge_speed(f, on);
        break;
    case 5:
        mission_apply_life_regen(f, on);
        break;
    case 9:
        mission_apply_down_is_death(f, on);
        break;
    case 10:
        {
            unsigned int *color;
            int n, rest;
            char *buf;

            n = sel->condition_counts[side];
            rest = 16 - n;
            color = &g_mission_condition_label_table[side][6].color;
            sel->condition_labels[f->side] |= 64;
            if ((buf = sel->condition_text[side], n < 16) && sel->condition_counts[1 - side] < 16) {
                if (rest < 2)
                    sprintf(buf, k_fmt_hit_left, rest);
                else
                    sprintf(buf, k_fmt_hits_left, rest);
                if (0) /* SHC regalloc barrier */
                    f->profile = buf;
                {
                    unsigned int c = 0xffe8e8e8;

                    if (0) /* SHC regalloc barrier */
                        f->profile = (char *)color;
                    if (rest < 5 && (g_system_game_frame & 4) == 0) {
                        while (0) /* SHC regalloc barrier */
                            ;
                        *color = 0xffe80000;
                    } else
                        *color = c;
                }
            } else {
                if (0) /* SHC regalloc barrier */
                    f->unk_7CC0 = n;
                sprintf(buf, k_str_mission_blank);
            }
        }
        break;
    case 26:
        mission_apply_life_steal(f, on, 0.7f);
        break;
    case 31:
        mission_apply_shifting_wind(f);
        break;
    case 27:
        mission_apply_slippery_floor(f, on);
        break;
    case 18:
        mission_apply_knockback_scale(f, on, 1.8f);
        break;
    case 13:
        mission_apply_invisible_body(f, on);
        break;
    case 32:
        mission_apply_invisible_weapon(f, on);
        break;
    case 14:
        mission_apply_rat_trip(f, on);
        break;
    case 16:
        mission_apply_explosive_edge(f, on);
        break;
    case 19:
        mission_force_counter_type(f, on, 0);
        break;
    case 36:
        mission_force_counter_type(f, on, 0);
        mission_apply_max_attack_level(f, on);
        break;
    case 20:
        mission_track_circled_directions(f);
        break;
    case 21:
        mission_init_run_attack_rule(f);
        break;
    case 22:
        mission_init_charge_attack_rule(f);
        break;
    case 23:
        mission_update_four_throws(f);
        break;
    case 24:
        mission_init_unblockable_rule(f);
        break;
    case 25:
        mission_init_guard_impact_rule(f);
        break;
    case 28:
        mission_apply_explosive_edge(f, on);
        mission_apply_wind_push(f, on, 0.02f);
        break;
    case 37:
        mission_apply_explosive_edge(f, on);
        mission_apply_knockback_scale(f, on, 1.5f);
        break;
    case 29:
        mission_apply_knockback_scale(f, on, 1.5f);
        mission_apply_wind_push(f, on, 0.018f);
        break;
    case 30:
        mission_apply_life_steal(f, on, 0.55f);
        mission_apply_poison(f, on, 0.07f);
        break;
    }
    if (gs->mission_condition != 34 && f->throw_role)
        f->motion_rate = 1.0f;
    switch (gs->scene) {
    case 4:
    case 5:
    case 0:
        f->motion_rate = 1.0f;
        break;
    }
    mission_draw_condition_labels(f);
}

#undef gs
void mission_update_conditions(void)
{
    Fighter *f = g_fighters;
    Fighter *g, *end;

    if (g_system_paused) {
        mission_draw_condition_labels(f);
        mission_draw_condition_labels(f + 1);
        return;
    }
    mission_set_ring_edge_rules(g_main_player, g_battle_mode_work.head.rows->ring_edge_rules);
    g = f;
    end = g + 1;
    for (; f <= end; f++)
        mission_apply_condition(f);
    if (g_match_scene == 1)
        g_mission_time_rule = 0;
}

void mission_end_round(Fighter *f, int code, int undo)
{
    g_match_result_kind = f->opponent->defeat_kind = code;
    f->defeat_kind = 0;
    if (undo)
        f->round_wins = f->unk_7CC0 = f->rounds_to_win - 1;
}

int mission_judge(int mode)
{
    register GameState *gs = &g_match;
    Fighter *f = gs->player_fighter;
    Fighter *opp = f->opponent;
    int side = f->side;
    int rule = gs->mission_condition;
    register Select *sel;

    if (mode) {
        switch (rule) {
        case 21:
        case 22:
        case 24:
            if (opp->defeat_kind)
                gs->round_result = 5;
            return;
        }
    }
    sel = &g_battle_mode_work;
    if (gs->time_up) {
        int last;

        if (gs->rule != 8)
            last = 0;
        else
            last = rule == 15;
        if (last) {
            if (0) /* SHC regalloc barrier */
                side = 0;
            if (sel->enemy_defeats >= 5)
                mission_end_round(f, 4, 1);
            else
                mission_end_round(opp, 4, 1);
        } else {
            switch (sel->time_up_result) {
            case 0:
                goto next;
            case 1:
                mission_end_round(f, 4, 1);
                break;
            case 2:
                mission_end_round(opp, 4, 1);
                break;
            }
        }
        return 1;
    }
next:
    {
        int *row = sel->condition_counters[side];

        switch (rule) {
        case 20:
            if (row[2] == 0xffff)
                mission_end_round(f, 5, 1);
            break;
        case 23:
            if (row[3] == 15)
                mission_end_round(f, 5, 1);
            break;
        case 25:
            if (0) /* SHC regalloc barrier */
                sel->time_up_result = 0;
            switch (opp->reaction) {
            case 3:
            case 4:
                mission_end_round(f, 5, 1);
            }
            break;
        }
    }
    return 0;
}

int mission_can_offer_continue_bet(void)
{
    Fighter *f = g_match.player_fighter;

    switch (g_match.mission_condition) {
    case 17:
        if (f->round_wins < f->rounds_to_win)
            return 1;
    }
    return 0;
}

extern char k_fmt_mission_condition_label[];

int mission_is_quicksand_rule(void)
{
    switch (g_mission_condition_id) {
    case 2:
    case 8:
        return 1;
    }
    return 0;
}

void mission_draw_condition_labels(Fighter *f)
{
    int n = f->side;
    unsigned int mask = g_battle_mode_work.condition_labels[n];
    Label *p = g_mission_condition_label_table[n];
    int y = 108;
    int i;

    for (i = 0; i < 32; i++, mask >>= 1, p++) {
        int color;
        int w;

        if ((mask & 1) == 0)
            continue;
        color = p->color;
        w = 120;
        switch (i) {
        default:
            break;
        case 6:
            w = 148;
            break;
        case 2:
        case 3:
            {
                float v = f->motion_rate;
                float s, c;
                int hi = 228;
                int lo = 0;

                if (v != 1.0f) {
                    g_battle_mode_work.condition_values[n][3] += (v - 1.0f) / 8.0f;
                    fsca((int)(g_battle_mode_work.condition_values[n][3] * 65536.0f), &s, &c);
                    s = (s + 1.0f) / 2.0f;
                    s = 0.0f > s ? 0.0f : s;
                    s = s > 1.0f ? 1.0f : s;
                    if (v >= 1.0f)
                        lo += s * 228.0f;
                    else {
                        hi -= (1.4f - v) * 128.0f;
                        g_battle_mode_work.condition_values[n][3] = 0.0f;
                    }
                }
                color = 0xffe40000 | (hi << 8 | lo);
            }
            break;
        case 7:
            if (g_battle_mode_work.condition_counters[n][6] > 0) {
                g_battle_mode_work.condition_counters[n][6]--;
                if ((g_battle_mode_work.condition_counters[n][6] & 8) == 0)
                    break;
            }
            goto next;
        }
        {
        int x;
        if (n == 0)
            x = w;
        else
            x = 640 - w;
        text_printf_centered(x, y, k_fmt_mission_condition_label, color, 2000.0002f, 0, p->text);}
    next:
        y += 24;
    }
}

extern void hud_life_chips_reset(Fighter *f);
extern void sound_play_announcer(int n);
extern void fighter_set_position(Fighter *f, float x, float y, float z, float a);
extern void pose_overlay_clear(Fighter *f);
extern void fighter_force_move(Fighter *f, int n);
extern Camera g_camera_state;
typedef struct { int color; char pad_04[76]; } LabelColor;
extern LabelColor g_mission_revival_label_colors[];
extern char k_str_mission_blank[], k_str_mission_ok[], k_fmt_mission_bonus[], k_fmt_mission_revivals_left[];
extern char *strcpy(char *dst, char *src);
void mission_revive_enemy(Fighter *f);
#define ABS(x) ((x) < 0.0f ? -(x) : (x))

void mission_apply_drift(Fighter *f)
{
    int side = f->side;
    Select *sel = &g_battle_mode_work;
    Vec4 *v = &sel->drift[side];

    if (v->w == 0.0f)
        return;
    {
        f->pos.x += v->x;
        f->pos.z += v->z;
        f->last_pos.x += v->x;
        f->last_pos.z += v->z;
        if (f->airborne == 0) {
            float k = sel->drift_decay[side];

            v->x *= k;
            v->z *= k;
        }
    }
}

void mission_update_revival(Fighter *f)
{
    int side = f->side;

    if (f->control_type == 1) {
        int *color;

        color = &g_mission_revival_label_colors[side].color;
        g_battle_mode_work.condition_labels[f->side] |= 32;
        if (g_battle_mode_work.enemy_defeats == 5) {
            sprintf(g_battle_mode_work.condition_text[side], k_str_mission_ok);
            *color = 0xffe8e8e8;
        } else {
            if (g_battle_mode_work.enemy_defeats > 5) {
                sprintf(g_battle_mode_work.condition_text[side], k_fmt_mission_bonus, g_battle_mode_work.enemy_defeats - 5);
                *color = 0xffe8e800;
            } else {
                sprintf(g_battle_mode_work.condition_text[side], k_fmt_mission_revivals_left, 5 - g_battle_mode_work.enemy_defeats);
                *color = 0xff00e8e8;
            }
        }
        if (g_battle_mode_work.condition_counters[side][4] > 0) {
            float t, k;

            g_battle_mode_work.condition_counters[side][4]--;
            g_battle_mode_work.condition_counters[side][5] = 0;
            t = g_battle_mode_work.condition_counters[side][4];
            k = 120.0f;
            g_system.fighter_alpha[side] = t * 255.0f / k;
            if (g_battle_mode_work.condition_counters[side][4] == 0)
                mission_revive_enemy(f);
            f->opponent->attack_phase = f->incoming_attack_phase = 0;
            if (g_system.game_frame & 8)
                strcpy(g_battle_mode_work.condition_text[side], k_str_mission_blank);
        } else {
            g_battle_mode_work.condition_counters[side][5]++;
            if (g_match.scene == 1) {
                if (g_battle_mode_work.condition_counters[side][5] == 3)
                    g_system.fighter_alpha[side] = 255;
            }
        }
    }
}

void mission_count_enemy_defeat(Fighter *f)
{
    int side;

    if (g_match.scene == 1 && f->control_type == 1) {
        side = f->side;
        f->defeat_kind = 0;
        f->input_enabled = 0;
        if (g_battle_mode_work.condition_counters[side][5] > 0) {
            sound_play_announcer(23);
            g_battle_mode_work.condition_counters[side][4] = 120;
            g_battle_mode_work.enemy_defeats++;
            g_battle_mode_work.condition_counters[side][5] = 0;
        }
    }
}

void mission_revive_enemy(Fighter *f)
{
    Fighter *opp = f->opponent;
    float x, a;
    int dir;

    if (g_match.scene != 1)
        return;
    {
        f->life_recovery = 240.0f;
        hud_life_chips_reset(f);
        sound_play_announcer(15);
        x = opp->pos.x;
        dir = g_system.frame & 1;
        if (x < -5.0f)
            dir = 1;
        else if (x > 5.0f)
            dir = 0;
        if (dir) {
            x += 7.0f;
            a = -0.25f;
        } else {
            x += -7.0f;
            a = 0.25f;
        }
        fighter_set_position(f, x, 0.0f, 0.0f, a);
        pose_overlay_clear(f);
        fighter_force_move(f, 0);
        f->input_enabled = 1;
        opp->last_pos = opp->pos;
    }
}

void mission_update_side_camera(void)
{
    float v0;
    GameState *gs = &g_match;
    Fighter *f;
    Mtx *m;
    Camera *cam;
    float d;
    float k;
    switch (gs->scene) {
        case 4:
            return;
        case 24:
            return;
    }
    f = gs->player_fighter;
    m = f->last_root_matrix;
    if (f->on_right_side)
        k = -1.0f;
    else
        k = 1.0f;
    cam = &g_camera_state;
    cam->mode = 16;
    cam->yaw = 0.0f;
    cam->pitch = -0.0138888881f;
    v0 = 4.0f;
    cam->distance = (v0 > m->y) ? (v0) : (m->y);
    d = ((m->x + k) - cam->target_x) * 0.2f;
    if (!(((d < 0.0f) ? (-d) : (d)) < 0.0f))
        d = (d > 0.05f) ? (0.05f) : (d);
    else
        if ((-0.05f) > d)
        d = -0.05f;
    else
        d = d;
    cam->target_x += d;
    cam->target_y += 0.2f * ((-cam->target_y) + 1.2f);
    cam->target_z += 0.2f * (m->z - cam->target_z);
}

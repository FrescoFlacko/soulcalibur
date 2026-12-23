/* @unit 8c0957e0-8c098a40 -round=zero -speed */
#include "game/stage_task.h"
#define fabsf(x) _builtin_fabsf(x)

typedef struct { float x, y, z, w; } Vec4;
typedef struct { short x, z; } Spot;
typedef struct { float m[12]; float x, y, z, w; } Bone;
typedef struct {
    char unk_0000[0x1D4];
    Bone *now, *last;
    char unk_01DC[17884 - 0x1DC];
} Record;
typedef struct { char unk_00[6]; signed char start_frame; } Hit;
typedef struct {
    unsigned short *move;
    unsigned short level;
    short cooldown, frame;
    unsigned short stance;
} Choice;
typedef struct { unsigned short *move; unsigned int need; } Step;
typedef struct { Step v[17]; } Steps;
typedef struct { int v[4]; } Odds;
typedef struct { short a, b, c, d; } Slot;
typedef struct { char unk_000[256]; Slot slots[16]; } SlotWork;

/* What the computer player works with; one for each side. */
typedef struct {
    short side;
    short level;
    unsigned short personality;
    short base_hold_time;
    unsigned short base_skill;
    unsigned short base_react_threshold;
    unsigned short base_guard_threshold;
    short mode;
    short registers[8];
    short counters[8];
    unsigned short unk_30;
    unsigned short unk_32;
    unsigned short script_level;
    unsigned short script_heights;
    unsigned short move;
    unsigned short special_stance;
    char unk_3C[0x42 - 0x3C];
    short character;
    unsigned short threat_flags;
    short guard_chosen;
    unsigned short threat_distance;
    short opponent_angle;
    short opponent_angle_abs;
    unsigned short opponent_direction;
    short opponent_direction_signed;
    unsigned short opponent_facing;
    short opponent_facing_signed;
    unsigned short opponent_state_flags;
    unsigned short state_flags;
    short attack_result;
    short opponent_attack_result;
    short distance_speed;
    unsigned short range_margin;
    unsigned short guard_chance_low;
    unsigned short guard_chance_high;
    unsigned short skill;
    unsigned short react_threshold;
    unsigned short guard_threshold;
    short pause_frames;
    unsigned short guard_rate;
    unsigned short aggression;
    unsigned short impact_rate;
    unsigned short reach;
    unsigned short opponent_reach;
    unsigned short guard_chance;
    unsigned short peak_guard_chance;
    unsigned short opponent_move_uses;
    short confidence;
    short distance;
    char edge_probe[0x8A - 0x82];
    short opponent;
    int opponent_press_rate;
    int opponent_presses;
    short unk_94;
    short last_move;
    char unk_98[0x9A - 0x98];
    short base_aggression;
    short base_guard_rate;
    short won_easily;
    short limb_reach_checked;
    short input_delay;
    short taunting;
    unsigned short decision_source;
    unsigned int guard_updates;
    unsigned short **script_table;
    unsigned short *script_start;
    unsigned short *script;
    unsigned short *script_return;
    int script_input;
    unsigned short turn_buttons;
    unsigned short block_buttons;
    float script_wait;
    short unk_C8;
    char unk_CA[0xCC - 0xCA];
    unsigned short script_kind;
    unsigned short script_interruptible;
    unsigned short opening_count;
    short skill_bonus;
    short base_guard_chance_low;
    short base_guard_chance_high;
    short base_input_delay;
    short threat_phase;
    char unk_DC[0xE0 - 0xDC];
    short decision_cooldown;
    short base_range_margin;
    short victory_delay;
    char unk_E6[0xE8 - 0xE6];
    int script_op;
    int last_attack;
    int last_reaction;
    char unk_F4[0xF8 - 0xF4];
    int hold_buttons;
    float hold_time;
    char unk_100[0x1A0 - 0x100];
    Spot opponent_joints[46];
    Vec4 opponent_limb_ends[8];
    float speed_x;
    float speed_y;
    char unk_2E0[0x2E8 - 0x2E0];
    short burst_count;
    char unk_2EA[0x2F0 - 0x2EA];
    int draw_burst_counter;
    char unk_2F4[0x2F8 - 0x2F4];
    int range_shift;
} Entry;                            /* 0x2FC bytes */

typedef struct {
    unsigned short player;
    char unk_002[110];
    unsigned short power;           /* 0x70 */
    char unk_072[16];
    short hits[3];                  /* 0x82 */
    char unk_088[74];
    short skill_bonus;
} Attack;
typedef struct {
    int react_threshold;
    short guard_threshold, unk_06, skill, unk_0A;
    short guard_rate, aggression, impact_rate, guard_chance_low, guard_chance_high;
    unsigned short unk_16;
    short hold_time, input_delay, range_margin, unk_1E;
} Level;
typedef struct { signed char level, column; } Rank;
typedef struct { int move, unk_04; short frame; } Move;
typedef struct {
    char unk_000[0x64];
    int mode;                       /* 0x64 */
    char unk_068[0x70 - 0x68];
    int unk_070;
    char unk_074[0x130 - 0x74];
    int unk_130;
} Game;

typedef struct Body Body;
struct Body {
    char unk_00[0x5C0C];
    int side;
    char unk_5C10[0x5C1C - 0x5C10];
    int level;
    int column;
    char unk_5C24[0x5C30 - 0x5C24];
    int selected_character;
    char unk_5C34[0x5CBC - 0x5C34];
    int motion_character;
    char unk_5CC0[0x5CC4 - 0x5CC0];
    int character;
    char unk_5CC8[0x5CE4 - 0x5CC8];
    int on_right;
    char unk_5CE8[0x5CEC - 0x5CE8];
    int win_run;
    char unk_5CF0[0x5D38 - 0x5CF0];
    Body *opponent;
    char unk_5D3C[0x5DB0 - 0x5D3C];
    float *position;
    char unk_5DB4[0x5DB8 - 0x5DB4];
    Mtx *body_matrix;
    char unk_5DBC[0x7888 - 0x5DBC];
    int buttons_held;
    int unk_788C;
    int buttons_pressed;
    char unk_7894[0x78DC - 0x7894];
    float sink_depth;
    char unk_78E0[0x7908 - 0x78E0];
    float heading;
    float unk_790C;
    float unk_7910;
    float unk_7914;
    float opponent_angle;
    float opponent_angle_abs;
    char unk_7920[0x7958 - 0x7920];
    int homing_mode;
    char unk_795C[0x7978 - 0x795C];
    int homing;
    char unk_797C[0x7AA0 - 0x797C];
    int early_end_frame;
    char unk_7AA4[0x7AC4 - 0x7AA4];
    float next_frame;
    char unk_7AC8[0x7C04 - 0x7AC8];
    Hit *attack;
    char unk_7C08[0x7C3C - 0x7C08];
    int move;
    char unk_7C40[0x7C48 - 0x7C40];
    int move_flags;
    char unk_7C4C[0x7C54 - 0x7C4C];
    int busy;
    int reaction;
    char unk_7C5C[0x7C64 - 0x7C5C];
    int crouching;
    int down;
    int airborne;
    char unk_7C70[0x7C7C - 0x7C70];
    int throw_role;
    int guarding;
    char unk_7C84[0x7C90 - 0x7C84];
    int attack_phase;
    char unk_7C94[0x7D20 - 0x7C94];
    int charge_level;
    int charge_state;
    char unk_7D28[0x7D54 - 0x7D28];
    float life;
    char unk_7D58[0x7D84 - 0x7D58];
    float attack_damage;
    char unk_7D88[0x7D90 - 0x7D88];
    unsigned int *taken_attack;
    char unk_7D94[0x7DEC - 0x7D94];
    int attack_kind;
    char unk_7DF0[0x7E3C - 0x7DF0];
    float stun_frames;
    char unk_7E40[0x7F24 - 0x7E40];
    int attack_level;
    char unk_7F28[0x8690 - 0x7F28];
    Vec3 target;
    char unk_869C[0x86B8 - 0x869C];
    float time_scale;
    char unk_86BC[0x86DC - 0x86BC];
};

extern Entry g_ai_work[];
extern Body g_fighters[];
extern Game g_match;
extern int g_cmdlist_demo_state;
extern int g_system_demo_kind;
extern Level g_ai_level_tuning[][8];
extern Level g_ai_high_level_tuning[][16];
extern Rank g_ai_rank_level_map[][8][4];
extern int g_ai_character_script_tables[];
extern unsigned short g_ai_character_reach[];
extern Move **g_ai_character_choice_tables[];
extern float g_ai_opponent_angle;
extern short k_ai_octant_angle_limits[];
extern char g_ai_direction_error_msg[];
extern int mission_is_quicksand_rule(Attack *attack);
extern int mission_targets_one_side(Body *body);
extern int mission_has_shifting_wind(Body *body);
extern int rand_lfsr(void);
extern float math_sin_turns(float angle);
extern float math_get_last_cos(void);
extern float math_atan2_turns(float x, float z);
extern void debug_log_stub(char *format, ...);
extern short g_ai_ground_probe_directions[];
extern void math_mtx_rot_zyx(Mtx *matrix, float x, float y, float z);
extern int ring_is_outside_stage(float x, float z);
extern float g_fighter_distance;
extern Record g_fighter_models[];
extern signed char g_ai_attack_bit_joints[];
extern Vec4 g_ai_attack_reach_vector;
extern int rand(void);
extern int abs(int number);
extern float math_hypot_2d(float x, float z);
extern float math_cos_turns(float angle);
extern int math_isqrt(unsigned int square);
extern int math_sin12_fixed(int angle);
extern unsigned short g_ai_script_no_yarare_ukemi[], *g_ai_script_table[];
extern char g_ai_counter_index_error_msg[], g_ai_command_attribute_error_msg[], g_ai_extended_command_error_msg[];
extern int cmdlist_is_demo_playing(void);
extern void cmdlist_setup_demo_scene(Body *body, int a, int b);
extern unsigned short g_ai_script_kamae_kai[], g_ai_script_escape_back_run[], g_ai_reaction_test_random_masks[], g_ai_reaction_test_fields[];
extern Odds g_ai_react_odds_by_level;
extern Steps g_ai_react_step_table;
extern short g_match_fight_time;
extern int ai_collect_quick_attacks(Entry *ai, Choice *choice, int start);
extern int ai_collect_attacks(Entry *ai, Choice *choice, int start, int heights, int range);
extern int ai_collect_attacks_by_odds(Entry *ai, Choice *choice, int start, int heights, int range, int level, int rate);
extern Choice *g_ai_attack_candidates[];
void ai_set_move_script(Body *body, Entry *ai, unsigned short *move);
void ai_end_move_script(Body *body, Entry *ai);
void ai_run_move_script(Body *body, Entry *ai);
void ai_start_move_script(Body *body, Entry *ai, unsigned short *move);
void ai_react_to_opponent(Body *body, Entry *ai, int force);

void ai_clear_input_history(SlotWork *work)
{
    int i;

    for (i = 0; i < 16; i++)
        work->slots[i].a = work->slots[i].b = work->slots[i].c = 0;
}

Entry *ai_get_work(int number)
{
    return &g_ai_work[number];
}

/* Strength of an attack after the bonuses of the attacker. */
int ai_get_aggression(Attack *attack)
{
    Body *body = &g_fighters[attack->player];
    int power;
    short *hits;

    if (mission_is_quicksand_rule(attack)) {
        power = attack->power;
        power += (int)((float)power * _builtin_fabsf(body->sink_depth) * 10.0f);
        if (power > 4096)
            power = 4096;
        return power;
    } else if (mission_targets_one_side(body)) {
        power = attack->power;
        power += (-body->life + 240.0f) * 2.0f;
        if (power > 4096)
            power = 4096;
        return power;
    } else if (mission_has_shifting_wind(body)) {
        hits = attack->hits;
        power = attack->power;
        if (hits[0] || hits[1] || hits[2]) {
            power *= 3;
            attack->skill_bonus += 10;
            if (power > 4096)
                power = 4096;
        }
        return power;
    } else
        return attack->power;
}

/* Sets up the computer player's work for one fighter. */
void ai_init(Body *body)
{
    register int i;
    int rank;
    int column2;
    int level2;
    Entry *ai;
    Move **list, **moves;
    Game *game;
    int limit;
    int side;
    unsigned character;
    Move *move;
    int level;
    Level (*table)[8];
    Move **end;
    Level *tune;
    Rank *p;
    Body *opponent;
    int column;

    opponent = body->opponent;
    side = body->side;
    column = body->column;
    limit = 8;
    ai = &g_ai_work[side];
    level = body->level;
    character = body->character;

    g_cmdlist_demo_state = 0;
    game = &g_match;
    if (game->unk_070 == 1 || game->unk_130 == 1) {
        ai->won_easily = 0;
        ai->opening_count = 0;
    }
    while (0) { ai->base_aggression = 0; } /* SHC regalloc barrier */
    table = g_ai_level_tuning;
    if (game->mode != 8 && level <= 4) {
        if (column < 0)
            column = 0;
        else if (column > 7)
            column = 7;
        while (0) { table = 0; } /* SHC regalloc barrier */
        if (g_system_demo_kind) {
            if (side == 0) {
                if (level < 2)
                    level = 2;
            } else
                level = 1;
            column2 = column;
        } else {
            rank = opponent->win_run;
            if (rank) {
                Rank *ranks = g_ai_rank_level_map[level][column];
                level = rank - 1;
                if (level > 3)
                    level = 3;
                else if (level < 0)
                    level = 0;
                {
                    Rank *q = (Rank *)((int)ranks + (level <<= 1));
                    level = q->level;
                    column = q->column;
                }
                if (rank > 3)
                    rank = 3;
                else if (rank < 0)
                    rank = 0;
                p = ranks;
                p += rank;
                level2 = p->level;
                column2 = p->column;
            } else {
                column2 = (int)g_ai_rank_level_map[level][column];
                p = (Rank *)column2;
                level2 = p->level;
                column2 = p->column;
            }
        }
        while (0) { level = 0; } /* SHC regalloc barrier */
        while (0) { column2 = 0; }
        ai->level = level;
        if (g_system_demo_kind)
            column = 6 - side * 4;
        if (column > limit)
            ;
        if (ai->won_easily == 0 || column == 7 || level == 4)
            tune = &table[level][column];
        else
            tune = &table[level2][column2];
    } else {
        if (level <= 4)
            tune = &table[level][column];
        else
            tune = &g_ai_high_level_tuning[level - 5][column];
    }
    ai->personality = rand_lfsr() & 3;
    ai->side = side;
    ai->character = character;
    ai->opponent = opponent->character;
    ai->opponent_direction = 0;
    ai->opponent_direction_signed = 0;
    ai->attack_result = 0;
    ai->opponent_attack_result = 0;
    ai->script_table = (unsigned short **)g_ai_character_script_tables[character];
    ai->react_threshold = ai->base_react_threshold = tune->react_threshold;
    ai->skill = ai->base_skill = tune->skill;
    ai->guard_threshold = ai->base_guard_threshold = tune->guard_threshold;
    ai->input_delay = ai->base_input_delay = tune->input_delay;
    ai->guard_chance_low = ai->base_guard_chance_low = tune->guard_chance_low;
    ai->guard_chance_high = ai->base_guard_chance_high = tune->guard_chance_high;
    ai->base_hold_time = tune->hold_time;
    ai->guard_rate = ai->base_guard_rate = tune->guard_rate;
    ai->aggression = ai->base_aggression = tune->aggression;
    ai->impact_rate = tune->impact_rate;
    if (opponent->selected_character == 3 || opponent->selected_character == 5)
        ai->impact_rate += ai->impact_rate / 4U;
    ai->range_margin = ai->base_range_margin = tune->range_margin;
    ai->unk_94 = tune->unk_16 << 3;
    ai->reach = g_ai_character_reach[character];
    ai->opponent_reach = g_ai_character_reach[opponent->character];
    ai->threat_distance = ai->opponent_reach - 600;
    if (ai->opponent_reach > 3000 && ai->range_margin < 777)
        ai->range_margin = 777;
    while (0) { body = 0; side = 0; } /* SHC regalloc barrier */
    if (g_system_demo_kind && side) {
        ai->react_threshold = ai->base_react_threshold = 20000;
        ai->guard_threshold = ai->base_guard_threshold = 33000;
    }
    ai->pause_frames = 0;
    ai->confidence = 3800;
    ai->script = 0;
    ai->last_attack = 0;
    ai->last_reaction = 0;
    ai->script_return = 0;
    ai->script_wait = 0.0f;
    ai->unk_C8 = 0;
    ai->script_input = 0;
    ai->script_op = 0;
    ai->script_interruptible = 0;
    for (i = 0; i < 8; i++) {
        ai->registers[i] = 0;
        ai->counters[i] = 0;
    }
    ai->opponent_press_rate = 0;
    ai->guard_updates = 0;
    ai->opponent_presses = 0;
    ai->taunting = 0;
    ai->limb_reach_checked = 0;
    ai->hold_time = 0.0f;
    ai->victory_delay = 0;
    ai->burst_count = 0;
    ai->draw_burst_counter = 0;
    if (game->mode != 1)
        ai->skill_bonus = 0;
    moves = g_ai_character_choice_tables[body->character];
    for (list = moves; list < moves + 9; ) {
        for (move = *list++; move->move; move++)
            move->frame = 0;
    }
    ai->range_shift = 0;
    if (game->mode != 8 &&
        (character == 11 || character == 4 || character == 12 || character == 8 || character == 15)) {
        if (ai->skill > 130) {
            ai->skill = ai->base_skill = 1.1f * ai->skill;
            ai->react_threshold = ai->base_react_threshold = ai->react_threshold * 0.95f;
            ai->guard_threshold = ai->base_guard_threshold = 0.9f * ai->guard_threshold;
            ai->base_aggression += ai->aggression + 40;
            if (ai->base_aggression > 4014)
                ai->base_aggression = 4014;
            ai->aggression = ai->base_aggression;
            ai->base_guard_rate += ai->guard_rate + 20;
            if (ai->base_guard_rate > 1843)
                ai->base_guard_rate = 1843;
            ai->guard_rate = ai->base_guard_rate;
            ai->range_shift = 2;
        }
    }
}

/* Angle from the fighter to where the opponent's move will take it, 4096 to a turn. */
int ai_calc_opponent_angle(Body *body)
{
    Body *opponent = body->opponent;
    Vec3 *target = &body->target;
    Vec3 *origin = (Vec3 *)&body->body_matrix->f[12];
    unsigned int state = opponent->move;
    float dx = 0.0f, dz = 0.0f;
    float angle, turn;

    (void)&opponent;
/* A quarter of a step in the direction the opponent is moving; 70, 35, 100, 290, 325 and
   260 degrees off the fighter's own direction. */
#define LEAD(turn) dz = math_sin_turns(body->heading + (turn)); dx = math_get_last_cos()
    if (state >= 48 && state < 62) {
        if (state < 52) {
            LEAD(0.19444445f);
        } else if (state >= 53 && state < 57) {
            LEAD(0.09722223f);
        } else if (state >= 58) {
            LEAD(100.0f / 360.0f);
        }
    } else if (state >= 64 && state < 78) {
        if (state < 68) {
            LEAD(290.0f / 360.0f);
        } else if (state >= 69 && state < 73) {
            LEAD(0.9027778f);
        } else if (state >= 74) {
            LEAD(260.0f / 360.0f);
        }
    }
    dx *= 0.25f;
    dz *= 0.25f;
    angle = math_atan2_turns(target->x + dx - origin->x, target->z + dz - origin->z);
    g_ai_opponent_angle = angle;
    if (body->throw_role >= 1) {
        angle -= body->unk_790C;
        turn = angle + 0.5f;
        turn -= body->unk_7914;
    } else
        turn = angle - body->heading;
    return turn * 4096.0f;
}

void ai_update_opponent_angle(Body *body, Entry *ai)
{
    int angle = ai_calc_opponent_angle(body);
    int size = angle < 0 ? -angle : angle;

    ai->opponent_angle = angle;
    ai->opponent_angle_abs = size;
}

unsigned int ai_classify_opponent_direction(Body *player, Entry *ai)
{
    int last, angle, i;
    unsigned int prev;
    Body *opp;

    angle = ai->opponent_angle;
    last = 0;
    prev = ai->opponent_direction;
    angle &= 0xFFF;
    i = 0;
    for (; i <= 8; i++) {
        int cur = k_ai_octant_angle_limits[i];
        unsigned int oct = i & 7;
        if (angle < cur) {
            if (prev != oct) {
                if (prev == ((oct - 1) & 7) && angle <= last + 57)
                    goto done;
                if (prev == ((oct + 1) & 7) && angle >= cur - 57)
                    goto done;
            }
            prev = oct;
            goto done;
        }
        last = cur;
    }
    debug_log_stub(g_ai_direction_error_msg, angle);
done:
    opp = player->opponent;
    ai->opponent_state_flags = ((opp->crouching != 0) | (opp->down ? 2 : 0)) |
                 (opp->busy ? 4 : 0) | (opp->reaction & 0x7F00);
    ai->state_flags = ((player->crouching != 0) | (player->down ? 2 : 0)) |
                 (player->busy ? 4 : 0) | (player->reaction & 0x7F00);
    return prev;
}

unsigned int ai_classify_facing_direction(Body *player, Entry *ai)
{
    int last, angle, i;
    unsigned int prev;

    angle = (int)(player->opponent_angle * 4096.0f) & 0xFFF;
    i = 0;
    last = 0;
    prev = ai->opponent_facing;
    for (; i <= 8; i++) {
        int cur = k_ai_octant_angle_limits[i];
        unsigned int oct = i & 7;
        if (angle < cur) {
            if (prev != oct) {
                if (prev == ((oct - 1) & 7) && angle <= last + 57)
                    goto done;
                if (prev == ((oct + 1) & 7) && angle >= cur - 57)
                    goto done;
            }
            prev = oct;
            goto done;
        }
        last = cur;
    }
    debug_log_stub(g_ai_direction_error_msg, angle);
done:
    return prev;
}

/* Look for the ground at six points around a player. */
int ai_probe_ground_around(Body *player, char *found)
{
    Mtx m;
    Vec4 in, out;
    float *position;
    short *direction;
    char *result;
    float x, angle, s, c;
    int i, total, r;

    math_mtx_rot_zyx(&m, 0.0f, player->heading, 0.0f);
    direction = g_ai_ground_probe_directions;
    position = player->position;
    m.f[12] = position[12];
    m.f[13] = 0.0f;
    m.f[14] = position[14];
    result = found + 130;
    total = 0;
    in.y = 0.0f;
    in.w = 1.0f;
    for (i = 0; i < 6; i++) {
        angle = *direction * (1.0f / 4096.0f);
        direction++;
        s = math_sin_turns(angle);
        c = math_get_last_cos();
        in.x = s * 2.9900795f;
        in.z = c * 2.9900795f;
        ld_ext((float (*)[4])&m);
        ftrv((float *)&in, (float *)&out);
        x = out.x;
        r = ring_is_outside_stage(x, out.z);
        total += r;
        *result++ = r;
    }
    return total;
}

/* How likely the computer player is to guard now, 0 to 0xFFFF. */
int ai_calc_guard_chance(Body *body, Entry *ai)
{
    Bone m;
    Vec4 in, out;
    Body *other = body->opponent;
    int chance = 0;
    int count = ai->guard_updates;
    int high = 0;
    int low = 0;
    int near = 0;
    int busy = ai->opponent_presses;
    int flags = ai->threat_flags;
    int shift, n, v;
    count = count + 1;
    ai->guard_updates = count;
    ai_update_opponent_angle(body, ai);
    if ((rand() & 32767) > ai->react_threshold - 5000) {
if (0) count++; /* SHC regalloc barrier */
        n = ai_classify_opponent_direction(body, ai);
        ai->opponent_direction = n;
        if (n > 4)
            n -= 8;
        ai->opponent_direction_signed = n;
        n = ai_classify_facing_direction(other, ai);
        ai->opponent_facing = n;
        if (n > 4)
            n -= 8;
        ai->opponent_facing_signed = n;
        if ((rand_lfsr() & 511) > ai->skill) {
            int side = ai->opponent_direction_signed;
            n = side;
            n = abs(n) / 2;
            if (side >= 0) {
                ai->opponent_facing_signed = n;
if (0) n++; /* SHC regalloc barrier */
                ai->opponent_facing = n;
            } else {
                ai->opponent_facing_signed = -n;
                ai->opponent_facing = (8 - n) & 7;
            }
        }
    }
    v = other->buttons_pressed;
    if (!(v & 64)) {
        if (v & 768)
            busy++;
    } else if (!(other->buttons_held & 960) && busy > 0)
        busy--;
    ai->opponent_presses = busy;
    if (0) busy++; /* SHC regalloc barrier */
    busy = busy / (count / 128 + 1);
    ai->opponent_press_rate = busy;
    n = ai->opponent_press_rate;
if (0) n++; /* SHC regalloc barrier */
    if (n >= 6) {
        n = n - 3;
        high = -(n * 2048);
        low = -(n * 1024);
        chance += n * 64;
    }
    high = high + ai->base_react_threshold;
    low = low + ai->base_guard_threshold;
    if (high <= 0)
        high = 1;
    if (low <= 0)
        low = 1;
    ai->react_threshold = high;
    ai->guard_threshold = low;
    if (!other->down || ai->threat_phase) {
        v = other->stun_frames * 4096.0f;
        if (v > 32) ;
        v = g_fighter_distance * 1000.0f;
        if (v > 8192)
            v = 8192;
        low = 8192 - v;
        chance = abs((int)(ai->opponent_direction << 29) >> 29) + 1;
        chance *= low / (body->down ? 8 : 16);
        if (ai->threat_phase) {
            int mask = 0x49024;
            int state = other->attack_kind;
            int edge, bit, frame;
            shift = 0;
            frame = other->opponent_angle_abs * 2048.0f;
            if (state & 3)
                edge = 450;
            else
                edge = 150;
            v = other->homing_mode;
            if (v > 0) {
                if (0) edge++; /* SHC regalloc barrier */
                if (0) edge++;
                edge += v * 128;
            }
            bit = 1 << other->selected_character;
            if ((mask & bit) && (state & 12) && frame > 2048 - edge) {
                if (0) if (bit) bit++, bit++; /* SHC regalloc barrier */
                shift = 7 - (bit == 32 ? 3 : 0);
            }
            if (frame < edge || shift) {
                Record *mine = &g_fighter_models[body->side];
                Bone *bones = mine->now, *root, *obones, *bone;
                Spot *spots = ai->opponent_joints, *spot;
                unsigned int *held = body->taken_attack;
                unsigned int limit;
                unsigned int b, bits, far3;
                Record *record;
                unsigned int i;
                int x, z, k, j, a, c, near2, turn, swing;
                n = ai->distance;
                limit = n * n;
                x = (int)(bones[1].x * 1000.0f) + 4000.0f * ai->speed_x;
                z = (int)(bones[1].z * 1000.0f) + 4000.0f * ai->speed_y;
                record = &g_fighter_models[other->side];
                obones = record->now;
                bits = *held;
                ai->limb_reach_checked = 0;
                for (b = 0x200000, i = 21; b > 0; b >>= 1, i--) {
                    k = g_ai_attack_bit_joints[i];
                    if ((b & bits) != 0) {
                        if (k) {
                            bone = obones + k;
                            spot = (Spot *)(k * 4 + (int)spots);
                            if (k >= 96) {
                                Vec4 *last = &ai->opponent_limb_ends[k - 96];
                                Bone *old;
                                float dx, dz, px, pz, dangle, angle, oz, length, ox;
                                unsigned int far2, far;
                                old = record->last;
                                in = g_ai_attack_reach_vector;
                                ai->limb_reach_checked = 1;
                                dx = bone->x - (old += k)->x;
                                dz = bone->z - old->z;
                                if (fabsf(dx) < 0.001f && fabsf(dz) < 0.001f) {
                                    near = 1;
                                    if (!(flags & 8)) {
                                        chance = 0;
                                        goto found;
                                    }
                                }
                                length = math_hypot_2d(dx, dz);
                                angle = math_atan2_turns(dx, dz);
                                dangle = angle - last->w;
                                last->w = angle;
                                px = bone->x;
                                pz = bone->z;
                                m = *bone;
                                m.x = px;
                                m.z = pz;
                                ld_ext((float (*)[4])&m);
                                ftrv((float *)&in, (float *)&out);
                                a = (int)out.x * 1000;
                                c = (int)out.z * 1000;
                                a = x - a;
                                c = z - c;
                                far = a * a + c * c;
                                if (other->attack_kind & 3) {
                                    for (n = 0; n < 4; n++) {
                                        angle += dangle;
                                        px += math_sin_turns(angle) * length;
                                        pz += math_cos_turns(angle) * length;
                                        length *= 0.98f;
                                    }
                                } else {
                                    px += dx * 2.5f;
                                    pz += dz * 2.5f;
                                }
                                m.x = px;
                                m.z = pz;
                                ld_ext((float (*)[4])&m);
                                ftrv((float *)&in, (float *)&out);
                                ox = out.x;
                                oz = out.z;
                                a = ox * 1000.0f;
                                c = oz * 1000.0f;
                                a = x - a;
                                c = z - c;
                                far2 = a * a + c * c;
                                if ((int)far < (int)far2)
                                    far2 = far;
                                if (far2 < limit)
                                    limit = far2;
                            }
                            {
                                int px, pz, wx, a, wz, c, d, e;
                                unsigned int f4;
                                wx = px = bone->x * 1000.0f;
                                wz = pz = bone->z * 1000.0f;
                                px = (spot->x - px) * 6;
                                pz = (spot->z - pz) * 6;
                                wx -= px;
                                wz = wz - pz;
                                a = x - wx;
                                c = z - wz;
                                f4 = a * a;
                                f4 += c * c;
                                if (f4 < limit)
                                    limit = f4;
                                f4 = (x - wx) * (x - wx) + (z - wz) * (z - wz);
                                if (f4 < limit)
                                    limit = f4;
                            }
                        }
                    } else if (j >= 96 && j <= 103) {
                        Vec4 *last = &ai->opponent_limb_ends[j - 96];
                        last->x = 0.0f;
                        last->y = 0.0f;
                        last->z = 0.0f;
                        last->w = 1.0f;
                    }
                }
                n = math_isqrt(limit) - 600;
if (0) n++; /* SHC regalloc barrier */
if (0) n++;
                if (n < 0)
                    n = 0;
                else if (n > 4096)
                    n = 4096;
if (0) n++; /* SHC regalloc barrier */
                near2 = 4096 - n;
                turn = other->move;
                n = math_sin12_fixed(near2 / 4 + 3072) + ((turn >= 171 && turn <= 187) * 4 + ai->opponent_move_uses) * 64 + 4096;
                chance += n / 2 + n * other->attack_damage * 4096.0f / 40000.0f;
                if (shift)
                    chance += chance >> shift;
            }
found:
            if (body->crouching && !(ai->threat_flags & 2))
                chance = 0;
            if (!other->homing && !(other->attack_kind & 3) && other->opponent_angle_abs >= 0.08333333f)
                chance = 0;
            if (other->character == 20 && other->airborne && other->attack_level == 13)
                chance *= 3;
            if (flags && !(flags & 24)) {
                float speed = 0.0f;
                if (other->charge_state == 6)
                    chance >>= 3;
                if (other->character == 18)
                    speed = 10.0f;
                else if (other->character == 3)
                    speed = 3.0f;
                if (other->next_frame < speed) {
                    if (flags & 1)
                        ai->threat_flags |= 8;
                } else if (!(flags & 128) || (rand_lfsr() & 127) < ai->skill) {
                    ai->guard_chosen = 1;
                    if ((flags & 32) || ai->distance > ai->reach + 1234
                        || (ai->distance > ai->reach - 900 && !(other->attack_kind & 3))
                        || (rand() & 32767) * (1.0f / 32767.0f) < 0.3f)
                        ai->mode = 1;
                    chance >>= 3;
                    if (!body->attack_phase)
                        ai->pause_frames = 0;
                }
            } else {
                int a = body->crouching, b = body->airborne, rate, base;
                if (near && (rand_lfsr() & 255) < ai->skill) {
                    if (body->guarding)
                        chance >>= 3;
                    ai->mode = 1;
                }
                if (other->charge_state == 2 && other->charge_level > 12) {
                    ai->guard_chosen = 1;
                    chance >>= 3;
                } else {
                    rate = ai->skill;
                    ai->guard_chosen = 0;
                    if (other->attack_kind & 3) {
                        chance += rate * 4 + (chance >> 3);
                    } else if ((other->attack_kind & 16) && ai->opponent_reach < 2500
                        && other->motion_character != 3) {
                        base = 4000;
                        if (chance > base) {
                            n = chance - 4000;
                            v = other->motion_character;
                            if (v != 5 && v != 17 && v != 7)
                                n = n >> 1;
                            n = n >> 1;
                            chance = n + base;
                        }
                    }
                    if (flags & 6) {
                        if (b)
                            chance >>= 3;
                        else if (!a) {
                            n = 3 - rate / 64;
                            if (n < 0)
                                n = 0;
                            chance += chance >> n;
                        }
                    } else if (a) {
                        chance >>= 3;
                        ai->pause_frames >>= 2;
                    } else if (other->attack_kind & 28) {
                        if (ai->opponent_angle_abs > 341)
                            chance >>= 2;
                        else
                            chance += chance >> 2;
                    }
                }
            }
        } else {
            if (other->move_flags & 0x20000000) {
                chance += (int)(other->next_frame * 1024.0f);
                ai->threat_flags |= 11;
                if (other->charge_state == 6)
                    chance >>= 3;
            }
            ai->guard_chosen = 0;
        }
        n = ai->distance_speed;
        v = ai->distance;
        if (n > 0)
            n = 0;
        v += n * 7;
        v -= ai->opponent_reach;
        v += ai->range_margin;
        n = -1000;
        n = n + v;
        if (other->attack_kind & 16)
            n -= 555;
        if (n > 0) {
            n /= 512;
            n++;
            chance >>= n;
            if (!body->crouching && !body->down && !(ai->threat_flags & 1))
                chance -= chance >> 2;
        }
    }
    if (body->down)
        chance += chance >> 1;
    if (chance < 0)
        chance = 0;
    else if (chance > 0xFFFF)
        chance = 0xFFFF;
    return chance;
}

void ai_set_move_script(Body *body, Entry *ai, unsigned short *move)
{
    ai->last_move = -1;
    ai->script_start = move;
    ai->script = move + 6;
    ai->script_return = 0;
    ai->script_op = 0;
    ai->script_wait = 0.0f;
    ai->script_input = 0;
    ai->script_interruptible = 0;
    ai->script_kind = 0xFFFF;
    ai->mode = 0;
    if (ai->victory_delay > 0)
        ai->victory_delay = -9999;
}

/* Ends the current move script. */
void ai_end_move_script(Body *body, Entry *ai)
{
    ai->script = 0;
    ai->script_return = 0;
    ai->script_op = 0;
    ai->script_wait = 0.0f;
    ai->script_input = 0;
    ai->script_kind = 0xFFFF;
    ai->script_interruptible = 0;
    ai->decision_cooldown = 0;
}

/* Runs the move script of the computer player until it has to wait. */
void ai_run_move_script(Body *body, Entry *ai)
{
    Body *enemy = body->opponent;
    int dist = g_fighter_distance * 1000.0f;
    float left, time;
    int num, lim;
    short jump;

    if (ai->decision_source > 3)
        ai->decision_source = 3;
    if (!ai->script) {
        if (!ai->script_return)
            return;
        ai->script = ai->script_return;
        ai->script_return = 0;
        ai->script_wait = 0.0f;
    }
    if (ai->script_interruptible == 1 || (ai->script_kind == 0 && !cmdlist_is_demo_playing())) {
        int kind = body->reaction;
        if (body->move == 439 || body->throw_role == -1)
            kind = 0;
        if ((kind && (kind < 2 || kind > 6))
            || (ai->script_kind >= 4 && ai->script_level > 1 && ai->guard_chance > ai->guard_chance_high + 3000)
            || (ai->script_kind == 0 && ai->guard_chance > ai->guard_chance_high + 3000)) {
            int number = body->move;
            if (number == 440 || number == 455) goto yes;
            if (number == 457) {
yes:
                if ((rand() >> 2 & 63) < ai->skill && rand_lfsr() * 2 > ai->react_threshold)
                    ai_set_move_script(body, ai, g_ai_script_no_yarare_ukemi);
                else
                    goto stop;
            } else
                goto stop;
        }
    }
    if (ai->script_wait < 0.0f)
        ai->script_wait = 0.0f;
    if (ai->script_wait &&  (ai->script_input & 0xFFFFC03F)) {
stop:
        ai->script_return = 0;
        ai->script = 0;
        ai->script_wait = 0.0f;
        if (ai->script_kind >= 4)
            ai->script_input = 0;
        return;
    }
    if (!cmdlist_is_demo_playing() && ai->script_kind == 0 && body->busy) {
for (;;) { break; }
        for (;;) { break; }
        if ((enemy->down || enemy->reaction) && dist < 2000)
            goto stop;
for (;;) { break; }
        if (dist < (ai->distance_speed < 0 ? 1200 : 1600))
            goto stop;
    }
start:
    left = ai->script_wait;
    if (left > 0.0f)
        goto wait;
    ai->script_wait = 0.0f;
next:
    {
        unsigned int op;
        if ((int)ai->script & 1) {
            ai_end_move_script(body, ai);
            return;
        }
        op = *ai->script++;
        if ((op & 0xC000) == 0xC000) {
        if (op == 0xFFFF) {
            if (!body->down && ai->script_kind >= 4 && body->reaction)
                ai->pause_frames >>= 1;
            if (ai->script_kind <= 2 && abs(ai->opponent_facing_signed) > 1) {
                ai->pause_frames = 0;
                ai->decision_cooldown = 3;
            }
            if (ai->script_return) {
                ai->script = ai->script_return;
                ai->script_return = 0;
                goto next;
            }
            ai->script = 0;
            return;
        }
        switch (op & 0x3FFF) {
        case 12: {
            unsigned short *p = ai->script;
            unsigned int count = p[0];
            if (ai->script_op != 0xC00C) {
                ai->counters[0] = count;
                ai->script_op = 0xC00C;
            }
            count = --ai->counters[0];
            if (0 < count) {
                ai->script = p - 1;
                return;
            }
            ai->script = p + 1;
            goto next;
        }
        case 1:
            ai_clear_input_history(ai);
            goto next;
        case 13: {
            unsigned short *p = ai->script;
            short *work = ai->registers;
            int a, b;
            num = (short)p[0] & 0xFFF;
            a = (short)p[1];
            lim = (short)p[2];
            b = (short)p[3];
            ai->script += 4;
            if (a >= 0x7000)
                {
                a &= 0xFFF;
                if (0) work++; /* SHC regalloc barrier */
                a = work[a];
            }
            if (b >= 0x7000)
                {
                b &= 0xFFF;
                b = work[b];
            }
            switch (lim) {
            case 0: work[num] = a + b; break;
            case 1: work[num] = a - b; break;
            case 2: work[num] = a * b; break;
            case 3: work[num] = a / b; break;
            case 4: work[num] = a % b; break;
            case 5: work[num] = a | b; break;
            case 6: work[num] = a & b; break;
            }
            goto next;
        }
        case 14: {
            unsigned short *p = ai->script;
            short *work = ai->registers;
            int a = (short)p[0];
            int kind = (short)p[1];
            int b = (short)p[2];
            int to = (short)p[3];
            int yes = 0;
            ai->script += 4;
            if (a >= 0x7000)
                {
                a &= 0xFFF;
                a = work[a];
            }
            if (b >= 0x7000)
                {
                b &= 0xFFF;
                b = work[b];
            }
            switch (kind) {
            case 0: yes = a == b; break;
            case 1: yes = a != b; break;
            case 2: yes = a > b; break;
            case 3: yes = a >= b; break;
            case 4: yes = a < b; break;
            case 5: yes = a <= b; break;
            }
            if (!yes)
                goto next;
for (;;) { break; }
            if (to >= 0x7000) {
                if (to >= 0x7800) {
                    to -= 0x7800;
                    ai_set_move_script(body, ai, g_ai_script_table[to]);
                } else {
                    to -= 0x7000;
                    ai_set_move_script(body, ai, ai->script_table[to]);
                }
                goto start;
            }
            for (;;) { break; }
            ai->script += to;
            for (;;) { break; }
            goto next;
            break;
        }
        case 2: {
            unsigned int to = (short)*ai->script++;
            int a = (short)*ai->script++;
            if (a >= 0x7000)
                a = ai->registers[a - 0x7000];
            if (to >= 8)
                debug_log_stub(g_ai_counter_index_error_msg, to);
            else
                ai->registers[to] = a;
            goto next;
        }
        case 3: {
            unsigned int kind = (short)*ai->script++;
            if (kind >= 9)
                debug_log_stub(g_ai_command_attribute_error_msg, kind);
            else {
                if (!ai->decision_cooldown && kind >= 4)
                    ai->decision_cooldown = 5;
                ai->script_kind = kind;
                ai->script_interruptible = *ai->script++;
            }
            goto next;
        }
        case 4: {
            unsigned short *p = ai->script;
            short *count = ai->counters;
            int low, high, now;
            if (ai->script_op != 0xC004) {
                count[0] = 0;
                ai->script_op = 0xC004;
            }
            now = (short)p[0];
            low = (short)p[1];
            high = (short)p[2];
            if (now == 0)
                now = ai->opponent_direction;
            else
                now = ai->opponent_facing;
for (;;) { break; }
            if (++count[0] < 30 && (now < low || now > high)) {
                ai->script -= 1;
                left = 1.0f;
                break;
            }
            ai->script = p + 4;
            goto next;
        }
        case 5: {
            unsigned short *p = ai->script;
            short *count = ai->counters;
            int low, high, now;
            if (ai->script_op != 0xC005) {
                count[0] = 0;
                ai->script_op = 0xC005;
            }
            now = (short)p[0];
            low = (short)p[1];
            high = (short)p[2];
            if (now == 0)
                now = ai->opponent_direction_signed;
            else
                now = ai->opponent_facing_signed;
for (;;) { break; }
            if (++count[0] < 30 && (now < low || now > high)) {
                ai->script -= 1;
                left = 1.0f;
                break;
            }
            p += 4;
            ai->script = p;
            goto next;
        }
        case 6: {
            unsigned short *p = ai->script;
            short *count = ai->counters;
            if (ai->peak_guard_chance > ai->guard_chance_high) {
                ai->script = 0;
                ai->script_return = 0;
                ai->script_wait = 0.0f;
                break;
            }
            ai->script -= 1;
            if (ai->script_op != 0xC006) {
                count[0] = p[0];
                count[1] = ai->reach * (short)p[1] / 4096;
                count[2] = p[2];
                count[3] = p[3];
                count[4] = rand_lfsr() & 255;
                ai->script_op = 0xC006;
            }
            ai_react_to_opponent(body, ai, 0);
            left = ai->script_wait;
            break;
        }
        case 7: {
            unsigned short *p = ai->script;
            int bit, mask;
            num = p[0];
            mask = p[1];
            lim = p[2];
for (;;) { break; }
            ai->script += 3;
            do
                bit = 1 << (rand_lfsr() & 15);
            while ((bit & mask) == 0);
            ai->script_input = bit | lim;
            left = ai->script_wait = (unsigned int)num;
            break;
        }
        case 8: {
            unsigned short *p = ai->script;
            int a = p[0];
            int b = p[1];
            int c = p[2];
            int d = p[3];
            unsigned int skill = ai->skill;
            unsigned int extra;
            ai->unk_30 = a;
            ai->unk_32 = b;
            ai->script_level = c;
            ai->script_heights = d;
            ai->script += 4;
            extra = (260 - skill) >> 4;
            extra += extra >> 1;
            ai->pause_frames = ((290 - skill) * a >> 3) + (short)c * 11 + extra;
            goto next;
        }
        case 9: {
            unsigned short *p = ai->script;
            short chance = p[0];
            int luck;
            jump = p[1];
            luck = rand_lfsr() & 4095;
            ai->script += 2;
            if (!((unsigned short)chance >= (unsigned int)luck))
                goto next;
            luck = jump;
            if (luck >= 0x7000) {
                if (luck >= 0x7800) {
                    jump -= 0x7800;
                    ai_set_move_script(body, ai, g_ai_script_table[jump]);
                } else {
                    jump -= 0x7000;
                    ai_set_move_script(body, ai, ai->script_table[jump]);
                }
                goto start;
            }
            for (;;) { break; }
            ai->script += jump;
            for (;;) { break; }
            goto next;
            goto next;
        }
        case 10: {
            unsigned short *p = ai->script;
            jump = p[0];
            ai->script += 1;
            if (jump >= 0x7000) {
                if (jump >= 0x7800) {
                    jump -= 0x7800;
                    ai_set_move_script(body, ai, g_ai_script_table[jump]);
                } else {
                    jump -= 0x7000;
                    ai_set_move_script(body, ai, ai->script_table[jump]);
                }
                goto start;
            }
            if (0) jump = 0; /* SHC regalloc barrier */
for (;;) { break; }
            ai->script += jump;
            for (;;) { break; }
            goto next;
            goto next;
        }
        case 15: {
            Hit *hit = enemy->attack;
            ai->script_input = 0;
            left = hit->start_frame - enemy->next_frame - 2.0f;
            if ((int)left < 0)
                left = 0.0f;
            ai->script_wait = left;
            break;
        }
        case 16:
            cmdlist_setup_demo_scene(body, 1, 1);
            goto next;
        case 17: {
            short kind = *ai->script;
            ai->script += 1;
            if (ai->decision_cooldown <= 10)
                ai->decision_cooldown = kind;
            goto next;
        }
        default:
            debug_log_stub(g_ai_extended_command_error_msg, op);
            break;
        }
        } else {
            ai->script_input = op;
            left = ai->script_wait = (short)*ai->script++;
        }
    }
wait:
    if (left != 0.0f) {
        int mode;
        ai->script_wait = left - body->time_scale;
        mode = ai->script_input;
for (;;) { break; }
        body->buttons_held = mode;
        ai->hold_buttons = mode;
    }
}

/* Starts a move script and runs its first step. */
void ai_start_move_script(Body *body, Entry *ai, unsigned short *move)
{
    ai->last_move = -1;
    ai->script_start = move;
    ai->script = move + 6;
    ai->script_return = 0;
    ai->script_op = 0;
    ai->script_wait = 0.0f;
    ai->script_input = 0;
    ai->script_kind = 0xFFFF;
    ai->script_interruptible = 0;
    ai->mode = 0;
    if (ai->victory_delay > 0)
        ai->victory_delay = -9999;
    ai_run_move_script(body, ai);
}

/* Answers what the opponent does: starts a move, or sets the direction to hold and for how long. */
void ai_react_to_opponent(Body *body, Entry *ai, int force)
{
    int odds[4];
    Body *other, *enemy;
    int kind;

    *(Odds *)odds = g_ai_react_odds_by_level;
    enemy = body->opponent;
    ai->decision_source = 5;
    if (ai->special_stance) {
        ai->decision_cooldown = 2;
        ai->pause_frames = 0;
        ai_end_move_script(body, ai);
        kind = body->character;
        if (kind == 1 || kind == 17 || kind == 7) {
            ai_set_move_script(body, ai, g_ai_script_kamae_kai);
            return;
        }
    }
    if (!body->busy || body->crouching || force) {
        struct { Step list[17]; } work;
        Step *base = work.list;
        int reach;
        Step *step;

        *(Steps *)&work = g_ai_react_step_table;
        reach = ai->reach - ai->threat_distance / 4;
        if (body->attack_phase && body->early_end_frame - (int)body->next_frame > 10)
            return;
        kind = ai->character;
        if (kind == 1 || kind == 7 || kind == 17) {
            unsigned int stance = ai->move;
            if (stance >= 8 && stance <= 10 && ai->distance > ai->reach + 100) {
                ai_start_move_script(body, ai, g_ai_script_kamae_kai);
                return;
            }
        }
        if ((abs(ai->opponent_direction_signed) <= ai->skill) >= 130
            && (ai->guard_chance >= reach / 4 + 1000 || (rand_lfsr() & 4095) >= ai->guard_rate - reach / 4 + 1444))
            goto walk;
        reach = ai->distance - reach;
        if ((reach > -1000 && reach < 400) || rand_lfsr() > 25000) {
            Choice **row = (Choice **)g_ai_character_choice_tables[body->character], *choice = row[0];
            int again = 0;
            int n;
            reach = 1500;
            if (ai->skill < 160)
                n = ai_collect_quick_attacks(ai, choice, 0);
            else
                n = ai_collect_attacks(ai, choice, ai->distance, 7555, reach);
            if (0) again = 0; /* SHC regalloc barrier */
again:
            if (n) {
                    Choice *move;
                    n = rand_lfsr() % n;
                    move = g_ai_attack_candidates[n];
                    ai_start_move_script(body, ai, move->move);
                    ai->counters[7] = 0;
                    move->frame = g_match_fight_time + move->cooldown;
            } else if (!again) {
                again = 1;
                n = ai_collect_attacks_by_odds(ai, choice, ai->distance, 7555, reach, ai->skill, ai->guard_rate);
                goto again;
            }
            return;
        } else {
            int row = ai->personality;
            int yes = !((rand_lfsr() & 4095) >= odds[row]);
            if (ai->distance < ai->reach / 2 && yes) {
                if (rand_lfsr() > ai->opponent_direction * 8192)
                    goto fall;
            }
        }
walk:
        kind = body->move;
        if (kind && kind != 2) {
            if (body->busy)
                goto hold;
            ai->script_input = 0;
            ai->hold_buttons = 0;
            body->buttons_held = 0;
            ai->script = 0;
            ai->script_return = 0;
            ai->script_wait = 0.0f;
            return;
        }
        {
            int side = ai->opponent_direction;
            unsigned short *move;
            int i;
            if (abs(ai->opponent_direction_signed) <= 1)
                side = (rand_lfsr() % 3 - 1) & 7;
            step = &base[side];
            if (0) step = base; /* SHC regalloc barrier */
            if (!step->move) {
                int far = ai->reach + 400;
                int skill = ai->skill;
                far += far >> 1;
                if ((int)(g_fighter_distance * 1000.0f) < far && skill < 40) {
                    int held = enemy->buttons_held;
                    if ((held & 0x3000) && enemy->busy && (rand_lfsr() & 255) < skill) {
                        if (held & 0x1000) {
                            step = !(rand_lfsr() & 8) ? &work.list[11] : &work.list[12];
                        } else {
                            step = !(rand_lfsr() & 8) ? &work.list[8] : &work.list[9];
                        }
                    } else
                    {
                        step = (Step *)((char *)base + ((rand_lfsr() >> 5 & 7) + 8) * 8);
                    }
                } else
                    step = &base[10];
            }
            move = 0;
            i = 0;
            do {
                unsigned int need = step->need;
                unsigned int part = need & 15;
                if (part <= 5 && !ai->edge_probe[part]) {
                    part = need >> 8 & 15;
                    if (part > 5 || (part <= 5 && !ai->edge_probe[part])) {
                        need = need >> 16 & 15;
                        if (need > 5 || (need <= 5 && !ai->edge_probe[need])) {
                            move = step->move;
                            i = 3;
                        }
                    }
                    if (i != 3)
                        step = (Step *)((char *)base + ((rand_lfsr() >> 5 & 7) + 8) * 8);
                }
                i++;
            } while (i < 3);
            if (!move)
                move = g_ai_script_escape_back_run;
            ai_start_move_script(body, ai, move);
        }
    } else {
        int out, turn, skew, held, yes, block, limit, near80, flag;
        short *part;
hold:
        other = body->opponent;
        block = ai->block_buttons;
        turn = ai->turn_buttons;
        out = 0;
        part = ai->counters;
        if (!other->on_right)
            flag = 1024;
        else
            flag = 2048;
        if (ai->skill > 100
            || (rand_lfsr() + ai->opening_count) * 2 > (ai->react_threshold * 2 + (256 - ai->skill) * 256 + (4096 - ai->aggression) * 8) / 4)
            held = other->buttons_held;
        else if ((rand_lfsr() & 511) < ai->skill)
            held = other->buttons_held & 0xC00;
        else
            held = 0;
        {
            unsigned short *all = (unsigned short *)ai;
            int test = part[2];
            int value = (rand_lfsr() & g_ai_reaction_test_random_masks[test]) + part[3];
            int now = all[g_ai_reaction_test_fields[test]];
            if (0) test++; /* SHC regalloc barrier */
            if (test == 2)
                yes = value < now;
            else
                yes = value > now;
        }
        near80 = ai->distance;
        if (skew >= part[1] * 0 + 2800) ;
        limit = part[1] * 3000 / 4096;
        limit += limit / 4;
        if (yes && near80 < limit && !((block | 0x3000) & held)
            && ((ai->opponent_angle_abs & 2047) > part[0] || ai->guard_chance > ai->guard_chance_low)) {
            ai->script_kind = 0;
            ai->script = 0;
            ai->script_return = 0;
            ai->script_wait = 0.0f;
            return;
        }
        {
            short *mode = part + 4;
            if ((!(held & flag) && ai->distance >= ai->reach + 1000) || !other->busy)
                goto far;
near:
            {
                int right, step, mask, left, jump, back, ahead;
                unsigned int c, b, a, d;
                if (0) enemy = other; /* SHC regalloc barrier */
                if (!other->on_right) {
                    ahead = 0x1000;
                    back = 0x2000;
                    if (0) turn++; /* SHC regalloc barrier */
                    a = 5;
                    b = 4;
                    c = 2;
                    d = 1;
                } else {
                    ahead = 0x2000;
                    if (0) mask++; /* SHC regalloc barrier */
                    back = 0x1000;
                    a = 1;
                    b = 2;
                    c = 2;
                    if (0) left = mask; /* SHC regalloc barrier */
                    if (0) b = left;
                    d = 5;
                }
                mask = turn;
                if (0) held = yes; /* SHC regalloc barrier */
                if (0) c = limit;
                jump = ai->distance_speed > 10 && rand_lfsr() < 5000;
                step = mode[0];
                if (!(step & 3) || (!(step & 1) && g_fighter_distance < 5.0f) || ai->confidence < 3072)
                    mask = 0;
                left = ahead | mask;
                if (0) d = jump; /* SHC regalloc barrier */
                right = back | mask;
                    if (0) right++; /* SHC regalloc barrier */
                if (held & 0x1000) {
                    if (jump || ai->confidence < 2048 || ai->edge_probe[a] || ai->edge_probe[b])
                        out = left;
                    else if (!ai->edge_probe[d])
                        out = right;
                    else if (!ai->edge_probe[a])
                        out = left;
                    else {
                        int row = ai->personality;
                        yes = (rand_lfsr() & 4095) > odds[row];
                        if (ai->distance < ai->reach / 2 && yes) {
fall:
                            ai_set_move_script(body, ai, g_ai_script_escape_back_run);
                            ai->counters[7] = 14;
                            return;
                        }
                        out = (ai->hold_buttons & 0x3000) | mask;
                        if (!out)
                            out = 0x2000;
                    }
                } else if (held & 0x2000) {
                    if (0) c = held; /* SHC regalloc barrier */
                    if (jump || ai->confidence < 2048 || ai->edge_probe[d] || ai->edge_probe[c])
                        out = right;
                    else if (!ai->edge_probe[a])
                        out = left;
                    else if (!ai->edge_probe[d])
                        out = right;
                    else {
                        out = (ai->hold_buttons & 0x3000) | mask;
                        if (!out)
                            out = 0x2000;
                    }
                }
                goto done;
            }
far:
            if (!(mode[0] & 3) || (!(mode[0] & 3) && g_fighter_distance < 5.0f) || ai->confidence < 3072)
                goto near;
            out = (ai->hold_buttons & 0x3000) | turn;
            if (!out)
                out = 0x2000;
        }
done:
        ai->script_kind = 0;
        out &= 0x3FC0;
        if (out) {
            ai->hold_buttons = out;
            ai->script_input = out;
        }
        if (ai->script) {
            ai->script_wait = ai->distance / 2048 * 2 + 18;
            ai->hold_time = 0.0f;
        } else {
            ai->script_wait = 0.0f;
            ai->hold_time = ai->distance / 2048 * 2 + 18;
        }
    }
    if (!body->opponent->attack_phase && abs(ai->opponent_facing_signed) > 1) {
        ai->decision_cooldown = 2;
        ai->pause_frames = 0;
    }
}

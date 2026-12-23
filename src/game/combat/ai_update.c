/* @unit 8c09c620-8c0a1ba0 @fill NOP:00 -round=zero -speed */
#include "game/stage_task.h"

typedef struct {
    char pad_0[0x10];
    unsigned short attack_index;
} State;
typedef struct {
    char pad_0[6];
    signed char start_frame;
    char pad_7[0x17];
    unsigned short flags;
} Move;
typedef struct {
    unsigned short held, pressed, released, unk_6;
} Buttons;
typedef struct {
    float m[3][4];
    float x, y, z, w;
} Matrix;
typedef struct {
    Matrix root[2], body;
} Model;
typedef struct {
    Model *now, *last;
    char pad_8[17884 - 8];
} Pose;
typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    unsigned int chance, mask;
} Repeat;
typedef struct {
    Repeat entries[4];
} RepeatTable;

typedef struct Body {
    char pad_0[0x5c0c];
    int side;
    int unk_5C10, is_cpu;
    int practice_stance;
    char pad_5C1C[0xa8];
    int character;
    char pad_5CC8[0x1c];
    int on_right;
    char pad_5CE8[0x50];
    struct Body *opponent;
    char pad_5D3C[0x10];
    int blade_extended;
    char pad_5D50[0x1b38];
    int buttons_held;
    char pad_788C[0x4];
    int buttons_pressed;
    int buttons_released;
    char pad_7898[0x20];
    int input_locked;
    char pad_78BC[0x1e4];
    int early_end_frame;
    char pad_7AA4[0x4];
    float frame_step;
    char pad_7AAC[0x18];
    float next_frame;
    char pad_7AC8[0x108];
    State *move_head;
    char pad_7BD4[0x30];
    Move *attack;
    char pad_7C08[0x34];
    int move;
    char pad_7C40[4];
    int requested_move;
    char pad_7C48[0xC];
    int busy;
    int reaction;
    char pad_7C5C[0x8];
    int crouching;
    int down;
    int airborne;
    char pad_7C70[0x10];
    int guarding;
    char pad_7C84[0xc];
    int attack_phase;
    char pad_7C94[0xc];
    int unk_7CA0;
    char pad_7CA4[0xb0];
    float life;
    char pad_7D58[0x94];
    int attack_kind;
    char pad_7DF0[0xa8];
    int ringout_state;
    char pad_7E9C[0x1e0];
    unsigned char move_uses[1];
    char pad_807D[0x63b];
    float time_scale;
    char pad_86BC[0x20];
} Body;

typedef struct Work {
    short side;
    char pad_2[0x2];
    unsigned short personality;
    char pad_6[0x2];
    unsigned short base_skill;
    unsigned short base_react_threshold;
    unsigned short base_guard_threshold;
    unsigned short mode;
    short registers[8];
    short counters[1];
    char pad_22[0x12];
    unsigned short script_level;
    unsigned short script_heights;
    unsigned short move;
    short special_stance;
    short life;
    short opponent_life;
    short clock_seconds;
    short character;
    unsigned short threat_flags;
    short guard_chosen;
    char pad_48[0x6];
    unsigned short opponent_direction;
    short opponent_direction_signed;
    char pad_52[0x8];
    unsigned short attack_result;
    unsigned short opponent_attack_result;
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
    unsigned char edge_probe[6];
    char pad_88[0xe];
    short last_move;
    unsigned short last_move_time;
    short base_aggression;
    short base_guard_rate;
    short won_easily;
    char pad_A0[0x2];
    unsigned short input_delay;
    char pad_A4[0x2];
    short decision_source;
    char pad_A8[0xc];
    int script;
    char pad_B8[0x4];
    int script_input;
    short turn_buttons;
    short block_buttons;
    char pad_C4[0x8];
    unsigned short script_kind;
    short script_interruptible;
    unsigned short opening_count, skill_bonus;
    unsigned short base_guard_chance_low, base_guard_chance_high, base_input_delay;
    short threat_phase;
    unsigned short frames_since_threat;
    unsigned short last_distance;
    short decision_cooldown;
    unsigned short base_range_margin;
    short victory_delay;
    char pad_E6[0x2];
    int script_op;
    Move *last_attack;
    int last_reaction;
    int last_held;
    int hold_buttons;
    float hold_time;
    Buttons input_queue[20];
    short opponent_joints[40];
    char pad_1F0[0xe8];
    float speed_x;
    float speed_y;
    float speed_z;
    char pad_2E4[4];
    unsigned short burst_count;
    short dummy_timer, burst_slide, demo_wait;
    void (*draw_burst_counter)(void);
    char pad_2F4[8];
} Work;

extern Work g_ai_work[];
typedef struct { char pad_0[468]; Model *pose, *last_pose; char pad_1DC[17884 - 476]; } Actor;
extern Actor g_fighter_models[];
extern Pose g_fighter_model_bones[];
extern RepeatTable g_ai_idle_params_by_level;
extern float g_fighter_distance;
extern short g_match_clock_seconds;
extern int g_system_demo_kind, g_system_mode_time;
extern struct { int v; } g_match_fight_time;
extern unsigned short *g_ai_win_script_table[];
typedef struct { unsigned short *a[12]; } CodeTable;
typedef struct { unsigned short *a[3]; } CodeTriple;
typedef struct { float x, y; unsigned int colour, shadow; } Label;
typedef struct { Label a[16]; } LabelTable;
typedef union { unsigned char c[12]; int align[3]; } Letters;
typedef struct { float x, y, width, height, z; } Band;
typedef union { unsigned int value; struct { unsigned char blue, green, red, alpha; } c; } Colour;
typedef struct { int pad; char glyph[4]; unsigned int colour[4], shadow[4]; } ButtonNames;

extern CodeTable g_practice_dummy_attack_scripts;
extern CodeTriple g_practice_dummy_random_scripts;
extern LabelTable g_cmdlist_demo_button_layout;
extern Letters g_cmdlist_demo_button_glyphs;
extern Band g_cmdlist_demo_panel_box, g_cmdlist_demo_panel_box_wide;
extern ButtonNames g_cmdlist_button_glyphs;
extern char g_cmdlist_demo_button_name_fmt[], g_text_alpha_mode, *g_cmdlist_button_names[];
extern int g_match_rule, g_battle_mode_work, g_command_button_display;
extern int g_box_round_all_corners[];
extern unsigned int g_cmdlist_demo_band_colors[];
extern short g_cmdlist_player_side;
extern float g_text_depth, g_text_scale_x, g_text_scale_y;
extern unsigned short g_ai_script_kamae_kai[], g_ai_script_practice_run_back_b[], g_ai_script_practice_run_back_a[], g_ai_script_practice_run_t[], g_ai_script_practice_a[], g_ai_script_practice_b[],
    g_ai_script_practice_k[], g_ai_script_practice_tsuki[], g_ai_script_a_nage[], g_ai_script_b_nage[], g_ai_script_impact_up[], g_ai_script_impact_down[], g_ai_script_inashi_up[],
    g_ai_script_inashi_down[], g_ai_script_practice_wb[], g_ai_script_run_guard_forward[];
extern int cmdlist_is_demo_playing(void);
extern void fighter_force_move(Body *body, int pose);
extern float rand_lfsr_unit(void);
extern float math_sin_turns(float angle);
extern int sprintf(char *text, char *format, ...);
extern void text_printf(char *format, ...);
extern float text_draw_char(float x, float y, float z, float sx, float sy, char ch, unsigned color, unsigned back);
extern void menu_draw_gradient_box(Band *band, float radius, unsigned int *colours, int *corners);
extern unsigned short g_ai_script_baka_end[], g_ai_script_yoshimitsu_back_run[], g_ai_script_escape_back_run[], g_ai_script_guard_back_run[], g_ai_script_nage_nuke[],
    g_ai_script_sit_down[], g_ai_script_run_temae_yoke[], g_ai_script_run_oku_yoke[];
typedef int Rand(void);
extern volatile Rand rand;
extern int rand_lfsr(void);
extern unsigned int syTmrGenGetCount(void);
extern int abs(int value);
extern int ai_probe_ground_around(Body *body, Work *ai);
extern int ai_calc_guard_chance(Body *body, Work *ai);
extern void ai_end_move_script(Body *body, Work *ai);
extern void ai_clear_input_history(Work *ai);
extern void ai_set_move_script(Body *body, Work *ai, unsigned short *code);
typedef void Runner(Body *body, Work *ai, unsigned short *code);
extern volatile Runner ai_start_move_script;
extern void ai_run_move_script(Body *body, Work *ai);
extern void ai_think_punish(Body *body, Work *ai);
extern int ai_think_movement(Body *body, Work *ai);
extern int ai_get_aggression(Work *ai);
extern int ai_think_attack(Body *body, Work *ai);
extern int ai_think_defense(Body *body, Work *ai);

extern union { unsigned int all; unsigned short low; } g_cmdlist_demo_state;
extern int g_system_pause_player, g_system_tick, g_system_vblank_parity, g_match_scene, g_system_paused;
extern Body g_fighters[];
extern char g_practice_burst_counter_fmt[];
extern int mission_targets_one_side(Body *body);
extern void text_reset(void);
extern void text_printf_centered(float x, float y, char *format, ...);
extern void cmdlist_update_demo_player(Body *body);
void ai_update_practice_dummy(Body *body);

/* Adjusts the computer player's habits to how the round is going */
void ai_adapt_habits(Body *body, Work *mind)
{
    Body *other = body->opponent;
    int power = mind->confidence;
    int near, far, gap;
    int guard, fight;
    int guard_base, fight_base, guard_limit, fight_limit;
    int state;
    int level;
    int open;
    int half_guard, half_fight, eighth;
    int count, mask, value, step;

    near = body->life * 4096.0f;
    far = other->life * 4096.0f;
    gap = near - far;
    gap >>= 12;
    guard = mind->guard_rate;
    guard_base = mind->base_guard_rate;
    guard_limit = guard_base + (guard_base >> 2);
    if (0)                          /* disabled; it still decides registers, as below */
        far = 0;
    fight = mind->aggression;
    fight_base = mind->base_aggression;
    fight_limit = fight_base + (fight_base >> 2);
    state = body->reaction;
    level = mind->skill_bonus;
    open = 0;
    fight_limit += fight_limit >> 3;
    guard_limit += guard_limit >> 3;
    if (guard_limit > 1450)
        guard_limit = 1450;
    if (near > 4096)                /* tested, but nothing is done */
        ;
    if (far > 4096)
        ;
    if (gap > 24) {
        if (power < 4096)
            power += 7;
    } else if (gap < -48 && power > 2048) {
        power -= 3;
    }
    if (mind->attack_result & 4)
        level += g_system_tick & 1;
    if ((mind->attack_result & 28) || state == 1 || state == -1) {
        switch (mind->personality) {
        case 2:
            if (power > 0)
                power -= 3;
            if (mind->base_guard_threshold < 8000)
                mind->base_guard_threshold++;
            if (mind->base_react_threshold > 20)
                mind->base_react_threshold -= 9;
            if (guard < guard_limit)
                guard += 3;
            break;
        case 1:
            if (power > 0)
                power -= 3;
            if (mind->base_guard_threshold > 20)
                mind->base_guard_threshold -= 9;
            if (mind->base_react_threshold < 8000)
                mind->base_react_threshold += (rand_lfsr() & 15) - 7;
            if (fight < fight_limit)
                fight += 3;
            if (guard > guard_base - guard / 4)
                guard--;
            break;
        case 0:
            if (power < 5000)
                power += 9;
            if (mind->base_guard_threshold < 8000)
                mind->base_guard_threshold += 7;
            else
                mind->base_guard_threshold += (rand_lfsr() & 15) - 10;
            if (mind->base_react_threshold > 40)
                mind->base_react_threshold -= 13;
            if (guard < guard_limit)
                guard += 3;
            if (fight < fight_limit)
                fight += 3;
            break;
        case 3:
            if ((rand_lfsr() & 7) == 0 && power > 0) {
                power -= 5;
                mind->base_guard_threshold += (rand_lfsr() & 63) - 37;
                if (mind->base_react_threshold > 70)
                    mind->base_react_threshold += (rand_lfsr() & 63) - 37;
            }
            if (rand_lfsr() & 3) {
                if (guard < guard_limit)
                    guard += 3;
            } else {
                if (fight < fight_limit)
                    fight += 3;
            }
            break;
        }
    }
    if (body->reaction && power > 0)
        power -= 2;
    if (other->reaction && power < 5000)
        power += 23;
    if (other->down && power < 5000)
        power += 11;
    half_fight = (fight_base + fight) / 2;
    half_guard = (guard_base + guard) / 2;
    eighth = level / 8;
    if (other->input_locked == 0 || body->reaction || (g_match_scene == 22 && g_match_fight_time.v > 3)) {
        if (other->reaction) {
            fight = half_fight;
            guard = half_guard;
            level -= eighth;
        }
    } else {
        count = mind->opening_count;
        if (0) /* SHC regalloc barrier */
            eighth++;
        if (other->reaction) {
        half:
            fight = half_fight;
            guard = half_guard;
            level -= eighth;
        } else if (mind->distance > mind->opponent_reach + 800) {
            if (other->on_right == 0) {
                if (other->buttons_held & 0x800)
                    open = 1;
                mask = 0x400;
            } else {
                if (other->buttons_held & 0x400)
                    open = 1;
                mask = 0x800;
            }
            if (body->busy == 0 || (mind->script && (mind->script_input & 0x400))) {
                if (mind->distance > mind->reach + 1000 && other->move <= 1 && mind->distance_speed > -4)
                    open = 1;
                if (open)
                    mind->opening_count = count + 1;
                else if (mind->distance < mind->reach && (mask & other->buttons_held))
                    goto half;
            }
        }
        if ((open || mind->distance_speed > 8) && mind->distance > mind->opponent_reach && mind->distance > mind->reach - 300) {
            if (open && fight < 4096) {
                if (mind->skill < 160)
                    level += rand_lfsr() & 1;
                fight++;
            }
            if (g_system_tick & 1) {
                if (fight < 4096)
                    fight += 2;
            } else {
                if (guard < 1000)
                    guard++;
                else if (guard > 2000)
                    guard--;
            }
            value = mind->base_react_threshold - count * 19;
            if (value < 100)
                value = 100;
            mind->react_threshold = value;
            count /= 8;
            if (count > 32)
                count = 32;
            if (open && g_system_vblank_parity)
                level += count / 16;
            if (level > mind->skill)
                level = mind->skill;
            mind->range_margin = mind->base_range_margin - level;
            if (mind->range_margin < 777)
                mind->range_margin = 777;
        }
    }
    if (mission_targets_one_side(body)) {
        if (level < 100)
            level += 16;
        else
            level += 8;
    } else if (level > 32) {
        level -= 8;
    }
    mind->skill_bonus = level;
    if ((rand_lfsr() & 63) < mind->skill && mind->threat_phase != 0) {
        int top = 4000, peak = 5000;

        step = mind->opponent_move_uses;
        value = mind->guard_threshold;
        value -= step * 1024;
        if (value < 0)
            value = 5;
        mind->guard_threshold = value;
        value = mind->react_threshold;
        value -= step * 512;
        if (value < 0)
            value = 5;
        mind->react_threshold = value;
        fight += step * 32;
        if (body->busy || mind->distance > mind->reach) {
            if (guard > 1234)
                guard = 1234;
            else if (guard < 2345)
                guard += step * 4;
        } else {
            if (guard < 2345)
                guard += step * 4;
        }
        level += step * 2;
        step -= (mind->base_skill < 60) + 2;
        if (step < 0)
            step = 0;
        else if (step > 7)
            step = 7;
        mind->guard_chance_low = mind->base_guard_chance_low + (top - mind->base_guard_chance_low) * step / 7;
        mind->guard_chance_high = mind->base_guard_chance_high + (peak - mind->base_guard_chance_high) * step / 7;
        if (step > 0 && mind->impact_rate < 1638)
            mind->impact_rate += step;
        if (open || step > 1) {
            value = mind->base_input_delay - level / 256;
            if (value < 0)
                value = 0;
            mind->input_delay = value;
        }
        if (mind->base_range_margin > 777)
            mind->range_margin = mind->base_range_margin - (mind->base_range_margin - 777) * step / 7;
    }
    {
        int most = 40000;

        if (mind->base_react_threshold > most)
            mind->base_react_threshold = 10;
        if (mind->base_guard_threshold > most)
            mind->base_guard_threshold = 10;
    }
    value = mind->base_skill * (4 << (g_match_rule == 8));
    if (level > value)
        level = value;
    mind->skill = mind->base_skill + level;
    mind->confidence = power;
    mind->last_attack = body->attack;
    if (guard > 4000)
        guard = 4000;
    else if (guard < 0)
        guard = 0;
    if (fight > 4000)
        fight = 4000;
    else if (fight < 0)
        guard = 0;                  /* sic */
    mind->guard_rate = guard;
    mind->aggression = fight;
}

void ai_update_cpu(Body *body) {
    Body *other = body->opponent;
    int held = body->buttons_held;
    int pressed = body->buttons_pressed;
    int released = body->buttons_released;
    int side = body->side;
    Work *ai = &g_ai_work[side];
    int unused_40 = 0;
    int unused_44 = 0;
    int other_held = other->buttons_held;
    int unused_52 = 0;
    int roll;

    ai->decision_source = 6;
    ai->move = body->move;
    if (ai->character == 1 || ai->character == 7 || ai->character == 17) {
        unsigned int move = ai->move;
        if (move >= 8 && move <= 10)
            ai->special_stance = move;
        else if (move < 8)
            ai->special_stance = 0;
    } else if (ai->character == 11) {
        ai->special_stance = body->blade_extended;
    } else {
        ai->special_stance = 0;
    }
    body->buttons_held = body->buttons_pressed = 0;
    ai->opponent_move_uses = other->move_uses[other->move];
    if (other->attack_phase > 0) {
        ai->threat_phase = other->attack_phase;
        ai->frames_since_threat = 0;
    } else {
        int left = other->attack_phase;
        int count = ++ai->frames_since_threat;
        if (left == 0 || count >= 8)
            ai->threat_phase = 0;
        else
            ai->threat_phase = left;
    }
    if (ai->threat_phase) {
        Move *move = other->attack;
        int kind;
        ai->threat_flags = kind = move->flags & 0xFF;
        if ((kind & 7) == 4)
            ai->threat_flags |= 11;
    } else {
        ai->threat_flags = 0;
    }
    {
        Matrix *from = &g_fighter_model_bones[side].now->body;
        Matrix *to = &g_fighter_model_bones[side].last->body;
        ai->speed_x = ai->speed_x * 0.35f + (from->x - to->x) * 0.68f;
        ai->speed_y = ai->speed_y * 0.35f + (from->y - to->y) * 0.68f;
        ai->speed_z = ai->speed_z * 0.35f + (from->z - to->z) * 0.68f;
    }
    {
        int last, flags;
        int theirs = other->reaction;
        int mine = body->reaction;

        last = ai->attack_result;
        flags = body->attack_phase ? 1 : 0;
        if (last != 0 || flags != 0)
            flags |= (mine != 0 && mine != 2 ? 4 : 0) | (theirs != 0 ? 2 : 0) | (mine == 2 ? 8 : 0);
        if ((last & 1) && flags == 0 && theirs == 0) {
            if (mine == 0) {
                if (body->guarding)
                    flags |= 32;
                else
                    flags |= 16;
            } else {
                flags |= 4;
            }
        }
        ai->attack_result = flags;
        last = ai->opponent_attack_result;
        flags = ai->threat_phase ? 1 : 0;
        if (last != 0 || flags != 0)
            flags |= (theirs != 0 && theirs != 2 ? 4 : 0) | (mine != 0 ? 2 : 0) | (theirs == 2 ? 8 : 0);
        if ((last & 1) && flags == 0 && mine == 0) {
            if (theirs == 0) {
                if (other->guarding)
                    flags |= 32;
                else
                    flags |= 16;
            } else {
                flags |= 4;
            }
        }
        ai->opponent_attack_result = flags;
    }
    ai->distance = g_fighter_distance * 1000.0f;
    roll = rand_lfsr();
    if ((roll ^ 0xFFFF) > ai->react_threshold - 12345)
        roll = ai_probe_ground_around(body, ai);
    if ((ai->skill < 150 && ai->guard_chance > 1234 && ai->threat_phase == 0) || ai->skill > 150 ||
        (rand_lfsr() & 511) < ai->skill + ai->peak_guard_chance / 512) {
        ai->guard_chance = ai_calc_guard_chance(body, ai);
    } else {
        if (roll == 0 && ai->script == 0 && body->down && rand_lfsr() + 3000 < ai->react_threshold) {
            ai->hold_buttons = 0;
            if (ai->pause_frames <= 0)
                ai->pause_frames = 2;
        }
        if (ai->skill < 40 && body->attack_phase && other->reaction) {
            int extra = ((rand_lfsr() & 63) - ai->skill) / 4;
            ai->pause_frames += extra + 3;
        }
    }
    if (other->move_head->attack_index == 0xFFFF && ai->threat_phase == 0)
        ai->peak_guard_chance = 0;
    else if (ai->peak_guard_chance < ai->guard_chance)
        ai->peak_guard_chance = ai->guard_chance;
    ai->life = body->life;
    ai->opponent_life = other->life;
    ai->clock_seconds = g_match_clock_seconds;
    ai_adapt_habits(body, ai);
    if (ai->last_reaction == 0 && body->reaction && body->airborne) {
        ai_end_move_script(body, ai);
        ai->hold_buttons = 0;
        ai->hold_time = 0.0f;
        ai_clear_input_history(ai);
    }
    ai->turn_buttons = 1024;
    ai->block_buttons = 2048;
    if (ai->side && g_system_demo_kind && g_system_mode_time > 780) {
        if (ai->base_guard_rate > 205)
            ai->base_guard_rate--;
        if (ai->base_aggression > 205)
            ai->base_aggression--;
        ai->guard_rate = ai->base_guard_rate;
        ai->aggression = ai->base_aggression;
        ai->opening_count = 0;
        ai->skill_bonus = 0;
    }
    if (other->ringout_state >= 2 || ai->opponent_life <= 0) {
        if (ai->opponent_life <= 0 && ai->life > 70)
            ai->won_easily = 0;
        if (!ai->victory_delay) {
            ai->victory_delay = rand() - 10384;
            if (other->ringout_state >= 2)
                ai->victory_delay = -9999;
            ai->skill = ai->base_skill = 555;
            ai->guard_rate = ai->base_guard_rate = 4095;
            ai->aggression = ai->base_aggression = 4095;
            ai->react_threshold = ai->base_react_threshold = 5;
        }
        if (ai->victory_delay <= 0 && ai->victory_delay != -9999 && ai->script == 0 && ai->edge_probe[0] == 0) {
            unsigned short *code = g_ai_win_script_table[body->character];
            if (code != 0) {
                if ((other->down != 0 && !(other->life > 0.0f)) || other->ringout_state >= 2) {
                    if (body->move == 0) {
                        ai_clear_input_history(ai);
                        ai_set_move_script(body, ai, code);
                    } else {
                        body->buttons_held = 64;
                    }
                }
            }
        } else if (ai->edge_probe[0]) {
            body->buttons_held |= 2048;
        }
    }
    if (ai->opponent_life <= 0 && ai->life > 100)
        ai->won_easily = 1;
    {
        int unused_60, unused_64;
        unsigned int low, high, skill, power, calm, peak, reach;
        int state;

        state = body->reaction;
        low = ai->guard_chance_low;
        high = ai->guard_chance_high;
        power = ai->guard_chance;
        skill = ai->guard_threshold;
        peak = ai->peak_guard_chance;
        calm = ai->skill;
        reach = ai->opponent_move_uses;
        if (ai->decision_cooldown > 0)
            ai->decision_cooldown--;
        else
            ai->decision_cooldown = 0;
        if (ai->hold_time > 0.0f) {
            int theirs = other->reaction;
            if (theirs == 2 || theirs == 4 || theirs == 3)
                if ((rand_lfsr() & 4095) < ai->aggression)
                    ai->hold_time -= body->time_scale * 2.0f;
            ai->hold_time -= body->time_scale;
        } else if (ai->hold_time < 0.0f) {
            ai->hold_time = 0.0f;
        }
        if (ai->pause_frames > 0) {
            if (other->reaction == 0) {
                int distance = ai->distance;
                ai->pause_frames -= (distance < ai->opponent_reach + 555) + (abs(ai->opponent_direction_signed) > 1) + 1;
            } else
                ai->pause_frames -= 3;
        } else {
            ai->pause_frames = 0;
        }
        {
            int time = g_match_fight_time.v;
            int move = body->move;

            time = (unsigned short)time;
            if (ai->last_move != move) {
                ai->last_move = move;
                ai->last_move_time = time;
            } else {
                time -= ai->last_move_time;
                if (time >= (int)(body->frame_step * 70.0f)) {
                    ai->last_move_time = g_match_fight_time.v;
                    ai->last_move = -1;
                    ai->decision_source = 4;
                    ai->hold_time = 0.0f;
                    ai->pause_frames = 0;
                    ai_set_move_script(body, ai, g_ai_script_baka_end);
                }
            }
        }
        if (calm + reach > 40 && (rand_lfsr() & 511) < reach * 16 + calm) {
            if (other->character == 15) {
                if (other->airborne && ai->distance_speed < 0 && ai->distance < 2900) {
                    if (ai->distance < 1600) {
                        if (0) /* SHC regalloc barrier */
                            ;
                        goto attack;
                    }
                    if (power > 28000) {
                        if (0) /* SHC regalloc barrier */
                            ;
                        goto attack;
                    }
                    if (ai->script == 0) {
                        if (ai->victory_delay == 0)
                            ai_start_move_script(body, ai, g_ai_script_yoshimitsu_back_run);
                        goto defend;
                    }
                }
            }
            if (power < 23456)
                if (ai->distance < ai->opponent_reach + 500) {
                    int height = other->move_head->attack_index;
                    int grounded = 0;

                    if (height != 0xFFFF && height < 0xC000) {
                        grounded = 1;
                    }

                    if (grounded == 0 && ai->script == 0 && body->reaction == 2 && body->crouching == 0 &&
                        body->airborne == 0) {
                        if (other->character == 15 && other->airborne)
                            ai_start_move_script(body, ai, g_ai_script_escape_back_run);
                        else
                            ai_start_move_script(body, ai, g_ai_script_guard_back_run);
                        if (0) /* SHC regalloc barrier */
                            ;
                        goto defend;
                    }
                    if (ai->threat_phase != 0 && (ai->threat_flags & 3) == 1 && (other->attack_kind & 19) != 0 &&
                        (rand_lfsr() & 15) + abs(ai->opponent_direction_signed) / 2 < (calm >> 4) + reach) {
                        if (body->crouching == 0 && body->airborne == 0 && body->busy == 0) {
                            if (ai->distance < ai->opponent_reach + 400 && body->move <= 2) {
                                if (ai->threat_flags & 128) {
                                    if (calm > 400 || rand_lfsr() > ai->react_threshold + 1111) {
                                        unsigned short *code = g_ai_script_nage_nuke;
                                        ai_set_move_script(body, ai, code);
                                    }
                                } else if ((int)other->next_frame < other->attack->start_frame + 3) {
                                    ai_set_move_script(body, ai, g_ai_script_sit_down);
                                } else {
                                    ai->hold_buttons = 64;
                                    body->buttons_held |= 64;
                                    goto strike;
                                }
                            }
                        } else if (body->crouching != 0) {
                            ai->hold_buttons = 4096;
                            body->buttons_held |= 4096;
                        strike:
                            if (ai->threat_phase > 0) {
                                if (ai->script == 0)
                                    goto attack;
                                if (0) /* SHC regalloc barrier */
                                    ;
                                if (ai->script_kind > 2)
                                    goto attack;
                            }
                        }
                    }
                }
        }
        if (body->guarding != 0) {
            if (!ai->guard_chosen) {
                low = low - (low >> 2);
                high -= high >> 2;
                skill -= skill >> 2;
                if (other->reaction == 2 && reach > 2) {
                    if ((ai->distance > ai->opponent_reach - 300 || (other->attack_kind & 3) == 0))
                        ai->mode = 1;
                }
            }
        }
        if (!ai->pause_frames && !ai->hold_time && body->reaction == 0) {
            if ((rand_lfsr() & 63) < ai->skill && ai->guard_chosen != 0 && ai->mode == 1 && ai->script != 0 &&
                ai->script_kind >= 4 && ((ai->script_heights & 1536) == 0 || ai->distance > ai->reach - 500))
                goto engage;
            if (!ai->opponent_direction_signed && !ai->script && ai->threat_phase != 0 && (other->attack_kind & 3) == 0 &&
                ai->distance < ai->opponent_reach + 500) {
            engage:
                if (power > low && power < high) {
                    if (calm > 65 || (calm > 40 && (rand_lfsr() & 127) < calm)) {
                        ai->mode = 1;
                        goto attack;
                    }
                } else if (reach > 16 - (calm >> 3)) {
                    int choice = (ai->edge_probe[1] || ai->edge_probe[2]) + (ai->edge_probe[4] || ai->edge_probe[5]) * 2;

                    if (choice == 0)
                        choice = (rand_lfsr() & 1) + 1;
                    if (ai->move)
                        choice = 3;
                    switch (choice) {
                    case 1:
                        if (other->on_right)
                            ai_set_move_script(body, ai, g_ai_script_run_temae_yoke);
                        else
                            ai_set_move_script(body, ai, g_ai_script_run_oku_yoke);
                        break;
                    case 2:
                        if (other->on_right)
                            ai_set_move_script(body, ai, g_ai_script_run_oku_yoke);
                        else
                            ai_set_move_script(body, ai, g_ai_script_run_temae_yoke);
                        break;
                    case 3:
                        goto attack;
                    }
                }
            }
        }
        if ((ai->script == 0 || ai->script_interruptible != 0) &&
            (state == 1 || state == -1 ||
             (ai->decision_cooldown == 0 && (ai->threat_flags & 128) == 0 &&
              (peak > 20000 || (peak > high && (rand_lfsr() & 4095) < (reach << 8) + skill))))) {
            if (ai->pause_frames > 0)
                goto attack;
            if (body->guarding) {
                if (ai->guard_chosen == 0)
                    goto attack;
                if (0) /* SHC regalloc barrier */
                    if (ai->side)
                        ;
                if (rand_lfsr() + 4096 > skill)
                    goto defend;
                goto attack;
            } else {
                while (0) /* SHC regalloc barrier */
                    ;
                if (other->unk_7CA0 == 0 && rand_lfsr() >= ai->react_threshold - 1234)
                    goto attack;
                goto idle;
            }
        }
    defend:
        if (ai->script != 0) {
            {
                unsigned int phase = ai->script_kind;
                unsigned int mean = (ai->guard_chance + peak) >> 1;

                if (!ai->decision_cooldown && phase > 2 && phase != 6 && phase != 3 && (phase < 4 || ai->script_level >= 2) &&
                    other->unk_7CA0 == 0 && mean >= low && ((rand_lfsr() / 2) & 32767) + mean >= skill - high + mean)
                    goto attack;
            }
        follow:
            ai_run_move_script(body, ai);
            if (ai->script == 0) {
                if (ai->script_kind < 4) {

                    ai->hold_buttons = ai->script_input;

                    body->buttons_held = ai->hold_buttons;

                    if ((rand_lfsr() & 63) < calm)
                        ai->mode = 2;
                }
                goto idle;
            }
            if (0) /* SHC regalloc barrier */
                ;
            if (ai->script_kind == 0 && body->busy)
                ai_think_punish(body, ai);
            if (ai->script_op == 0xC00C && ai->counters[0] > 0)
                goto repeat;
            if (ai->script == 0)
                goto idle;
            if (0) /* SHC regalloc barrier */
                ;
            goto finish;
        } else {
            unsigned int mean = (ai->guard_chance * 3 + peak) >> 2;

            if (!ai->decision_cooldown && body->guarding) {
                if (ai->pause_frames > 0) {
                    if (0) /* SHC regalloc barrier */
                        ;
                    goto attack;
                }
                if (mean > low)
                    goto attack;
            }
            if ((ai->hold_time <= 0.0f || mean >= high) && other->unk_7CA0 == 0 && mean >= low &&
                ((rand_lfsr() / 2) & 32767) + mean >= skill)
                goto press;
        }
    idle:
        if (ai->script_kind == 2)
            body->buttons_held |= ai->hold_buttons;
        if (ai->hold_time > 0.0f) {
            if ((ai->hold_buttons & 64) && ai->guard_chosen != 0) {
                if (0) /* SHC regalloc barrier */
                    if (ai->side)
                        ;
                if (rand_lfsr() + 4096 > skill) {
                    ai->hold_time = 0.0f;
                    ai->hold_buttons = 0;
                    goto choose;
                }
            } else {
                ai->hold_time -= body->time_scale;
                body->buttons_held = ai->hold_buttons;
                goto finish;
            }
        }
        if (ai->script_op == 0xC00C && ai->counters[0] > 0) {
        again:
            if (ai->distance > ai->opponent_reach + 1000) {
                ai->counters[0] = 0;
                ai->hold_time = 0.0f;
                ai->hold_buttons = 0;
                goto choose;
            }
        repeat:
            if (ai_think_movement(body, ai) != 0)
                goto choose;
            if (ai->script != 0)
                goto finish;
            if (0) /* SHC regalloc barrier */
                ;
            ai->counters[0]--;
            goto finish;
        }
        {
            int unused_100;
            int chance = ai_get_aggression(ai);

            if (body->down && ai->skill < 120)
                chance += chance >> 1;
            if (ai->pause_frames > 0) {
                if (0) /* SHC regalloc barrier */
                    ;
                goto finish;
            }
            if (body->attack_phase && body->early_end_frame - (int)body->next_frame >= 10 && body->move != 439)
                goto finish;
            while (0) /* SHC regalloc barrier */
                ;
            if ((rand_lfsr() & 4095) < chance || (syTmrGenGetCount() & 8191) == 151) {
                RepeatTable table;
                Repeat *repeat;

                table = g_ai_idle_params_by_level;

                repeat = &table.entries[ai->personality];
                if (0) /* SHC regalloc barrier */
                    ;
                while (0)
                    side = 0;
                if (calm < 400 && !ai->threat_phase && ai->distance < ai->reach && (syTmrGenGetCount() & 1023) >= repeat->chance) {
                    ai->hold_time = 0.0f;
                    ai->pause_frames = 0;
                    ai_set_move_script(body, ai, g_ai_script_baka_end);
                    ai->counters[0] = (syTmrGenGetCount() & repeat->mask) + 5;
                    goto again;
                }
            } else {
                goto finish;
            }
        }
    choose:
        switch (ai_think_attack(body, ai)) {
        case 2:
            if (ai->decision_cooldown == 0)
                goto start;
            goto begin;
        case 1:
            goto begin;
        default:
            goto finish;
        }
    press:
        if (ai->decision_cooldown) {
            if (ai->pause_frames > 0) {
                if (0) /* SHC regalloc barrier */
                    ;
                goto finish;
            }
            if (ai->hold_time <= 0.0f)
                goto idle;
            goto finish;
        }
    attack:
        if (0) /* SHC regalloc barrier */
            ;
        if (ai->script != 0) {
            int unused_100;
            unsigned int phase = ai->script_kind;

            if (phase <= 2 || phase == 3)
                goto follow;
            ai_end_move_script(body, ai);
        }
        if (body->guarding) {
            ai->pause_frames--;
        } else {
            ai->pause_frames = 0;
            ai->decision_cooldown = 0;
        }
    start:
        switch (ai_think_defense(body, ai)) {
        case 1:
        begin:
            ai->counters[0] = 6;
            ai->script = 0;
            ai->hold_time = 0.0f;
            ai->pause_frames = 0;
            ai_think_movement(body, ai);
            break;
        case 3:
            ai_run_move_script(body, ai);
            if (ai->script != 0)
                break;
            if (0) /* SHC regalloc barrier */
                ;
            ai->hold_buttons = ai->script_input;
        case 2:
            ai_think_attack(body, ai);
            break;
        }
    finish : {
        unsigned int changed = ai->last_held;
        unsigned int now = body->buttons_held;
        unsigned int down, up;
        Buttons *slot;

        prefetch(ai->input_queue);
        changed ^= now;
        down = changed & now;
        up = changed & ~now;
        slot = &ai->input_queue[ai->input_delay];
        slot->held = now;
        slot->pressed = down;
        slot->released = up;
        ai->last_held = now;
    }
        {
            Buttons *slot = ai->input_queue;

            body->buttons_held = slot->held;
            body->buttons_pressed = slot->pressed;
            body->buttons_released = slot->released;
        }
    }
    {
        int i;
        for (i = 0; i < ai->input_delay; i++)
            ai->input_queue[i] = ai->input_queue[i + 1];
    }
    {
        int i, unused_64, unused_68;
        Matrix *part = (Matrix *)g_fighter_model_bones[other->side].now;
        short *out = ai->opponent_joints;

        for (i = 0; i <= 19; i++) {
            out[0] = part->x * 1000.0f;
            out[1] = part->z * 1000.0f;
            part++;
            out += 2;
        }
    }
    {
        int before = ai->last_distance;
        int now = g_fighter_distance * 1000.0f;
        int speed = ai->distance_speed;

        ai->last_distance = now;
        ai->distance_speed = ((now - before) >> 3) - (speed >> 3) + speed;
    }
    ai->last_reaction = body->reaction;
    {
        int value, i;

        for (i = 6; i <= 7; i++) {
            value = ai->registers[i];
            if (value != 0) {
                if (value < 0)
                    value++;
                else if (value > 0)
                    value--;
                ai->registers[i] = value;
            }
        }
    }
}


void ai_update(Body *body) {
    if (g_cmdlist_demo_state.low >= 1u) {
        if (body->side == g_system_pause_player)
            cmdlist_update_demo_player(body);
        else
            ai_update_practice_dummy(body);
    } else {
        if (body->practice_stance == 0)
            ai_update_cpu(body);
        else
            ai_update_practice_dummy(body);
    }
}


/* The hit counter slides in from the side, waits and slides out again. */
void practice_draw_burst_counter(void)
{
    int side = g_fighters[0].is_cpu ? 0 : 1;
    Body *player = &g_fighters[side];
    Work *record = &g_ai_work[side];
    float phase, x, left, angle;
    int hits;

    if (record->burst_count == 0 || (player->practice_stance != 20 && player->practice_stance != 21)) {
        record->draw_burst_counter = 0;
        record->burst_slide = 0;
        return;
    }
    if (g_system_paused == 0) {
        if (record->burst_slide < 10000)
            record->burst_slide += 555;
        else if (record->burst_slide < 20000)
            record->burst_slide += 208;
        else
            record->burst_slide += 833;
        if (record->burst_slide > 30000) {
            record->draw_burst_counter = 0;
            record->burst_slide = 0;
            return;
        }
    }
    if (record->burst_slide < 10000) {
        phase = math_sin_turns(record->burst_slide * 0.000025f);
        x = phase;
    } else if (record->burst_slide < 20000) {
        phase = 1.0f;
        x = 1.0f;
    } else {
        angle = (record->burst_slide - 20000) * 0.000025f;
        phase = math_sin_turns(angle + 0.25f);
        x = 1.25f - phase * 0.25f;
    }
    hits = record->burst_count;
    if (side == 0)
        left = 640.0f - x * 160.0f;
    else
        left = x * 160.0f + 0.0f;
    text_reset();
    text_printf_centered(left, 150.0f, g_practice_burst_counter_fmt, (int)(phase * 255.0f), 10, hits);
}

#define ONEHAND(v) ((((v)->edge_probe[5] | (v)->edge_probe[4]) == 0) | ((((v)->edge_probe[1] | (v)->edge_probe[2]) == 0) << 1))

void ai_update_practice_dummy(Body *body)
{
    CodeTable table;
    CodeTriple triple;
    int choices[5];
    Body *other;
    Work *ai;
    int side;
    int state;
    unsigned int held;
    int last;
    unsigned short *code;

    table = g_practice_dummy_attack_scripts;
    other = body->opponent;
    side = body->side;
    ai = &g_ai_work[side];
    held = 0;
    if ((unsigned short)g_cmdlist_demo_state.all >= 1u)
        state = g_cmdlist_demo_state.all >> 16;
    else
        state = body->practice_stance;
    if (g_match_rule == 6)
        if (g_battle_mode_work == 2)
            state = 24;
    last = ai->last_held;
    ai->opponent_move_uses = other->move_uses[other->move];
    if (other->attack_phase > 0) {
        ai->threat_phase = other->attack_phase;
        ai->frames_since_threat = 0;
    } else {
        int left = other->attack_phase;
        int count = ++ai->frames_since_threat;
        if (left == 0 || count >= 8)
            ai->threat_phase = 0;
        else
            ai->threat_phase = left;
    }
    if (ai->threat_phase) {
        Move *move = other->attack;
        int kind;
        ai->threat_flags = kind = move->flags & 0xFF;
        if ((kind & 7) == 4)
            ai->threat_flags |= 11;
    } else {
        ai->threat_flags = 0;
    }
    {
        Matrix *from = &g_fighter_models[side].pose->body;
        Matrix *to = &g_fighter_models[side].last_pose->body;

        ai->speed_x = ai->speed_x * 0.35f + (from->x - to->x) * 0.68f;
        ai->speed_y = ai->speed_y * 0.35f + (from->y - to->y) * 0.68f;
        ai->speed_z = ai->speed_z * 0.35f + (from->z - to->z) * 0.68f;
    }
    ai_probe_ground_around(body, ai);
    ai->guard_chance = ai_calc_guard_chance(body, ai);
    {
        int distance = (int)(g_fighter_distance * 1000.0f) + ai->distance_speed * 4;

        if (distance < 0)
            distance = 10;
        ai->distance = distance;
    }
    if (state != 20 && state != 21) {
        ai->burst_count = 0;
        ai->burst_slide = 0;
        ai->draw_burst_counter = 0;
    }
    if (body->reaction) {
        int now = body->reaction;

        if (now == 3 || now == 4) {
            int before = ai->last_reaction;

            if (before != 3) {
            if (before != 4) {
                if (ai->burst_count < 0xFFFF)
                    ai->burst_count++;
                ai->burst_slide = 0;
                ai->draw_burst_counter = practice_draw_burst_counter;
            }
            }
        } else {
            ai->burst_count = 0;
        }
    } else if (ai->draw_burst_counter == 0) {
        if (ai->special_stance || body->down || body->busy)
            ai->burst_count = 0;
        else if ((!ai->threat_phase || other->reaction == 0) &&
                 (body->move == 0 || body->move == 1 || body->move == 3 || body->move == 2) &&
                 body->requested_move == body->move)
            ai->burst_count = 0;
    }
    if (other->reaction) {
        int now = other->reaction;

        if (now != 3 && now != 4) {
            ai->burst_count = 0;
            ai->burst_slide = 0;
            ai->draw_burst_counter = 0;
        }
    }
    if (ai->script == 0) {
        code = g_ai_script_kamae_kai;
        switch (state) {
        case 1:
            if (cmdlist_is_demo_playing() && (body->reaction || body->down))
                break;
            if (body->down)
                held = 64;
            break;
        case 4:
            if (cmdlist_is_demo_playing() && (body->reaction || body->down))
                break;
            if (body->reaction == 0)
                held = 4096;
            if (body->down || body->busy)
                ai_start_move_script(body, ai, g_ai_script_kamae_kai);
            break;
        case 2:
            held = 64;
            break;
        case 3:
            held = 64;
            if ((ai->threat_flags & 10) == 2)
                held = 4160;
            break;
        case 5:
            held = 4160;
            break;
        case 6:
            held = 4160;
            if ((ai->threat_flags & 17) == 1)
                held = 64;
            break;
        case 7:
            if (body->down) {
                int way;

                if (body->move + 4096 == 4096) {
                    if (0) ; /* SHC regalloc barrier */
                    break;
                }
                if (cmdlist_is_demo_playing())
                    break;
                if (body->move + 4096 != 4097)
                    break;
                way = ONEHAND(ai);
                switch (way) {
                case 0:
                case 3:
                    way = rand() & 1;
                    break;
                case 1:
while (0) ; /* SHC regalloc barrier */
                    way = 0;
                    break;
                case 2:
                    way = 1;
                    break;
                }
                if (way)
                    fighter_force_move(body, 4178);
                else
                    fighter_force_move(body, 4179);
                ai->dummy_timer = 60;
                ai->draw_burst_counter = 0;
                if (1) ; /* SHC regalloc barrier */
            } else if (ai->dummy_timer <= 0 && (body->move == 2 || body->move == 0)) {
                fighter_force_move(body, 4174);
                ai->dummy_timer = 60;
                ai->draw_burst_counter = 0;
            } else {
                if (ai->dummy_timer > -32767)
                    ai->dummy_timer--;
                if (ai->dummy_timer < 0)
                    held = 64;
            }
            break;
        case 8:
            if (body->down) {
                int way;

                if (body->move + 4096 == 4097) {
                    if (0) ; /* SHC regalloc barrier */
                    break;
                }
                if (cmdlist_is_demo_playing())
                    break;
                if (body->move + 4096 != 4096)
                    break;
                way = ONEHAND(ai);
                switch (way) {
                case 0:
                case 3:
if (0) ; /* SHC regalloc barrier */
                    way = rand() & 1;
if (0) ; /* SHC regalloc barrier */
                    break;
                case 1:
                    way = 0;
                    break;
                case 2:
                    way = 1;
                    break;
                }
                if (way)
                    fighter_force_move(body, 4176);
                else
                    fighter_force_move(body, 4177);
                ai->dummy_timer = 60;
                if (1) ; /* SHC regalloc barrier */
            } else if (ai->dummy_timer <= 0 && (body->move == 2 || body->move == 0)) {
                fighter_force_move(body, 4175);
                ai->dummy_timer = 60;
            } else {
                if (ai->dummy_timer > -32767)
                    ai->dummy_timer--;
if (0) held = ai->threat_flags & 16; /* SHC regalloc barrier */
                if (ai->dummy_timer < 0)
                    held = 64;
            }
            break;
        case 9:
            if (cmdlist_is_demo_playing() && (body->reaction || body->down))
                break;
            if (body->reaction == 0)
                held = 8256;
            else
                held = 64;
            break;
        case 10:
            if (body->reaction == 0)
                held = 9280;
            else
                held = 64;
            break;
        case 11:
            if (body->reaction == 0)
                held = 10304;
            else
                held = 64;
            break;
        case 12:
            if (other->on_right)
                goto right;
        left:
            if (body->down) {
                held = 64;
            } else if (ai->distance < 1400) {
                body->buttons_held = last = 0;
                ai_start_move_script(body, ai, g_ai_script_practice_run_back_b);
                held = body->buttons_held;
            } else if (ai->distance > 4000) {
                held = 9216;
            } else {
                held = 8192;
            }
            break;
        case 13:
            if (other->on_right)
                goto left;
        right:
            if (body->down) {
                held = 64;
            } else if (body->busy) {
                if (ai->distance < 1400) {
                    body->buttons_held = last;
                    ai_start_move_script(body, ai, g_ai_script_practice_run_back_a);
                    held = body->buttons_held;
                } else if (ai->distance > 4000) {
                    held = 5120;
                } else {
                    held = 4096;
                }
            } else {
                ai_start_move_script(body, ai, g_ai_script_practice_run_t);
            }
            break;
        case 14:
            if (body->down) {
                ai->dummy_timer = 0;
                held = 64;
            } else if (body->busy) {
                int count;
                int *next;

                if (ai->dummy_timer-- <= 0) {
                pick:
                    next = choices;
                    count = 0;
                    if (ai->edge_probe[0] == 0 && ai->opponent_direction == 0) if (ai->distance > 1400) {
                        *next++ = 1024;
                        count++;
                    }
                    if (ai->edge_probe[3] == 0 && ai->opponent_direction != 3) {
                        *next++ = 2048;
                        count++;
                    }
                    if (ai->edge_probe[1] == 0 && ai->opponent_direction != 1) {
                        *next++ = 9216;
                        count++;
                    }
                    if (ai->edge_probe[1] == 0 && ai->edge_probe[2] == 0 && ai->opponent_direction != 1) {
                        *next++ = 8192;
                        count++;
                    }
                    if (ai->edge_probe[2] == 0 && ai->opponent_direction != 2) {
                        *next++ = 10240;
                        count++;
                    }
                    if (ai->edge_probe[5] == 0 && ai->opponent_direction != 5) {
                        *next++ = 5120;
                        count++;
                    }
                    if (ai->edge_probe[5] == 0 && ai->edge_probe[4] == 0 && ai->opponent_direction != 5) {
                        *next++ = 4096;
                        count += 1;
                    }
                    if (ai->edge_probe[4] == 0 && ai->opponent_direction != 4) {
                        *next++ = 6144;
                        count++;
                    }
                    held = choices[rand() % count];
                    ai->script_input = held;
                    ai->dummy_timer = (syTmrGenGetCount() ^ rand_lfsr()) % 120 + 20;
                } else {
                    held = ai->script_input;
                    switch (held) {
                    case 1024:
                        if (ai->edge_probe[0] || ai->distance < 1600)
                            goto pick;
                        break;
                    case 9216:
                        if (ai->edge_probe[1] || ai->distance < 1400)
                            goto pick;
                        break;
                    case 8192:
                        if (ai->edge_probe[1] | ai->edge_probe[2])
                            goto pick;
                        break;
                    case 10240:
                        if (ai->edge_probe[2])
                            goto pick;
                        break;
                    case 2048:
                        if (ai->edge_probe[3])
                            goto pick;
                        break;
                    case 6144:
                        if (ai->edge_probe[4])
                            goto pick;
                        break;
                    case 4096:
                        if (ai->edge_probe[4] | ai->edge_probe[5])
                            goto pick;
                        break;
                    case 5120:
                        if (ai->edge_probe[5] || ai->distance < 1400)
                            goto pick;
                        break;
                    }
                }
            } else {
                triple = g_practice_dummy_random_scripts;
                ai_start_move_script(body, ai, triple.a[rand() % 3]);
                ai->dummy_timer = 0;
            }
            break;
        case 15:
            if (body->reaction == 0 && (body->move == 0 || body->move == 2))
                ai_start_move_script(body, ai, g_ai_script_practice_a);
            else if (body->down || body->busy)
                ai_start_move_script(body, ai, g_ai_script_kamae_kai);
            break;
        case 16:
            if (body->reaction == 0 && (body->move == 0 || body->move == 2))
                ai_start_move_script(body, ai, g_ai_script_practice_b);
            else if (body->down || body->busy)
                ai_start_move_script(body, ai, g_ai_script_kamae_kai);
            break;
        case 17:
            if (body->reaction == 0 && (body->move == 0 || body->move == 2))
                ai_start_move_script(body, ai, g_ai_script_practice_k);
            else if (body->down || body->busy)
                ai_start_move_script(body, ai, g_ai_script_kamae_kai);
            break;
        case 18:
            if (body->reaction == 0 && (body->move == 0 || body->move == 2))
                ai_start_move_script(body, ai, g_ai_script_practice_tsuki);
            else if (body->down || body->busy)
                ai_start_move_script(body, ai, g_ai_script_kamae_kai);
            break;
        case 19:
            if (body->reaction == 0 && (body->move == 0 || body->move == 2))
                ai_start_move_script(body, ai, g_ai_script_a_nage);
            else if (body->down || body->busy)
                ai_start_move_script(body, ai, g_ai_script_kamae_kai);
            break;
        case 20:
            if (body->down) {
                ai_start_move_script(body, ai, g_ai_script_kamae_kai);
            } else {
                int now = other->reaction;

                if (now == 3 || now == 4) {
                    if (!ai->demo_wait)
                        ai_start_move_script(body, ai, table.a[(rand() >> 8) & 7]);
                    else
                        ai_start_move_script(body, ai, table.a[((rand() >> 6) & 3) + 8]);
                } else {
                    Move *move = other->attack;

                    if (ai->threat_phase) if (move->start_frame - other->next_frame < -(float)body->side + 4.0f) {
                        unsigned short *code;

                        if (code = g_ai_script_impact_up, body->crouching == 0) {
                            if (ai->threat_flags & 16) {
                                code = g_ai_script_impact_down;
                                ai->demo_wait = 1;
                            } else {
                                ai->demo_wait = 0;
                            }
                        } else {
                            if (ai->threat_flags & 8) {
                                ai->demo_wait = 0;
                            } else {
                                code = g_ai_script_impact_down;
                                ai->demo_wait = 1;
                            }
                        }
                        if (code)
                            ai_start_move_script(body, ai, code);
                    }
if (0) rand_lfsr(); /* SHC regalloc barrier */
                }
            }
            if (0) ; /* SHC regalloc barrier */
            break;
        case 21:
            if (body->down) {
                ai_start_move_script(body, ai, g_ai_script_kamae_kai);
            } else {
                int now = other->reaction;

                if (now == 3 || now == 4) {
                    if (abs(ai->opponent_direction_signed) > 1) {
                        ai_start_move_script(body, ai, g_ai_script_practice_a);
                    } else if (!ai->demo_wait) {
                        if (rand_lfsr_unit() < 0.2f) {
                            if ((rand() & 0x7FFF) * (1.0f / 32767.0f) < 0.5f)
                                ai_start_move_script(body, ai, g_ai_script_a_nage);
                            else
                                ai_start_move_script(body, ai, g_ai_script_b_nage);
                        } else {
                            ai_start_move_script(body, ai, table.a[(rand() >> 8) & 7]);
                        }
                    } else {
                        ai_start_move_script(body, ai, table.a[((rand() >> 6) & 3) + 8]);
                    }
                } else {
                    Move *move = other->attack;

                    if (ai->threat_phase) if (move->start_frame - other->next_frame < -(float)body->side + 4.0f) {
                        unsigned short *code;

                        if (code = g_ai_script_inashi_up, body->crouching == 0) {
                            if (ai->threat_flags & 16) {
                                code = g_ai_script_inashi_down;
                                ai->demo_wait = 1;
                            } else {
                                ai->demo_wait = 0;
                            }
                        } else {
                            if (ai->threat_flags & 8) {
                                ai->demo_wait = 0;
                            } else {
                                code = g_ai_script_inashi_down;
                                ai->demo_wait = 1;
                            }
                        }
                        if (code)
                            ai_start_move_script(body, ai, code);
                    }
                }
            }
            break;
        case 22:
            if (body->reaction == 0 && (body->move == 0 || body->move == 2)) {
                if (ai->distance <= ai->reach + 1234 && other->reaction == 0 && other->down == 0)
                    ai_start_move_script(body, ai, g_ai_script_practice_wb);
                else if (ai->distance > ai->reach + 1234)
                    ai_start_move_script(body, ai, g_ai_script_run_guard_forward);
            } else if (body->down || body->busy) {
                ai_start_move_script(body, ai, g_ai_script_kamae_kai);
            }
            break;
        case 23:
            held = 0;
            break;
        case 24:
            held = body->buttons_held;
            break;
        }
    } else {
        body->buttons_held = 0;
        ai_run_move_script(body, ai);
        held = body->buttons_held;
        if (ai->script == 0 && ai->script_kind == 0)
            held = ai->script_input;
    }
    {
        last ^= held;
        if (0) last = last + last; /* SHC regalloc barrier */
        body->buttons_held = held;
        ai->last_held = held;
        body->buttons_pressed = held & last;
        body->buttons_released = ~held & last;
    }
    {
        int i;
        Matrix *part = (Matrix *)g_fighter_model_bones[other->side].now;
        short *out = ai->opponent_joints;

        for (i = 0; i <= 19; i++) {
            out[0] = part->x * 1000.0f;
            out[1] = part->z * 1000.0f;
            part++;
            out += 2;
        }
    }
    {
        int before = ai->last_distance;
        int now = g_fighter_distance * 1000.0f;
        int speed = ai->distance_speed;

        ai->last_distance = now;
        ai->distance_speed = ((now - before) >> 3) - (speed >> 3) + speed;
    }
    ai->last_reaction = body->reaction;
    {
        int value, i;

        for (i = 6; i <= 7; i++) {
            value = ai->registers[i];
            if (0 != value) {
                if (value < 0)
                    value++;
                else if (value > 0)
                    value--;
                ai->registers[i] = value;
            }
        }
    }
    if (ai->draw_burst_counter)
        ai->draw_burst_counter();
}

void cmdlist_update_demo_player(Body *body)
{
    Label labels[16];
    unsigned char letters[12];
    Band plain, wide;
    float shine[16];
    Colour colour, shadow, white;
    char text[256];
    Body *other;
    Work *ai;
    int side;
    int last;
    int held;
    Band *band;
    int left, count, kind, distance, turned, rolled, j, button, before, now, speed, rest;
    unsigned int bit, down;
    Move *move;
    Matrix *from, *to, *part;
    short *out;
    Label *label;
    float step, level, size, glow, x, y, dx, value, over;
    unsigned char glyph;

    held = 0;
    other = body->opponent;
    side = body->side;
    ai = &g_ai_work[side];
    last = ai->last_held;
    ai->opponent_move_uses = other->move_uses[other->move];
    if (other->attack_phase > 0) {
        ai->threat_phase = other->attack_phase;
        ai->frames_since_threat = 0;
        if (77) ; else side = held; /* SHC regalloc barrier */
    } else {
        left = other->attack_phase;
        count = ++ai->frames_since_threat;
        if (left == 0 || count >= 8)
            ai->threat_phase = 0;
        else
            ai->threat_phase = left;
    }
    if (0) held = count; /* SHC regalloc barrier */
    if (ai->threat_phase) {
        move = other->attack;
        ai->threat_flags = kind = move->flags & 0xFF;
        if (0) kind++; /* SHC regalloc barrier */
        if ((kind & 7) == 4)
            ai->threat_flags |= 11;
    } else {
        if (0) last += side; /* SHC regalloc barrier */
        ai->threat_flags = 0;
    }
    {
        from = &g_fighter_models[side].pose->body;
        to = &g_fighter_models[side].last_pose->body;

        ai->speed_x = ai->speed_x * 0.35f + (from->x - to->x) * 0.68f;
        ai->speed_y = ai->speed_y * 0.35f + (from->y - to->y) * 0.68f;
        ai->speed_z = ai->speed_z * 0.35f + (from->z - to->z) * 0.68f;
    }
    ai_probe_ground_around(body, ai);
    ai->guard_chance = ai_calc_guard_chance(body, ai);
    {
        if (0) last++; /* SHC regalloc barrier */
        distance = (int)(g_fighter_distance * 1000.0f) + ai->distance_speed * 4;

        if (distance < 0)
            distance = 10;
        ai->distance = distance;
    }
    if (ai->script == 0) {
        if (ai->demo_wait > 0)
            ai->demo_wait--;
        else if (ai->demo_wait < 0)
            ai->demo_wait++;
    } else {
        body->buttons_held = 0;
        ai_run_move_script(body, ai);
        held = body->buttons_held;
        if (ai->script == 0)
            ai->demo_wait -= 99;
    }
    last ^= held;
    body->buttons_held = held;
    ai->last_held = held;
    body->buttons_pressed = last & held;
    body->buttons_released = last & ~held;
    {
        int i;

        for (i = 19; i > 0; i--)
            ai->input_queue[i] = ai->input_queue[i - 1];
        if (0) held = 0; /* SHC regalloc barrier */
    }
    if (g_cmdlist_player_side) {
        turned = 0;
        rolled = 0;

        if (held & 2048)
            turned = 1024;
        if (0) rolled++; /* SHC regalloc barrier */
        if (held & 1024)
            turned = turned | 2048;
        held = (held & ~3072) | turned;
        if (ai->script_kind == 0) {
            if (held & 8192)
                rolled = 4096;
            if (held & 4096)
                rolled |= 8192;
            held = (held & ~12288) | rolled;
        }
        if (0) held = 2048; /* SHC regalloc barrier */
    }
    if ((held & 10240) == 10240)
        held = (held & ~10240) | 32;
    if (0) held = 10240; /* SHC regalloc barrier */
    if ((held & 9216) == 9216)
        held = (held & ~9216) | 16;
    if ((held & 6144) == 6144)
        held = (held & ~6144) | 8;
    if ((held & 5120) == 5120)
        held = (held & ~5120) | 4;
    ai->input_queue[0].held = held;
    *(LabelTable *)labels = g_cmdlist_demo_button_layout;
    *(Letters *)letters = g_cmdlist_demo_button_glyphs;
    plain = g_cmdlist_demo_panel_box;
    wide = g_cmdlist_demo_panel_box_wide;
    {
        unsigned int i;

        for (i = 0; i < 16; i++)
            shine[i] = 0.0f;
        step = 2.05f;
        if (0) step = 0.0f; /* SHC regalloc barrier */
        for (i = 0; i < 13; i++) {
            if (0) step *= 0.5f; /* SHC regalloc barrier */
            if (77) ; else step = 0.18f;
            if (77) ; else step = 0.18f;
            down = ai->input_queue[i].held;

            for (j = 0, bit = 8192; j < 12; j++, bit >>= 1) {
                if (bit & down)
                    shine[j] += step;
            }
            if (77) ; else step = 0.5f; /* SHC regalloc barrier */
            if (i == 0)
                step = step * 0.5f;
            if (step > 0.2f)
                step -= 0.18f;
        }
        for (i = 0; i < 16; i++)
            shine[i] *= 0.33333333f;
    }
    band = &plain;
    if (g_command_button_display) {
        g_text_depth = 2000.0002f;
        g_text_scale_x = 0.85f;
        g_text_scale_y = 1.001f;
        band = &wide;
        if (0) band++; /* SHC regalloc barrier */
    }
    {
        int i;

        for (i = 0; i < 12u; i++) {
            label = &labels[i];

            level = shine[i];
            if (0) level = 1.0f; /* SHC regalloc barrier */
            if (level > 1.0f)
                level = 1.0f;
            size = math_sin_turns(0.75f - level * 0.25f) + 1.0f;
            glow = size * 0.6f + 0.4f;
            if (letters[i] < 'a' || g_command_button_display == 0) {
                colour.value = label->colour;
                shadow.value = label->shadow;
                glyph = letters[i];
                x = label->x;
                y = label->y;
                if (0) ai++; /* SHC regalloc barrier */
            } else {
                button = i - 4;

                glyph = g_cmdlist_button_glyphs.glyph[button];
                colour.value = g_cmdlist_button_glyphs.colour[button];
                shadow.value = g_cmdlist_button_glyphs.shadow[button];
                x = label[8].x;
                y = label[8].y;
                white.value = 0xFFFFFFFF;
                white.c.alpha = glow * 255.0f;
                sprintf(text, g_cmdlist_demo_button_name_fmt, g_cmdlist_button_names[button]);
                text_printf(text, x + 22.0f, y + -10.0f, g_text_depth, white.value);
            }
            if (glyph < 32) {
                over = (shine[i] + -1.55f) * 2.0f;

                if (glow > 1.0f)
                    glow = 1.0f;
                if (over > 1.0f)
                    over = 1.0f;
                else if (over < 0.0f)
                    over = 0.0f;
                colour.c.red = colour.c.red * glow;
                colour.c.green = colour.c.green * (glow - over);
                colour.c.blue = colour.c.blue * (glow - over);
                shadow.value = 0xFFFFFFFF;
                size = size * 0.6f + over * 0.1f;
                if (size < 0.0f)
                    size = 0.0f;
            } else {
                if (glow > 1.0f)
                    glow = 1.0f;
                colour.c.red = colour.c.red * glow;
                colour.c.green = colour.c.green * glow;
                colour.c.blue = colour.c.blue * glow;
                shadow.c.red = shadow.c.red * glow;
                shadow.c.green = shadow.c.green * glow;
                shadow.c.blue = shadow.c.blue * glow;
                size = size * 0.4f;
                if (size < 0.0f)
                    size = 0.0f;
            }
            dx = -(size * 10.0f);
            size += 1.001f;
            if (77) ; else size = glow; /* SHC regalloc barrier */
            g_text_alpha_mode = 0;
            text_draw_char(+dx + x, y, 2000.0002f, size, size, glyph, colour.value, shadow.value);
        }
    }
    menu_draw_gradient_box(band, 8.0f, g_cmdlist_demo_band_colors, g_box_round_all_corners);
    {
        int i;
        part = (Matrix *)g_fighter_model_bones[other->side].now;
        out = ai->opponent_joints;

        if (0) out++; /* SHC regalloc barrier */
        for (i = 0; i <= 19; i++) {
            out[0] = part->x * 1000.0f;
            out[1] = part->z * 1000.0f;
            part++;
            out += 2;
        }
    }
    {
        before = ai->last_distance;
        now = g_fighter_distance * 1000.0f;
        speed = ai->distance_speed;
        if (0) before++; /* SHC regalloc barrier */
        if (0) before++;

        ai->last_distance = now;
        if (0) now++; /* SHC regalloc barrier */
        if (0) now++;
        ai->distance_speed = ((now - before) >> 3) - (speed >> 3) + speed;
    }
    ai->last_reaction = body->reaction;
    {
        int i;

        for (i = 6; i <= 7; i++) {
            rest = ai->registers[i];
            if (0) rest++; /* SHC regalloc barrier */
            if (0) rest++;
            if (rest != 0) {
                if (rest < 0)
                    rest++;
                else if (rest > 0)
                    rest--;
                ai->registers[i] = rest;
            }
        }
    }
}

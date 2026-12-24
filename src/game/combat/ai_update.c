/* @unit 8c09c620-8c0a1ba0 @fill NOP:00 -round=zero -speed */
/* Computer player: the per-frame update, the practice dummy and the command-list demo player. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"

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
    int player_number, control_type;
    int ai_behavior;
    char pad_5C1C[0xa8];
    int move_family;
    char pad_5CC8[0x1c];
    int on_right_side;
    char pad_5CE8[0x50];
    struct Body *opponent;
    char pad_5D3C[0x10];
    int whip_extended;
    char pad_5D50[0x1b38];
    int buttons_held;
    char pad_788C[0x4];
    int buttons_pressed;
    int buttons_released;
    char pad_7898[0x20];
    int input_enabled;
    char pad_78BC[0x1e4];
    int early_end_frame;
    char pad_7AA4[0x4];
    float speed;
    char pad_7AAC[0x18];
    float last_frame;
    char pad_7AC8[0x108];
    State *move_header;
    char pad_7BD4[0x30];
    Move *attack;
    char pad_7C08[0x34];
    int move_number;
    char pad_7C40[4];
    int last_move_id;
    char pad_7C48[0xC];
    int is_running;
    int reaction;
    char pad_7C5C[0x8];
    int crouching;
    int lying;
    int airborne;
    char pad_7C70[0x10];
    int guard;
    char pad_7C84[0xc];
    int attack_phase;
    char pad_7C94[0xc];
    int unk_7CA0;
    char pad_7CA4[0xb0];
    float life;
    char pad_7D58[0x94];
    int attack_swing;
    char pad_7DF0[0xa8];
    int ringout_phase;
    char pad_7E9C[0x1e0];
    unsigned char use_count[1];
    char pad_807D[0x63b];
    float motion_rate;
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
typedef struct {
    char pad_0[468];
    Model *pose, *last_pose;
    char pad_1DC[17884 - 476];
} Actor;
extern Actor g_fighter_models[];
extern Pose g_fighter_model_bones[];
extern RepeatTable g_ai_idle_params_by_level;
extern float g_fighter_distance;
extern short g_match_clock_seconds;
extern int g_system_demo_kind, g_system_mode_time;
extern struct {
    int v;
} g_match_fight_time;
extern unsigned short *g_ai_win_script_table[];
typedef struct {
    unsigned short *a[12];
} CodeTable;
typedef struct {
    unsigned short *a[3];
} CodeTriple;
typedef struct {
    float x, y;
    unsigned int colour, shadow;
} Label;
typedef struct {
    Label a[16];
} LabelTable;
typedef union {
    unsigned char c[12];
    int align[3];
} Letters;
typedef struct {
    float x, y, width, height, z;
} Band;
typedef union {
    unsigned int value;
    struct {
        unsigned char blue, green, red, alpha;
    } c;
} Colour;
typedef struct {
    int pad;
    char glyph[4];
    unsigned int colour[4], shadow[4];
} ButtonNames;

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
extern unsigned short g_ai_script_kamae_kai[], g_ai_script_practice_run_back_b[],
    g_ai_script_practice_run_back_a[], g_ai_script_practice_run_t[], g_ai_script_practice_a[],
    g_ai_script_practice_b[], g_ai_script_practice_k[], g_ai_script_practice_tsuki[],
    g_ai_script_a_nage[], g_ai_script_b_nage[], g_ai_script_impact_up[], g_ai_script_impact_down[],
    g_ai_script_inashi_up[], g_ai_script_inashi_down[], g_ai_script_practice_wb[],
    g_ai_script_run_guard_forward[];
extern int cmdlist_is_demo_playing(void);
extern void fighter_force_move(Body *body, int pose);
extern float rand_lfsr_unit(void);
extern float math_sin_turns(float angle);
extern int sprintf(char *text, char *format, ...);
extern void text_printf(char *format, ...);
extern float text_draw_char(float x, float y, float z, float sx, float sy, char ch, unsigned color,
                            unsigned back);
extern void menu_draw_gradient_box(Band *band, float radius, unsigned int *colours, int *corners);
extern unsigned short g_ai_script_baka_end[], g_ai_script_yoshimitsu_back_run[],
    g_ai_script_escape_back_run[], g_ai_script_guard_back_run[], g_ai_script_nage_nuke[],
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

extern union {
    unsigned int all;
    unsigned short low;
} g_cmdlist_demo_state;
extern int g_system_pause_player, g_system_tick, g_system_vblank_parity, g_match_scene,
    g_system_paused;
extern Body g_fighters[];
extern char g_practice_burst_counter_fmt[];
extern int mission_targets_one_side(Body *body);
extern void text_reset(void);
extern void text_printf_centered(float x, float y, char *format, ...);
extern void cmdlist_update_demo_player(Body *body);
void ai_update_practice_dummy(Body *body);

/* Learning from the fight. Every so often the computer player compares what both sides did and shifts its habits. */
#define HABIT_RATE_SHIFT 12
#define MAX_GUARD_LIMIT 1450
#define RATE_ONE 4096
#define GAP_WINNING 24
#define GAP_LOSING (-48)
#define CONFIDENCE_GAIN 7
#define CONFIDENCE_FLOOR 2048
#define CONFIDENCE_LOSS 3
#define RESULT_WAS_HIT 4
#define RESULT_FAILED 28 /* was hit, was guarding, or nothing came of it */
#define THRESHOLD_TOP 8000
#define THRESHOLD_BOTTOM 20
#define THRESHOLD_STEP 9
#define HABIT_STEP 3
#define SMALL_DRIFT 7
#define CONFIDENCE_TOP 5000
#define CONFIDENCE_HIT_GAIN 9
#define THRESHOLD_GAIN 7
#define GUARD_DRIFT 10
#define REACT_FLOOR 40
#define REACT_LOSS 13
#define RESULT_BOTH 3
#define CONFIDENCE_TRADE_LOSS 5
#define BIG_DRIFT 37
#define REACT_DRIFT_FLOOR 70
#define CONFIDENCE_REACTION_GAIN 23
#define CONFIDENCE_LYING_GAIN 11
#define LEVEL_SHARE 8
#define KO_SETTLE_TIME 3
#define OUT_OF_REACH_MARGIN 800
#define WAITING_MARGIN 1000
#define STEPPING_BACK_SPEED (-4)
#define RUNNING_AWAY_SPEED 8
#define JUST_OUT_OF_REACH 300
#define EXPERT_SKILL 160
#define GUARD_HABIT_LOW 1000
#define GUARD_HABIT_HIGH 2000
#define REACT_COUNT_SCALE 19
#define REACT_LEAST 100
#define COUNT_SHARE 8
#define COUNT_MAX 32
#define COUNT_TO_LEVEL 16
#define RANGE_MARGIN_LEAST 777
#define LEVEL_LOW 100
#define LEVEL_LOW_GAIN 16
#define LEVEL_GAIN 8
#define LEVEL_FLOOR 32

/* An attack that comes in shifts the thresholds by the skill. */
#define GUARD_CHANCE_TOP 4000
#define GUARD_CHANCE_PEAK 5000
#define THRESHOLD_LEAST 5
#define STEP_FIGHT_SCALE 32
#define GUARD_HABIT_CAP 1234
#define GUARD_HABIT_FULL 2345
#define STEP_HABIT_SCALE 4
#define BEGINNER_SKILL 60
#define MAX_STEP 7
#define MAX_IMPACT_RATE 1638
#define LEVEL_TO_DELAY 256
#define THRESHOLD_MAX 40000
#define THRESHOLD_MIN 10
#define SKILL_TO_HABIT 4
#define HABIT_MAX 4000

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

    near = body->life * SC_FIXED_ONE;
    far = other->life * SC_FIXED_ONE;
    gap = near - far;
    gap >>= HABIT_RATE_SHIFT;
    guard = mind->guard_rate;
    guard_base = mind->base_guard_rate;
    guard_limit = guard_base + (guard_base >> 2);
    if (0) /* disabled; it still decides registers, as below */
        far = 0;
    fight = mind->aggression;
    fight_base = mind->base_aggression;
    fight_limit = fight_base + (fight_base >> 2);
    state = body->reaction;
    level = mind->skill_bonus;
    open = 0;
    fight_limit += fight_limit >> 3;
    guard_limit += guard_limit >> 3;
    if (guard_limit > MAX_GUARD_LIMIT)
        guard_limit = MAX_GUARD_LIMIT;
    if (near > RATE_ONE) /* tested, but nothing is done */
        ;
    if (far > RATE_ONE)
        ;
    if (gap > GAP_WINNING) {
        if (power < RATE_ONE)
            power += CONFIDENCE_GAIN;
    } else if (gap < GAP_LOSING && power > CONFIDENCE_FLOOR) {
        power -= CONFIDENCE_LOSS;
    }
    if (mind->attack_result & RESULT_WAS_HIT)
        level += g_system_tick & 1;
    if ((mind->attack_result & RESULT_FAILED) || state == 1 || state == -1) {
        switch (mind->personality) {
        case 2:
            if (power > 0)
                power -= CONFIDENCE_LOSS;
            if (mind->base_guard_threshold < THRESHOLD_TOP)
                mind->base_guard_threshold++;
            if (mind->base_react_threshold > THRESHOLD_BOTTOM)
                mind->base_react_threshold -= THRESHOLD_STEP;
            if (guard < guard_limit)
                guard += HABIT_STEP;
            break;
        case 1:
            if (power > 0)
                power -= CONFIDENCE_LOSS;
            if (mind->base_guard_threshold > THRESHOLD_BOTTOM)
                mind->base_guard_threshold -= THRESHOLD_STEP;
            if (mind->base_react_threshold < THRESHOLD_TOP)
                mind->base_react_threshold += (rand_lfsr() & SC_ROLL_16) - SMALL_DRIFT;
            if (fight < fight_limit)
                fight += HABIT_STEP;
            if (guard > guard_base - guard / 4)
                guard--;
            break;
        case 0:
            if (power < CONFIDENCE_TOP)
                power += CONFIDENCE_HIT_GAIN;
            if (mind->base_guard_threshold < THRESHOLD_TOP)
                mind->base_guard_threshold += THRESHOLD_GAIN;
            else
                mind->base_guard_threshold += (rand_lfsr() & SC_ROLL_16) - GUARD_DRIFT;
            if (mind->base_react_threshold > REACT_FLOOR)
                mind->base_react_threshold -= REACT_LOSS;
            if (guard < guard_limit)
                guard += HABIT_STEP;
            if (fight < fight_limit)
                fight += HABIT_STEP;
            break;
        case RESULT_BOTH:
            if ((rand_lfsr() & SC_ROLL_8) == 0 && power > 0) {
                power -= CONFIDENCE_TRADE_LOSS;
                mind->base_guard_threshold += (rand_lfsr() & SC_ROLL_64) - BIG_DRIFT;
                if (mind->base_react_threshold > REACT_DRIFT_FLOOR)
                    mind->base_react_threshold += (rand_lfsr() & SC_ROLL_64) - BIG_DRIFT;
            }
            if (rand_lfsr() & SC_ROLL_4) {
                if (guard < guard_limit)
                    guard += HABIT_STEP;
            } else {
                if (fight < fight_limit)
                    fight += HABIT_STEP;
            }
            break;
        }
    }
    if (body->reaction && power > 0)
        power -= 2;
    if (other->reaction && power < CONFIDENCE_TOP)
        power += CONFIDENCE_REACTION_GAIN;
    if (other->lying && power < CONFIDENCE_TOP)
        power += CONFIDENCE_LYING_GAIN;
    half_fight = (fight_base + fight) / 2;
    half_guard = (guard_base + guard) / 2;
    eighth = level / LEVEL_SHARE;
    if (other->input_enabled == 0 || body->reaction ||
        (g_match_scene == SC_SCENE_KO && g_match_fight_time.v > KO_SETTLE_TIME)) {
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
        } else if (mind->distance > mind->opponent_reach + OUT_OF_REACH_MARGIN) {
            if (other->on_right_side == 0) {
                if (other->buttons_held & SC_PAD_LEFT)
                    open = 1;
                mask = SC_PAD_RIGHT;
            } else {
                if (other->buttons_held & SC_PAD_RIGHT)
                    open = 1;
                mask = SC_PAD_LEFT;
            }
            if (body->is_running == 0 || (mind->script && (mind->script_input & SC_PAD_RIGHT))) {
                if (mind->distance > mind->reach + WAITING_MARGIN && other->move_number <= 1 &&
                    mind->distance_speed > STEPPING_BACK_SPEED)
                    open = 1;
                if (open)
                    mind->opening_count = count + 1;
                else if (mind->distance < mind->reach && (mask & other->buttons_held))
                    goto half;
            }
        }
        if ((open || mind->distance_speed > RUNNING_AWAY_SPEED) &&
            mind->distance > mind->opponent_reach &&
            mind->distance > mind->reach - JUST_OUT_OF_REACH) {
            if (open && fight < RATE_ONE) {
                if (mind->skill < EXPERT_SKILL)
                    level += rand_lfsr() & 1;
                fight++;
            }
            if (g_system_tick & 1) {
                if (fight < RATE_ONE)
                    fight += 2;
            } else {
                if (guard < GUARD_HABIT_LOW)
                    guard++;
                else if (guard > GUARD_HABIT_HIGH)
                    guard--;
            }
            value = mind->base_react_threshold - count * REACT_COUNT_SCALE;
            if (value < REACT_LEAST)
                value = REACT_LEAST;
            mind->react_threshold = value;
            count /= COUNT_SHARE;
            if (count > COUNT_MAX)
                count = COUNT_MAX;
            if (open && g_system_vblank_parity)
                level += count / COUNT_TO_LEVEL;
            if (level > mind->skill)
                level = mind->skill;
            mind->range_margin = mind->base_range_margin - level;
            if (mind->range_margin < RANGE_MARGIN_LEAST)
                mind->range_margin = RANGE_MARGIN_LEAST;
        }
    }
    if (mission_targets_one_side(body)) {
        if (level < LEVEL_LOW)
            level += LEVEL_LOW_GAIN;
        else
            level += LEVEL_GAIN;
    } else if (level > LEVEL_FLOOR) {
        level -= LEVEL_GAIN;
    }
    mind->skill_bonus = level;
    if ((rand_lfsr() & SC_ROLL_64) < mind->skill && mind->threat_phase != 0) {
        int top = GUARD_CHANCE_TOP, peak = GUARD_CHANCE_PEAK;

        step = mind->opponent_move_uses;
        value = mind->guard_threshold;
        value -= step * 1024;
        if (value < 0)
            value = THRESHOLD_LEAST;
        mind->guard_threshold = value;
        value = mind->react_threshold;
        value -= step * 512;
        if (value < 0)
            value = THRESHOLD_LEAST;
        mind->react_threshold = value;
        fight += step * STEP_FIGHT_SCALE;
        if (body->is_running || mind->distance > mind->reach) {
            if (guard > GUARD_HABIT_CAP)
                guard = GUARD_HABIT_CAP;
            else if (guard < GUARD_HABIT_FULL)
                guard += step * STEP_HABIT_SCALE;
        } else {
            if (guard < GUARD_HABIT_FULL)
                guard += step * STEP_HABIT_SCALE;
        }
        level += step * 2;
        step -= (mind->base_skill < BEGINNER_SKILL) + 2;
        if (step < 0)
            step = 0;
        else if (step > MAX_STEP)
            step = MAX_STEP;
        mind->guard_chance_low =
            mind->base_guard_chance_low + (top - mind->base_guard_chance_low) * step / MAX_STEP;
        mind->guard_chance_high =
            mind->base_guard_chance_high + (peak - mind->base_guard_chance_high) * step / MAX_STEP;
        if (step > 0 && mind->impact_rate < MAX_IMPACT_RATE)
            mind->impact_rate += step;
        if (open || step > 1) {
            value = mind->base_input_delay - level / LEVEL_TO_DELAY;
            if (value < 0)
                value = 0;
            mind->input_delay = value;
        }
        if (mind->base_range_margin > RANGE_MARGIN_LEAST)
            mind->range_margin = mind->base_range_margin -
                                 (mind->base_range_margin - RANGE_MARGIN_LEAST) * step / MAX_STEP;
    }
    {
        int most = THRESHOLD_MAX;

        if (mind->base_react_threshold > most)
            mind->base_react_threshold = THRESHOLD_MIN;
        if (mind->base_guard_threshold > most)
            mind->base_guard_threshold = THRESHOLD_MIN;
    }
    value = mind->base_skill * (SKILL_TO_HABIT << (g_match_rule == SC_RULE_MISSION));
    if (level > value)
        level = value;
    mind->skill = mind->base_skill + level;
    mind->confidence = power;
    mind->last_attack = body->attack;
    if (guard > HABIT_MAX)
        guard = HABIT_MAX;
    else if (guard < 0)
        guard = 0;
    if (fight > HABIT_MAX)
        fight = HABIT_MAX;
    else if (fight < 0)
        guard = 0; /* sic */
    mind->guard_rate = guard;
    mind->aggression = fight;
}

/* Working out the situation. */
#define DECISION_NONE 6
#define STANCE_MOVE_FIRST 8
#define STANCE_MOVE_LAST 10
#define MAX_QUEUED_ATTACKS 8
#define LOW_CODE_BITS 0xFF
#define HEIGHT_BITS 7
#define THREAT_MID 11 /* stands, crouches and a standing guard */

/* The opponent's speed, smoothed. */
#define SPEED_KEEP 0.35f
#define SPEED_NEW 0.68f

/* What came of an attack: bits of attack_result and opponent_attack_result. */
#define RESULT_ATTACKING 1
#define RESULT_THEY_REACTED 2
#define RESULT_GUARDED 8
#define RESULT_NOTHING 16
#define RESULT_GUARD_UP 32
#define ROLL_BITS 0xFFFF
#define NOTICE_MARGIN 12345
#define NOTICE_SKILL 150
#define NOTICE_CHANCE 1234
#define CHANCE_TO_ROLL 512
#define RISE_ROLL_BONUS 3000
#define SLOW_SKILL 40
#define SLOW_PAUSE_SHARE 4
#define SLOW_PAUSE_FRAMES 3
#define NO_ATTACK 0xFFFF

/* In the demo the second fighter gives in after a while so that the fight ends. */
#define DEMO_GIVE_IN_TIME 780
#define DEMO_LOW_RATE 205

/* A computer player that has won attacks the lying opponent now and then. */
#define VICTORY_LIFE 70
#define VICTORY_DELAY_BIAS 10384
#define NO_VICTORY (-9999)
#define VICTORY_SKILL 555
#define VICTORY_RATE 4095
#define VICTORY_REACT_THRESHOLD 5
#define TAUNT_LIFE 100
#define PAUSE_NEAR_MARGIN 555
#define PAUSE_REACTING_STEP 3
#define STUCK_MOVE_FRAMES 70.0f
#define DECISION_STUCK 4

/* Moves that the opponent repeats. */
#define REPEAT_SCORE 40
#define REPEAT_USE_SCALE 16
#define YOSHIMITSU_RUN_DISTANCE 2900
#define YOSHIMITSU_STRIKE_DISTANCE 1600
#define YOSHIMITSU_STRIKE_CHANCE 28000
#define GUARD_RUN_CHANCE 23456
#define GUARD_RUN_MARGIN 500
#define FIRST_NO_HEIGHT 0xC000
#define BODY_HITS 3 /* SC_HITS_STANDING and SC_HITS_CROUCHING */
#define HORIZONTAL_OR_STRAIGHT 19
#define DUCK_SKILL_SHIFT 4
#define DUCK_MARGIN 400
#define CATCH_SKILL 400
#define CATCH_ROLL_MARGIN 1111
#define DUCK_LATE_FRAMES 3
#define CLOSE_IN_MARGIN 300
#define FIRST_ATTACK_KIND 4
#define LOW_AND_UNBLOCKABLE 1536
#define SCRIPT_REACH_MARGIN 500
#define ENGAGE_MARGIN 500
#define ENGAGE_SKILL 65
#define ENGAGE_ROLL_SKILL 40
#define ENGAGE_USES 16
#define ENGAGE_SKILL_SHIFT 3
#define STRIKE_BACK 3
#define PEAK_SURE 20000
#define PEAK_REACH_SHIFT 8
#define ROLL_BONUS 4096
#define REACT_ROLL_MARGIN 1234
#define AI_WORD_REPEAT 0xC00C
#define MEAN_WEIGHT 3
#define SAFE_MARGIN 1000
#define LYING_SKILL 120
#define MOVE_LYING_HIT 439
#define LATE_IN_MOVE_FRAMES 10
#define RARE_TIMER_VALUE 151
#define REPEAT_MAX_SKILL 400
#define REPEAT_MIN_COUNT 5
#define RETRY_COUNT 6

/* The table of the last twenty distances: speed is its change, smoothed. */
#define HISTORY_LAST 19
#define SPEED_SHIFT 3
#define FIRST_TIMER_COUNTER 6
#define LAST_TIMER_COUNTER 7

/* Plays one frame for a computer fighter. It looks at the match (threats, distance, results of the last attacks),
 * then decides whether to go on with the move script under way, defend, attack or move, and at last presses buttons,
 * which reach the fighter a few frames late to imitate reaction time. The decision is one large state machine:
 * "attack" and "start" turn to defense, "defend" and "follow" go on with the script, "idle" waits, "choose" picks an
 * attack and "finish" sends the buttons. */
void ai_update_cpu(Body *body)
{
    Body *other = body->opponent;
    int held = body->buttons_held;
    int pressed = body->buttons_pressed;
    int released = body->buttons_released;
    int side = body->side;
    Work *cpu = &g_ai_work[side];
    int unused_40 = 0;
    int unused_44 = 0;
    int other_held = other->buttons_held;
    int unused_52 = 0;
    int roll;

    cpu->decision_source = DECISION_NONE;
    cpu->move = body->move_number;
    if (cpu->character == SC_CHAR_MITSURUGI || cpu->character == SC_CHAR_SIEGFRIED ||
        cpu->character == SC_CHAR_NIGHTMARE) {
        unsigned int move = cpu->move;
        if (move >= STANCE_MOVE_FIRST && move <= STANCE_MOVE_LAST)
            cpu->special_stance = move;
        else if (move < STANCE_MOVE_FIRST)
            cpu->special_stance = 0;
    } else if (cpu->character == SC_CHAR_IVY) {
        cpu->special_stance = body->whip_extended;
    } else {
        cpu->special_stance = 0;
    }
    body->buttons_held = body->buttons_pressed = 0;
    /* What is the opponent doing? An attack stays a threat for the first 8 frames of its recovery. */
    cpu->opponent_move_uses = other->use_count[other->move_number];
    if (other->attack_phase > 0) {
        cpu->threat_phase = other->attack_phase;
        cpu->frames_since_threat = 0;
    } else {
        int left = other->attack_phase;
        int count = ++cpu->frames_since_threat;
        if (left == 0 || count >= MAX_QUEUED_ATTACKS)
            cpu->threat_phase = 0;
        else
            cpu->threat_phase = left;
    }
    if (cpu->threat_phase) {
        Move *move = other->attack;
        int kind;
        cpu->threat_flags = kind = move->flags & LOW_CODE_BITS;
        if ((kind & HEIGHT_BITS) == SC_HITS_LYING)
            cpu->threat_flags |= THREAT_MID;
    } else {
        cpu->threat_flags = 0;
    }
    {
        Matrix *from = &g_fighter_model_bones[side].now->body;
        Matrix *to = &g_fighter_model_bones[side].last->body;
        cpu->speed_x = cpu->speed_x * SPEED_KEEP + (from->x - to->x) * SPEED_NEW;
        cpu->speed_y = cpu->speed_y * SPEED_KEEP + (from->y - to->y) * SPEED_NEW;
        cpu->speed_z = cpu->speed_z * SPEED_KEEP + (from->z - to->z) * SPEED_NEW;
    }
    {
        int last, flags;
        int theirs = other->reaction;
        int mine = body->reaction;

        last = cpu->attack_result;
        flags = body->attack_phase ? RESULT_ATTACKING : 0;
        if (last != 0 || flags != 0)
            flags |= (mine != SC_REACTION_NONE && mine != SC_REACTION_GUARD ? RESULT_WAS_HIT : 0) |
                     (theirs != SC_REACTION_NONE ? RESULT_THEY_REACTED : 0) |
                     (mine == SC_REACTION_GUARD ? RESULT_GUARDED : 0);
        if ((last & RESULT_ATTACKING) && flags == 0 && theirs == SC_REACTION_NONE) {
            if (mine == SC_REACTION_NONE) {
                if (body->guard)
                    flags |= RESULT_GUARD_UP;
                else
                    flags |= RESULT_NOTHING;
            } else {
                flags |= RESULT_WAS_HIT;
            }
        }
        cpu->attack_result = flags;
        last = cpu->opponent_attack_result;
        flags = cpu->threat_phase ? RESULT_ATTACKING : 0;
        if (last != 0 || flags != 0)
            flags |=
                (theirs != SC_REACTION_NONE && theirs != SC_REACTION_GUARD ? RESULT_WAS_HIT : 0) |
                (mine != SC_REACTION_NONE ? RESULT_THEY_REACTED : 0) |
                (theirs == SC_REACTION_GUARD ? RESULT_GUARDED : 0);
        if ((last & RESULT_ATTACKING) && flags == 0 && mine == SC_REACTION_NONE) {
            if (theirs == SC_REACTION_NONE) {
                if (other->guard)
                    flags |= RESULT_GUARD_UP;
                else
                    flags |= RESULT_NOTHING;
            } else {
                flags |= RESULT_WAS_HIT;
            }
        }
        cpu->opponent_attack_result = flags;
    }
    /* The distance, the ground around the fighter and the chance to guard. */
    cpu->distance = g_fighter_distance * SC_MILLI;
    roll = rand_lfsr();
    if ((roll ^ ROLL_BITS) > cpu->react_threshold - NOTICE_MARGIN)
        roll = ai_probe_ground_around(body, cpu);
    if ((cpu->skill < NOTICE_SKILL && cpu->guard_chance > NOTICE_CHANCE &&
         cpu->threat_phase == 0) ||
        cpu->skill > NOTICE_SKILL ||
        (rand_lfsr() & SC_ROLL_512) < cpu->skill + cpu->peak_guard_chance / CHANCE_TO_ROLL) {
        cpu->guard_chance = ai_calc_guard_chance(body, cpu);
    } else {
        if (roll == 0 && cpu->script == 0 && body->lying &&
            rand_lfsr() + RISE_ROLL_BONUS < cpu->react_threshold) {
            cpu->hold_buttons = 0;
            if (cpu->pause_frames <= 0)
                cpu->pause_frames = 2;
        }
        if (cpu->skill < SLOW_SKILL && body->attack_phase && other->reaction) {
            int extra = ((rand_lfsr() & SC_ROLL_64) - cpu->skill) / SLOW_PAUSE_SHARE;
            cpu->pause_frames += extra + SLOW_PAUSE_FRAMES;
        }
    }
    if (other->move_header->attack_index == NO_ATTACK && cpu->threat_phase == 0)
        cpu->peak_guard_chance = 0;
    else if (cpu->peak_guard_chance < cpu->guard_chance)
        cpu->peak_guard_chance = cpu->guard_chance;
    cpu->life = body->life;
    cpu->opponent_life = other->life;
    cpu->clock_seconds = g_match_clock_seconds;
    ai_adapt_habits(body, cpu);
    if (cpu->last_reaction == 0 && body->reaction && body->airborne) {
        ai_end_move_script(body, cpu);
        cpu->hold_buttons = 0;
        cpu->hold_time = 0.0f;
        ai_clear_input_history(cpu);
    }
    cpu->turn_buttons = SC_PAD_RIGHT;
    cpu->block_buttons = SC_PAD_LEFT;
    /* A long demo fight gets less careful, so that it ends. */
    if (cpu->side && g_system_demo_kind && g_system_mode_time > DEMO_GIVE_IN_TIME) {
        if (cpu->base_guard_rate > DEMO_LOW_RATE)
            cpu->base_guard_rate--;
        if (cpu->base_aggression > DEMO_LOW_RATE)
            cpu->base_aggression--;
        cpu->guard_rate = cpu->base_guard_rate;
        cpu->aggression = cpu->base_aggression;
        cpu->opening_count = 0;
        cpu->skill_bonus = 0;
    }
    /* The opponent is beaten: stay at full strength and play the win script. */
    if (other->ringout_phase >= SC_RINGOUT_FALLING || cpu->opponent_life <= 0) {
        if (cpu->opponent_life <= 0 && cpu->life > VICTORY_LIFE)
            cpu->won_easily = 0;
        if (!cpu->victory_delay) {
            cpu->victory_delay = rand() - VICTORY_DELAY_BIAS;
            if (other->ringout_phase >= SC_RINGOUT_FALLING)
                cpu->victory_delay = NO_VICTORY;
            cpu->skill = cpu->base_skill = VICTORY_SKILL;
            cpu->guard_rate = cpu->base_guard_rate = VICTORY_RATE;
            cpu->aggression = cpu->base_aggression = VICTORY_RATE;
            cpu->react_threshold = cpu->base_react_threshold = VICTORY_REACT_THRESHOLD;
        }
        if (cpu->victory_delay <= 0 && cpu->victory_delay != NO_VICTORY && cpu->script == 0 &&
            cpu->edge_probe[0] == 0) {
            unsigned short *code = g_ai_win_script_table[body->move_family];
            if (code != 0) {
                if ((other->lying != 0 && !(other->life > 0.0f)) ||
                    other->ringout_phase >= SC_RINGOUT_FALLING) {
                    if (body->move_number == 0) {
                        ai_clear_input_history(cpu);
                        ai_set_move_script(body, cpu, code);
                    } else {
                        body->buttons_held = SC_BTN_GUARD;
                    }
                }
            }
        } else if (cpu->edge_probe[0]) {
            body->buttons_held |= SC_PAD_LEFT;
        }
    }
    if (cpu->opponent_life <= 0 && cpu->life > TAUNT_LIFE)
        cpu->won_easily = 1;
    {
        int unused_60, unused_64;
        unsigned int low, high, skill, power, calm, peak, reach;
        int state;

        state = body->reaction;
        low = cpu->guard_chance_low;
        high = cpu->guard_chance_high;
        power = cpu->guard_chance;
        skill = cpu->guard_threshold;
        peak = cpu->peak_guard_chance;
        calm = cpu->skill;
        reach = cpu->opponent_move_uses;
        /* Count down the waits. */
        if (cpu->decision_cooldown > 0)
            cpu->decision_cooldown--;
        else
            cpu->decision_cooldown = 0;
        if (cpu->hold_time > 0.0f) {
            int theirs = other->reaction;
            if (theirs == SC_REACTION_GUARD || theirs == SC_REACTION_IMPACT_4 ||
                theirs == SC_REACTION_IMPACT_3)
                if ((rand_lfsr() & SC_ROLL_4096) < cpu->aggression)
                    cpu->hold_time -= body->motion_rate * 2.0f;
            cpu->hold_time -= body->motion_rate;
        } else if (cpu->hold_time < 0.0f) {
            cpu->hold_time = 0.0f;
        }
        if (cpu->pause_frames > 0) {
            if (other->reaction == SC_REACTION_NONE) {
                int distance = cpu->distance;
                cpu->pause_frames -= (distance < cpu->opponent_reach + PAUSE_NEAR_MARGIN) +
                                     (abs(cpu->opponent_direction_signed) > 1) + 1;
            } else
                cpu->pause_frames -= PAUSE_REACTING_STEP;
        } else {
            cpu->pause_frames = 0;
        }
        {
            int time = g_match_fight_time.v;
            int move = body->move_number;

            time = (unsigned short)time;
            if (cpu->last_move != move) {
                cpu->last_move = move;
                cpu->last_move_time = time;
            } else {
                time -= cpu->last_move_time;
                if (time >= (int)(body->speed * STUCK_MOVE_FRAMES)) {
                    cpu->last_move_time = g_match_fight_time.v;
                    cpu->last_move = -1;
                    cpu->decision_source = DECISION_STUCK;
                    cpu->hold_time = 0.0f;
                    cpu->pause_frames = 0;
                    ai_set_move_script(body, cpu, g_ai_script_baka_end);
                }
            }
        }
        /* React to moves the opponent repeats: run away, duck, or strike back. */
        if (calm + reach > REPEAT_SCORE &&
            (rand_lfsr() & SC_ROLL_512) < reach * REPEAT_USE_SCALE + calm) {
            if (other->move_family == SC_CHAR_YOSHIMITSU) {
                if (other->airborne && cpu->distance_speed < 0 &&
                    cpu->distance < YOSHIMITSU_RUN_DISTANCE) {
                    if (cpu->distance < YOSHIMITSU_STRIKE_DISTANCE) {
                        if (0) /* SHC regalloc barrier */
                            ;
                        goto attack;
                    }
                    if (power > YOSHIMITSU_STRIKE_CHANCE) {
                        if (0) /* SHC regalloc barrier */
                            ;
                        goto attack;
                    }
                    if (cpu->script == 0) {
                        if (cpu->victory_delay == 0)
                            ai_start_move_script(body, cpu, g_ai_script_yoshimitsu_back_run);
                        goto defend;
                    }
                }
            }
            if (power < GUARD_RUN_CHANCE)
                if (cpu->distance < cpu->opponent_reach + GUARD_RUN_MARGIN) {
                    int height = other->move_header->attack_index;
                    int grounded = 0;

                    if (height != NO_ATTACK && height < FIRST_NO_HEIGHT) {
                        grounded = 1;
                    }

                    if (grounded == 0 && cpu->script == 0 && body->reaction == SC_REACTION_GUARD &&
                        body->crouching == 0 && body->airborne == 0) {
                        if (other->move_family == SC_CHAR_YOSHIMITSU && other->airborne)
                            ai_start_move_script(body, cpu, g_ai_script_escape_back_run);
                        else
                            ai_start_move_script(body, cpu, g_ai_script_guard_back_run);
                        if (0) /* SHC regalloc barrier */
                            ;
                        goto defend;
                    }
                    if (cpu->threat_phase != 0 && (cpu->threat_flags & BODY_HITS) == 1 &&
                        (other->attack_swing & HORIZONTAL_OR_STRAIGHT) != 0 &&
                        (rand_lfsr() & SC_ROLL_16) + abs(cpu->opponent_direction_signed) / 2 <
                            (calm >> DUCK_SKILL_SHIFT) + reach) {
                        if (body->crouching == 0 && body->airborne == 0 && body->is_running == 0) {
                            if (cpu->distance < cpu->opponent_reach + DUCK_MARGIN &&
                                body->move_number <= 2) {
                                if (cpu->threat_flags & SC_HITS_ACTIVE_ONLY) {
                                    if (calm > CATCH_SKILL ||
                                        rand_lfsr() > cpu->react_threshold + CATCH_ROLL_MARGIN) {
                                        unsigned short *code = g_ai_script_nage_nuke;
                                        ai_set_move_script(body, cpu, code);
                                    }
                                } else if ((int)other->last_frame <
                                           other->attack->start_frame + DUCK_LATE_FRAMES) {
                                    ai_set_move_script(body, cpu, g_ai_script_sit_down);
                                } else {
                                    cpu->hold_buttons = SC_BTN_GUARD;
                                    body->buttons_held |= SC_BTN_GUARD;
                                    goto strike;
                                }
                            }
                        } else if (body->crouching != 0) {
                            cpu->hold_buttons = SC_PAD_DOWN;
                            body->buttons_held |= SC_PAD_DOWN;
                        strike:
                            if (cpu->threat_phase > 0) {
                                if (cpu->script == 0)
                                    goto attack;
                                if (0) /* SHC regalloc barrier */
                                    ;
                                if (cpu->script_kind > 2)
                                    goto attack;
                            }
                        }
                    }
                }
        }
        if (body->guard != 0) {
            if (!cpu->guard_chosen) {
                low = low - (low >> 2);
                high -= high >> 2;
                skill -= skill >> 2;
                if (other->reaction == SC_REACTION_GUARD && reach > 2) {
                    if ((cpu->distance > cpu->opponent_reach - CLOSE_IN_MARGIN ||
                         (other->attack_swing & SC_SWING_HORIZONTAL) == 0))
                        cpu->mode = 1;
                }
            }
        }
        if (!cpu->pause_frames && !cpu->hold_time && body->reaction == SC_REACTION_NONE) {
            if ((rand_lfsr() & SC_ROLL_64) < cpu->skill && cpu->guard_chosen != 0 &&
                cpu->mode == 1 && cpu->script != 0 && cpu->script_kind >= FIRST_ATTACK_KIND &&
                ((cpu->script_heights & LOW_AND_UNBLOCKABLE) == 0 ||
                 cpu->distance > cpu->reach - SCRIPT_REACH_MARGIN))
                goto engage;
            if (!cpu->opponent_direction_signed && !cpu->script && cpu->threat_phase != 0 &&
                (other->attack_swing & SC_SWING_HORIZONTAL) == 0 &&
                cpu->distance < cpu->opponent_reach + ENGAGE_MARGIN) {
            engage:
                if (power > low && power < high) {
                    if (calm > ENGAGE_SKILL ||
                        (calm > ENGAGE_ROLL_SKILL && (rand_lfsr() & SC_ROLL_128) < calm)) {
                        cpu->mode = 1;
                        goto attack;
                    }
                } else if (reach > ENGAGE_USES - (calm >> ENGAGE_SKILL_SHIFT)) {
                    int choice = (cpu->edge_probe[1] || cpu->edge_probe[2]) +
                                 (cpu->edge_probe[4] || cpu->edge_probe[5]) * 2;

                    if (choice == 0)
                        choice = (rand_lfsr() & 1) + 1;
                    if (cpu->move)
                        choice = STRIKE_BACK;
                    switch (choice) {
                    case 1:
                        if (other->on_right_side)
                            ai_set_move_script(body, cpu, g_ai_script_run_temae_yoke);
                        else
                            ai_set_move_script(body, cpu, g_ai_script_run_oku_yoke);
                        break;
                    case 2:
                        if (other->on_right_side)
                            ai_set_move_script(body, cpu, g_ai_script_run_oku_yoke);
                        else
                            ai_set_move_script(body, cpu, g_ai_script_run_temae_yoke);
                        break;
                    case STRIKE_BACK:
                        goto attack;
                    }
                }
            }
        }
        if ((cpu->script == 0 || cpu->script_interruptible != 0) &&
            (state == 1 || state == -1 ||
             (cpu->decision_cooldown == 0 && (cpu->threat_flags & 128) == 0 &&
              (peak > PEAK_SURE || (peak > high && (rand_lfsr() & SC_ROLL_4096) <
                                                       (reach << PEAK_REACH_SHIFT) + skill))))) {
            if (cpu->pause_frames > 0)
                goto attack;
            if (body->guard) {
                if (cpu->guard_chosen == 0)
                    goto attack;
                if (0) /* SHC regalloc barrier */
                    if (cpu->side)
                        ;
                if (rand_lfsr() + ROLL_BONUS > skill)
                    goto defend;
                goto attack;
            } else {
                while (0) /* SHC regalloc barrier */
                    ;
                if (other->unk_7CA0 == 0 && rand_lfsr() >= cpu->react_threshold - REACT_ROLL_MARGIN)
                    goto attack;
                goto idle;
            }
        }
    defend:
        if (cpu->script != 0) {
            {
                unsigned int phase = cpu->script_kind;
                unsigned int mean = (cpu->guard_chance + peak) >> 1;

                if (!cpu->decision_cooldown && phase > 2 && phase != 6 && phase != 3 &&
                    (phase < 4 || cpu->script_level >= 2) && other->unk_7CA0 == 0 && mean >= low &&
                    ((rand_lfsr() / 2) & 32767) + mean >= skill - high + mean)
                    goto attack;
            }
        follow:
            ai_run_move_script(body, cpu);
            if (cpu->script == 0) {
                if (cpu->script_kind < FIRST_ATTACK_KIND) {

                    cpu->hold_buttons = cpu->script_input;

                    body->buttons_held = cpu->hold_buttons;

                    if ((rand_lfsr() & SC_ROLL_64) < calm)
                        cpu->mode = 2;
                }
                goto idle;
            }
            if (0) /* SHC regalloc barrier */
                ;
            if (cpu->script_kind == 0 && body->is_running)
                ai_think_punish(body, cpu);
            if (cpu->script_op == AI_WORD_REPEAT && cpu->counters[0] > 0)
                goto repeat;
            if (cpu->script == 0)
                goto idle;
            if (0) /* SHC regalloc barrier */
                ;
            goto finish;
        } else {
            unsigned int mean = (cpu->guard_chance * MEAN_WEIGHT + peak) >> 2;

            if (!cpu->decision_cooldown && body->guard) {
                if (cpu->pause_frames > 0) {
                    if (0) /* SHC regalloc barrier */
                        ;
                    goto attack;
                }
                if (mean > low)
                    goto attack;
            }
            if ((cpu->hold_time <= 0.0f || mean >= high) && other->unk_7CA0 == 0 && mean >= low &&
                ((rand_lfsr() / 2) & 32767) + mean >= skill)
                goto press;
        }
    idle:
        if (cpu->script_kind == 2)
            body->buttons_held |= cpu->hold_buttons;
        if (cpu->hold_time > 0.0f) {
            if ((cpu->hold_buttons & SC_BTN_GUARD) && cpu->guard_chosen != 0) {
                if (0) /* SHC regalloc barrier */
                    if (cpu->side)
                        ;
                if (rand_lfsr() + ROLL_BONUS > skill) {
                    cpu->hold_time = 0.0f;
                    cpu->hold_buttons = 0;
                    goto choose;
                }
            } else {
                cpu->hold_time -= body->motion_rate;
                body->buttons_held = cpu->hold_buttons;
                goto finish;
            }
        }
        if (cpu->script_op == AI_WORD_REPEAT && cpu->counters[0] > 0) {
        again:
            if (cpu->distance > cpu->opponent_reach + SAFE_MARGIN) {
                cpu->counters[0] = 0;
                cpu->hold_time = 0.0f;
                cpu->hold_buttons = 0;
                goto choose;
            }
        repeat:
            if (ai_think_movement(body, cpu) != 0)
                goto choose;
            if (cpu->script != 0)
                goto finish;
            if (0) /* SHC regalloc barrier */
                ;
            cpu->counters[0]--;
            goto finish;
        }
        {
            int unused_100;
            int chance = ai_get_aggression(cpu);

            if (body->lying && cpu->skill < LYING_SKILL)
                chance += chance >> 1;
            if (cpu->pause_frames > 0) {
                if (0) /* SHC regalloc barrier */
                    ;
                goto finish;
            }
            if (body->attack_phase &&
                body->early_end_frame - (int)body->last_frame >= LATE_IN_MOVE_FRAMES &&
                body->move_number != MOVE_LYING_HIT)
                goto finish;
            while (0) /* SHC regalloc barrier */
                ;
            if ((rand_lfsr() & SC_ROLL_4096) < chance ||
                (syTmrGenGetCount() & SC_ROLL_8192) == RARE_TIMER_VALUE) {
                RepeatTable table;
                Repeat *repeat;

                table = g_ai_idle_params_by_level;

                repeat = &table.entries[cpu->personality];
                if (0) /* SHC regalloc barrier */
                    ;
                while (0) /* SHC regalloc barrier */
                    side = 0;
                if (calm < REPEAT_MAX_SKILL && !cpu->threat_phase && cpu->distance < cpu->reach &&
                    (syTmrGenGetCount() & SC_ROLL_1024) >= repeat->chance) {
                    cpu->hold_time = 0.0f;
                    cpu->pause_frames = 0;
                    ai_set_move_script(body, cpu, g_ai_script_baka_end);
                    cpu->counters[0] = (syTmrGenGetCount() & repeat->mask) + REPEAT_MIN_COUNT;
                    goto again;
                }
            } else {
                goto finish;
            }
        }
    choose:
        switch (ai_think_attack(body, cpu)) {
        case 2:
            if (cpu->decision_cooldown == 0)
                goto start;
            goto begin;
        case 1:
            goto begin;
        default:
            goto finish;
        }
    press:
        if (cpu->decision_cooldown) {
            if (cpu->pause_frames > 0) {
                if (0) /* SHC regalloc barrier */
                    ;
                goto finish;
            }
            if (cpu->hold_time <= 0.0f)
                goto idle;
            goto finish;
        }
    attack:
        if (0) /* SHC regalloc barrier */
            ;
        if (cpu->script != 0) {
            int unused_100;
            unsigned int phase = cpu->script_kind;

            if (phase <= 2 || phase == 3)
                goto follow;
            ai_end_move_script(body, cpu);
        }
        if (body->guard) {
            cpu->pause_frames--;
        } else {
            cpu->pause_frames = 0;
            cpu->decision_cooldown = 0;
        }
    start:
        switch (ai_think_defense(body, cpu)) {
        case 1:
        begin:
            cpu->counters[0] = RETRY_COUNT;
            cpu->script = 0;
            cpu->hold_time = 0.0f;
            cpu->pause_frames = 0;
            ai_think_movement(body, cpu);
            break;
        case 3:
            ai_run_move_script(body, cpu);
            if (cpu->script != 0)
                break;
            if (0) /* SHC regalloc barrier */
                ;
            cpu->hold_buttons = cpu->script_input;
        case 2:
            ai_think_attack(body, cpu);
            break;
        }
    finish : {
        unsigned int changed = cpu->last_held;
        unsigned int now = body->buttons_held;
        unsigned int down, up;
        Buttons *slot;

        prefetch(cpu->input_queue);
        changed ^= now;
        down = changed & now;
        up = changed & ~now;
        slot = &cpu->input_queue[cpu->input_delay];
        slot->held = now;
        slot->pressed = down;
        slot->released = up;
        cpu->last_held = now;
    }
        {
            Buttons *slot = cpu->input_queue;

            body->buttons_held = slot->held;
            body->buttons_pressed = slot->pressed;
            body->buttons_released = slot->released;
        }
    }
    {
        int i;
        for (i = 0; i < cpu->input_delay; i++)
            cpu->input_queue[i] = cpu->input_queue[i + 1];
    }
    {
        int i, unused_64, unused_68;
        Matrix *part = (Matrix *)g_fighter_model_bones[other->side].now;
        short *out = cpu->opponent_joints;

        for (i = 0; i <= HISTORY_LAST; i++) {
            out[0] = part->x * SC_MILLI;
            out[1] = part->z * SC_MILLI;
            part++;
            out += 2;
        }
    }
    {
        int before = cpu->last_distance;
        int now = g_fighter_distance * SC_MILLI;
        int speed = cpu->distance_speed;

        cpu->last_distance = now;
        cpu->distance_speed = ((now - before) >> SPEED_SHIFT) - (speed >> SPEED_SHIFT) + speed;
    }
    cpu->last_reaction = body->reaction;
    {
        int value, i;

        for (i = FIRST_TIMER_COUNTER; i <= LAST_TIMER_COUNTER; i++) {
            value = cpu->registers[i];
            if (value != 0) {
                if (value < 0)
                    value++;
                else if (value > 0)
                    value--;
                cpu->registers[i] = value;
            }
        }
    }
}


void ai_update(Body *body)
{
    if (g_cmdlist_demo_state.low >= 1u) {
        if (body->side == g_system_pause_player)
            cmdlist_update_demo_player(body);
        else
            ai_update_practice_dummy(body);
    } else {
        if (body->ai_behavior == SC_DUMMY_OFF)
            ai_update_cpu(body);
        else
            ai_update_practice_dummy(body);
    }
}


/* The counter of guard impacts in a row slides in, stands and slides out. burst_slide runs from 0 to 30000. */
#define SLIDE_IN_END 10000
#define SLIDE_STAND_END 20000
#define SLIDE_OUT_END 30000
#define SLIDE_IN_STEP 555
#define SLIDE_STAND_STEP 208
#define SLIDE_OUT_STEP 833
#define SLIDE_TO_TURNS 0.000025f
#define SLIDE_OUT_X 1.25f
#define SLIDE_OUT_SWING 0.25f
#define SLIDE_SCALE 160.0f
#define SCREEN_RIGHT 640.0f
#define COUNTER_Y 150.0f
#define COUNTER_ALPHA 255.0f

/* The hit counter slides in from the side, waits and slides out again. */
void practice_draw_burst_counter(void)
{
    int side = g_fighters[0].control_type ? 0 : 1;
    Body *player = &g_fighters[side];
    Work *record = &g_ai_work[side];
    float phase, x, left, angle;
    int hits;

    if (record->burst_count == 0 || (player->ai_behavior != SC_DUMMY_IMPACT_REPEL &&
                                     player->ai_behavior != SC_DUMMY_IMPACT_PARRY)) {
        record->draw_burst_counter = 0;
        record->burst_slide = 0;
        return;
    }
    if (g_system_paused == 0) {
        if (record->burst_slide < SLIDE_IN_END)
            record->burst_slide += SLIDE_IN_STEP;
        else if (record->burst_slide < SLIDE_STAND_END)
            record->burst_slide += SLIDE_STAND_STEP;
        else
            record->burst_slide += SLIDE_OUT_STEP;
        if (record->burst_slide > SLIDE_OUT_END) {
            record->draw_burst_counter = 0;
            record->burst_slide = 0;
            return;
        }
    }
    if (record->burst_slide < SLIDE_IN_END) {
        phase = math_sin_turns(record->burst_slide * SLIDE_TO_TURNS);
        x = phase;
    } else if (record->burst_slide < SLIDE_STAND_END) {
        phase = 1.0f;
        x = 1.0f;
    } else {
        angle = (record->burst_slide - SLIDE_STAND_END) * SLIDE_TO_TURNS;
        phase = math_sin_turns(angle + SC_QUARTER_TURN);
        x = SLIDE_OUT_X - phase * SLIDE_OUT_SWING;
    }
    hits = record->burst_count;
    if (side == 0)
        left = SCREEN_RIGHT - x * SLIDE_SCALE;
    else
        left = x * SLIDE_SCALE + 0.0f;
    text_reset();
    text_printf_centered(left, COUNTER_Y, g_practice_burst_counter_fmt,
                         (int)(phase * COUNTER_ALPHA), 10, hits);
}

#define ONEHAND(v)                                      \
    ((((v)->edge_probe[5] | (v)->edge_probe[4]) == 0) | \
     ((((v)->edge_probe[1] | (v)->edge_probe[2]) == 0) << 1))

/* The practice dummy. Common moves count from 4096. */
#define DEMO_STATE_SHIFT 16
#define SPEED_FRAMES_AHEAD 4
#define LEAST_DISTANCE 10
#define MAX_BURST_COUNT 0xFFFF
#define LOW_HIT_AND_GUARD 10
#define HIGH_HIT_AND_GUARD 17
#define COMMON_MOVES 4096
#define MOVE_LYING_FACE_DOWN 4097
#define ROLL_OVER_UP_A 4178
#define ROLL_OVER_UP_B 4179
#define LIE_DOWN_FACE_UP 4174
#define ROLL_OVER_DOWN_A 4176
#define ROLL_OVER_DOWN_B 4177
#define LIE_DOWN_FACE_DOWN 4175
#define LIE_DOWN_FRAMES 60
#define TIMER_FLOOR (-32767)
#define WAY_BOTH 3
#define RUN_NEAR_DISTANCE 1400
#define RUN_FAR_DISTANCE 4000
#define RUN_FORWARD_DISTANCE 1600
#define PROBE_FORWARD_LEFT 5
#define PROBE_BACK_LEFT 4
#define PROBE_BACK 3
#define RUN_CHANGE_RANGE 120
#define RUN_CHANGE_MIN 20
#define SCRIPT_VARIANTS 3
#define COMMON_CHOICES 8
#define COMMON_CHOICE_SHIFT 8
#define RARE_CHOICE_SHIFT 6
#define RARE_CHOICE_MASK 3
#define IMPACT_LEAD_FRAMES 4.0f
#define RARE_CHANCE 0.2f
#define THROW_MARGIN 1234

/* Plays one frame for the practice dummy. It keeps the same picture of the match as the computer player (threats,
 * distance, the opponent's joints), but instead of thinking it does what the practice menu asks: stand, crouch,
 * guard, jump, run around, repeat an attack or answer with Guard Impacts. It also counts chains of Guard Impacts for
 * the counter on the screen. */
void ai_update_practice_dummy(Body *body)
{
    CodeTable table;
    CodeTriple triple;
    int choices[5];
    Body *other;
    Work *cpu;
    int side;
    int state;
    unsigned int held;
    int last;
    unsigned short *code;

    table = g_practice_dummy_attack_scripts;
    other = body->opponent;
    side = body->side;
    cpu = &g_ai_work[side];
    held = 0;
    if ((unsigned short)g_cmdlist_demo_state.all >= 1u)
        state = g_cmdlist_demo_state.all >> DEMO_STATE_SHIFT;
    else
        state = body->ai_behavior;
    if (g_match_rule == SC_RULE_PRACTICE)
        if (g_battle_mode_work == 2)
            state = SC_DUMMY_KEEP_INPUT;
    last = cpu->last_held;
    cpu->opponent_move_uses = other->use_count[other->move_number];
    if (other->attack_phase > 0) {
        cpu->threat_phase = other->attack_phase;
        cpu->frames_since_threat = 0;
    } else {
        int left = other->attack_phase;
        int count = ++cpu->frames_since_threat;
        if (left == 0 || count >= MAX_QUEUED_ATTACKS)
            cpu->threat_phase = 0;
        else
            cpu->threat_phase = left;
    }
    if (cpu->threat_phase) {
        Move *move = other->attack;
        int kind;
        cpu->threat_flags = kind = move->flags & LOW_CODE_BITS;
        if ((kind & HEIGHT_BITS) == SC_HITS_LYING)
            cpu->threat_flags |= THREAT_MID;
    } else {
        cpu->threat_flags = 0;
    }
    {
        Matrix *from = &g_fighter_models[side].pose->body;
        Matrix *to = &g_fighter_models[side].last_pose->body;

        cpu->speed_x = cpu->speed_x * SPEED_KEEP + (from->x - to->x) * SPEED_NEW;
        cpu->speed_y = cpu->speed_y * SPEED_KEEP + (from->y - to->y) * SPEED_NEW;
        cpu->speed_z = cpu->speed_z * SPEED_KEEP + (from->z - to->z) * SPEED_NEW;
    }
    ai_probe_ground_around(body, cpu);
    cpu->guard_chance = ai_calc_guard_chance(body, cpu);
    {
        int distance =
            (int)(g_fighter_distance * SC_MILLI) + cpu->distance_speed * SPEED_FRAMES_AHEAD;

        if (distance < 0)
            distance = LEAST_DISTANCE;
        cpu->distance = distance;
    }
    /* Count the Guard Impacts traded in a row. */
    if (state != SC_DUMMY_IMPACT_REPEL && state != SC_DUMMY_IMPACT_PARRY) {
        cpu->burst_count = 0;
        cpu->burst_slide = 0;
        cpu->draw_burst_counter = 0;
    }
    if (body->reaction) {
        int now = body->reaction;

        if (now == SC_REACTION_IMPACT_3 || now == SC_REACTION_IMPACT_4) {
            int before = cpu->last_reaction;

            if (before != SC_REACTION_IMPACT_3) {
                if (before != SC_REACTION_IMPACT_4) {
                    if (cpu->burst_count < MAX_BURST_COUNT)
                        cpu->burst_count++;
                    cpu->burst_slide = 0;
                    cpu->draw_burst_counter = practice_draw_burst_counter;
                }
            }
        } else {
            cpu->burst_count = 0;
        }
    } else if (cpu->draw_burst_counter == 0) {
        if (cpu->special_stance || body->lying || body->is_running)
            cpu->burst_count = 0;
        else if ((!cpu->threat_phase || other->reaction == SC_REACTION_NONE) &&
                 (body->move_number == 0 || body->move_number == 1 || body->move_number == 3 ||
                  body->move_number == 2) &&
                 body->last_move_id == body->move_number)
            cpu->burst_count = 0;
    }
    if (other->reaction) {
        int now = other->reaction;

        if (now != SC_REACTION_IMPACT_3 && now != SC_REACTION_IMPACT_4) {
            cpu->burst_count = 0;
            cpu->burst_slide = 0;
            cpu->draw_burst_counter = 0;
        }
    }
    /* No script under way: do what the menu asks. */
    if (cpu->script == 0) {
        code = g_ai_script_kamae_kai;
        switch (state) {
        case SC_DUMMY_STAND:
            if (cmdlist_is_demo_playing() && (body->reaction || body->lying))
                break;
            if (body->lying)
                held = SC_BTN_GUARD;
            break;
        case SC_DUMMY_CROUCH:
            if (cmdlist_is_demo_playing() && (body->reaction || body->lying))
                break;
            if (body->reaction == SC_REACTION_NONE)
                held = SC_PAD_DOWN;
            if (body->lying || body->is_running)
                ai_start_move_script(body, cpu, g_ai_script_kamae_kai);
            break;
        case SC_DUMMY_GUARD:
            held = SC_BTN_GUARD;
            break;
        case SC_DUMMY_GUARD_ALL:
            held = SC_BTN_GUARD;
            if ((cpu->threat_flags & LOW_HIT_AND_GUARD) == SC_HITS_CROUCHING)
                held = (SC_PAD_DOWN | SC_BTN_GUARD);
            break;
        case SC_DUMMY_CROUCH_GUARD:
            held = (SC_PAD_DOWN | SC_BTN_GUARD);
            break;
        case SC_DUMMY_CROUCH_GUARD_ALL:
            held = (SC_PAD_DOWN | SC_BTN_GUARD);
            if ((cpu->threat_flags & HIGH_HIT_AND_GUARD) == SC_HITS_STANDING)
                held = SC_BTN_GUARD;
            break;
        case SC_DUMMY_DOWN_FACE_UP:
            if (body->lying) {
                int way;

                if (body->move_number + COMMON_MOVES == COMMON_MOVES) {
                    if (0)
                        ; /* SHC regalloc barrier */
                    break;
                }
                if (cmdlist_is_demo_playing())
                    break;
                if (body->move_number + COMMON_MOVES != MOVE_LYING_FACE_DOWN)
                    break;
                way = ONEHAND(cpu);
                switch (way) {
                case 0:
                case WAY_BOTH:
                    way = rand() & 1;
                    break;
                case 1:
                    while (0)
                        ; /* SHC regalloc barrier */
                    way = 0;
                    break;
                case 2:
                    way = 1;
                    break;
                }
                if (way)
                    fighter_force_move(body, ROLL_OVER_UP_A);
                else
                    fighter_force_move(body, ROLL_OVER_UP_B);
                cpu->dummy_timer = LIE_DOWN_FRAMES;
                cpu->draw_burst_counter = 0;
                if (1)
                    ; /* SHC regalloc barrier */
            } else if (cpu->dummy_timer <= 0 &&
                       (body->move_number == 2 || body->move_number == 0)) {
                fighter_force_move(body, LIE_DOWN_FACE_UP);
                cpu->dummy_timer = LIE_DOWN_FRAMES;
                cpu->draw_burst_counter = 0;
            } else {
                if (cpu->dummy_timer > TIMER_FLOOR)
                    cpu->dummy_timer--;
                if (cpu->dummy_timer < 0)
                    held = SC_BTN_GUARD;
            }
            break;
        case SC_DUMMY_DOWN_FACE_DOWN:
            if (body->lying) {
                int way;

                if (body->move_number + COMMON_MOVES == MOVE_LYING_FACE_DOWN) {
                    if (0)
                        ; /* SHC regalloc barrier */
                    break;
                }
                if (cmdlist_is_demo_playing())
                    break;
                if (body->move_number + COMMON_MOVES != COMMON_MOVES)
                    break;
                way = ONEHAND(cpu);
                switch (way) {
                case 0:
                case WAY_BOTH:
                    if (0)
                        ; /* SHC regalloc barrier */
                    way = rand() & 1;
                    if (0)
                        ; /* SHC regalloc barrier */
                    break;
                case 1:
                    way = 0;
                    break;
                case 2:
                    way = 1;
                    break;
                }
                if (way)
                    fighter_force_move(body, ROLL_OVER_DOWN_A);
                else
                    fighter_force_move(body, ROLL_OVER_DOWN_B);
                cpu->dummy_timer = LIE_DOWN_FRAMES;
                if (1)
                    ; /* SHC regalloc barrier */
            } else if (cpu->dummy_timer <= 0 &&
                       (body->move_number == 2 || body->move_number == 0)) {
                fighter_force_move(body, LIE_DOWN_FACE_DOWN);
                cpu->dummy_timer = LIE_DOWN_FRAMES;
            } else {
                if (cpu->dummy_timer > TIMER_FLOOR)
                    cpu->dummy_timer--;
                if (0)
                    held = cpu->threat_flags & 16; /* SHC regalloc barrier */
                if (cpu->dummy_timer < 0)
                    held = SC_BTN_GUARD;
            }
            break;
        case SC_DUMMY_JUMP:
            if (cmdlist_is_demo_playing() && (body->reaction || body->lying))
                break;
            if (body->reaction == SC_REACTION_NONE)
                held = (SC_PAD_UP | SC_BTN_GUARD);
            else
                held = SC_BTN_GUARD;
            break;
        case SC_DUMMY_JUMP_FORWARD:
            if (body->reaction == SC_REACTION_NONE)
                held = (SC_PAD_UP_RIGHT | SC_BTN_GUARD);
            else
                held = SC_BTN_GUARD;
            break;
        case SC_DUMMY_JUMP_BACK:
            if (body->reaction == SC_REACTION_NONE)
                held = (SC_PAD_UP_LEFT | SC_BTN_GUARD);
            else
                held = SC_BTN_GUARD;
            break;
        case SC_DUMMY_RUN_INSIDE:
            if (other->on_right_side)
                goto right;
        left:
            if (body->lying) {
                held = SC_BTN_GUARD;
            } else if (cpu->distance < RUN_NEAR_DISTANCE) {
                body->buttons_held = last = 0;
                ai_start_move_script(body, cpu, g_ai_script_practice_run_back_b);
                held = body->buttons_held;
            } else if (cpu->distance > RUN_FAR_DISTANCE) {
                held = SC_PAD_UP_RIGHT;
            } else {
                held = SC_PAD_UP;
            }
            break;
        case SC_DUMMY_RUN_OUTSIDE:
            if (other->on_right_side)
                goto left;
        right:
            if (body->lying) {
                held = SC_BTN_GUARD;
            } else if (body->is_running) {
                if (cpu->distance < RUN_NEAR_DISTANCE) {
                    body->buttons_held = last;
                    ai_start_move_script(body, cpu, g_ai_script_practice_run_back_a);
                    held = body->buttons_held;
                } else if (cpu->distance > RUN_FAR_DISTANCE) {
                    held = SC_PAD_DOWN_RIGHT;
                } else {
                    held = SC_PAD_DOWN;
                }
            } else {
                ai_start_move_script(body, cpu, g_ai_script_practice_run_t);
            }
            break;
        case SC_DUMMY_RUN_RANDOM:
            if (body->lying) {
                cpu->dummy_timer = 0;
                held = SC_BTN_GUARD;
            } else if (body->is_running) {
                int count;
                int *next;

                if (cpu->dummy_timer-- <= 0) {
                pick:
                    next = choices;
                    count = 0;
                    if (cpu->edge_probe[0] == 0 && cpu->opponent_direction == 0)
                        if (cpu->distance > RUN_NEAR_DISTANCE) {
                            *next++ = SC_PAD_RIGHT;
                            count++;
                        }
                    if (cpu->edge_probe[PROBE_BACK] == 0 && cpu->opponent_direction != PROBE_BACK) {
                        *next++ = SC_PAD_LEFT;
                        count++;
                    }
                    if (cpu->edge_probe[1] == 0 && cpu->opponent_direction != 1) {
                        *next++ = SC_PAD_UP_RIGHT;
                        count++;
                    }
                    if (cpu->edge_probe[1] == 0 && cpu->edge_probe[2] == 0 &&
                        cpu->opponent_direction != 1) {
                        *next++ = SC_PAD_UP;
                        count++;
                    }
                    if (cpu->edge_probe[2] == 0 && cpu->opponent_direction != 2) {
                        *next++ = SC_PAD_UP_LEFT;
                        count++;
                    }
                    if (cpu->edge_probe[PROBE_FORWARD_LEFT] == 0 &&
                        cpu->opponent_direction != PROBE_FORWARD_LEFT) {
                        *next++ = SC_PAD_DOWN_RIGHT;
                        count++;
                    }
                    if (cpu->edge_probe[PROBE_FORWARD_LEFT] == 0 &&
                        cpu->edge_probe[PROBE_BACK_LEFT] == 0 &&
                        cpu->opponent_direction != PROBE_FORWARD_LEFT) {
                        *next++ = SC_PAD_DOWN;
                        count += 1;
                    }
                    if (cpu->edge_probe[PROBE_BACK_LEFT] == 0 &&
                        cpu->opponent_direction != PROBE_BACK_LEFT) {
                        *next++ = SC_PAD_DOWN_LEFT;
                        count++;
                    }
                    held = choices[rand() % count];
                    cpu->script_input = held;
                    cpu->dummy_timer =
                        (syTmrGenGetCount() ^ rand_lfsr()) % RUN_CHANGE_RANGE + RUN_CHANGE_MIN;
                } else {
                    held = cpu->script_input;
                    switch (held) {
                    case SC_PAD_RIGHT:
                        if (cpu->edge_probe[0] || cpu->distance < RUN_FORWARD_DISTANCE)
                            goto pick;
                        break;
                    case SC_PAD_UP_RIGHT:
                        if (cpu->edge_probe[1] || cpu->distance < RUN_NEAR_DISTANCE)
                            goto pick;
                        break;
                    case SC_PAD_UP:
                        if (cpu->edge_probe[1] | cpu->edge_probe[2])
                            goto pick;
                        break;
                    case SC_PAD_UP_LEFT:
                        if (cpu->edge_probe[2])
                            goto pick;
                        break;
                    case SC_PAD_LEFT:
                        if (cpu->edge_probe[3])
                            goto pick;
                        break;
                    case SC_PAD_DOWN_LEFT:
                        if (cpu->edge_probe[4])
                            goto pick;
                        break;
                    case SC_PAD_DOWN:
                        if (cpu->edge_probe[4] | cpu->edge_probe[5])
                            goto pick;
                        break;
                    case SC_PAD_DOWN_RIGHT:
                        if (cpu->edge_probe[PROBE_FORWARD_LEFT] ||
                            cpu->distance < RUN_NEAR_DISTANCE)
                            goto pick;
                        break;
                    }
                }
            } else {
                triple = g_practice_dummy_random_scripts;
                ai_start_move_script(body, cpu, triple.a[rand() % SCRIPT_VARIANTS]);
                cpu->dummy_timer = 0;
            }
            break;
        case SC_DUMMY_ATTACK_A:
            if (body->reaction == SC_REACTION_NONE &&
                (body->move_number == 0 || body->move_number == 2))
                ai_start_move_script(body, cpu, g_ai_script_practice_a);
            else if (body->lying || body->is_running)
                ai_start_move_script(body, cpu, g_ai_script_kamae_kai);
            break;
        case SC_DUMMY_ATTACK_B:
            if (body->reaction == SC_REACTION_NONE &&
                (body->move_number == 0 || body->move_number == 2))
                ai_start_move_script(body, cpu, g_ai_script_practice_b);
            else if (body->lying || body->is_running)
                ai_start_move_script(body, cpu, g_ai_script_kamae_kai);
            break;
        case SC_DUMMY_KICK:
            if (body->reaction == SC_REACTION_NONE &&
                (body->move_number == 0 || body->move_number == 2))
                ai_start_move_script(body, cpu, g_ai_script_practice_k);
            else if (body->lying || body->is_running)
                ai_start_move_script(body, cpu, g_ai_script_kamae_kai);
            break;
        case SC_DUMMY_STAB:
            if (body->reaction == SC_REACTION_NONE &&
                (body->move_number == 0 || body->move_number == 2))
                ai_start_move_script(body, cpu, g_ai_script_practice_tsuki);
            else if (body->lying || body->is_running)
                ai_start_move_script(body, cpu, g_ai_script_kamae_kai);
            break;
        case SC_DUMMY_THROW:
            if (body->reaction == SC_REACTION_NONE &&
                (body->move_number == 0 || body->move_number == 2))
                ai_start_move_script(body, cpu, g_ai_script_a_nage);
            else if (body->lying || body->is_running)
                ai_start_move_script(body, cpu, g_ai_script_kamae_kai);
            break;
        case SC_DUMMY_IMPACT_REPEL:
            if (body->lying) {
                ai_start_move_script(body, cpu, g_ai_script_kamae_kai);
            } else {
                int now = other->reaction;

                if (now == SC_REACTION_IMPACT_3 || now == SC_REACTION_IMPACT_4) {
                    if (!cpu->demo_wait)
                        ai_start_move_script(body, cpu,
                                             table.a[(rand() >> COMMON_CHOICE_SHIFT) & 7]);
                    else
                        ai_start_move_script(
                            body, cpu,
                            table.a[((rand() >> RARE_CHOICE_SHIFT) & RARE_CHOICE_MASK) +
                                    COMMON_CHOICES]);
                } else {
                    Move *move = other->attack;

                    if (cpu->threat_phase)
                        if (move->start_frame - other->last_frame <
                            -(float)body->side + IMPACT_LEAD_FRAMES) {
                            unsigned short *code;

                            if (code = g_ai_script_impact_up, body->crouching == 0) {
                                if (cpu->threat_flags & SC_HITS_GUARD_CROUCHING) {
                                    code = g_ai_script_impact_down;
                                    cpu->demo_wait = 1;
                                } else {
                                    cpu->demo_wait = 0;
                                }
                            } else {
                                if (cpu->threat_flags & SC_HITS_GUARD_STANDING) {
                                    cpu->demo_wait = 0;
                                } else {
                                    code = g_ai_script_impact_down;
                                    cpu->demo_wait = 1;
                                }
                            }
                            if (code)
                                ai_start_move_script(body, cpu, code);
                        }
                    if (0)
                        rand_lfsr(); /* SHC regalloc barrier */
                }
            }
            if (0)
                ; /* SHC regalloc barrier */
            break;
        case SC_DUMMY_IMPACT_PARRY:
            if (body->lying) {
                ai_start_move_script(body, cpu, g_ai_script_kamae_kai);
            } else {
                int now = other->reaction;

                if (now == SC_REACTION_IMPACT_3 || now == SC_REACTION_IMPACT_4) {
                    if (abs(cpu->opponent_direction_signed) > 1) {
                        ai_start_move_script(body, cpu, g_ai_script_practice_a);
                    } else if (!cpu->demo_wait) {
                        if (rand_lfsr_unit() < RARE_CHANCE) {
                            if ((rand() & SC_RAND_MAX) * (1.0f / SC_RAND_MAX_F) < 0.5f)
                                ai_start_move_script(body, cpu, g_ai_script_a_nage);
                            else
                                ai_start_move_script(body, cpu, g_ai_script_b_nage);
                        } else {
                            ai_start_move_script(body, cpu,
                                                 table.a[(rand() >> COMMON_CHOICE_SHIFT) & 7]);
                        }
                    } else {
                        ai_start_move_script(
                            body, cpu,
                            table.a[((rand() >> RARE_CHOICE_SHIFT) & RARE_CHOICE_MASK) +
                                    COMMON_CHOICES]);
                    }
                } else {
                    Move *move = other->attack;

                    if (cpu->threat_phase)
                        if (move->start_frame - other->last_frame <
                            -(float)body->side + IMPACT_LEAD_FRAMES) {
                            unsigned short *code;

                            if (code = g_ai_script_inashi_up, body->crouching == 0) {
                                if (cpu->threat_flags & SC_HITS_GUARD_CROUCHING) {
                                    code = g_ai_script_inashi_down;
                                    cpu->demo_wait = 1;
                                } else {
                                    cpu->demo_wait = 0;
                                }
                            } else {
                                if (cpu->threat_flags & SC_HITS_GUARD_STANDING) {
                                    cpu->demo_wait = 0;
                                } else {
                                    code = g_ai_script_inashi_down;
                                    cpu->demo_wait = 1;
                                }
                            }
                            if (code)
                                ai_start_move_script(body, cpu, code);
                        }
                }
            }
            break;
        case SC_DUMMY_SCRIPT_WB:
            if (body->reaction == SC_REACTION_NONE &&
                (body->move_number == 0 || body->move_number == 2)) {
                if (cpu->distance <= cpu->reach + THROW_MARGIN &&
                    other->reaction == SC_REACTION_NONE && other->lying == 0)
                    ai_start_move_script(body, cpu, g_ai_script_practice_wb);
                else if (cpu->distance > cpu->reach + THROW_MARGIN)
                    ai_start_move_script(body, cpu, g_ai_script_run_guard_forward);
            } else if (body->lying || body->is_running) {
                ai_start_move_script(body, cpu, g_ai_script_kamae_kai);
            }
            break;
        case SC_DUMMY_IDLE:
            held = 0;
            break;
        case SC_DUMMY_KEEP_INPUT:
            held = body->buttons_held;
            break;
        }
    } else {
        body->buttons_held = 0;
        ai_run_move_script(body, cpu);
        held = body->buttons_held;
        if (cpu->script == 0 && cpu->script_kind == 0)
            held = cpu->script_input;
    }
    {
        /* Turn the held buttons into presses and releases. */
        last ^= held;
        if (0)
            last = last + last; /* SHC regalloc barrier */
        body->buttons_held = held;
        cpu->last_held = held;
        body->buttons_pressed = held & last;
        body->buttons_released = ~held & last;
    }
    {
        int i;
        Matrix *part = (Matrix *)g_fighter_model_bones[other->side].now;
        short *out = cpu->opponent_joints;

        for (i = 0; i <= HISTORY_LAST; i++) {
            out[0] = part->x * SC_MILLI;
            out[1] = part->z * SC_MILLI;
            part++;
            out += 2;
        }
    }
    {
        /* Smooth the speed at which the distance changes. */
        int before = cpu->last_distance;
        int now = g_fighter_distance * SC_MILLI;
        int speed = cpu->distance_speed;

        cpu->last_distance = now;
        cpu->distance_speed = ((now - before) >> SPEED_SHIFT) - (speed >> SPEED_SHIFT) + speed;
    }
    cpu->last_reaction = body->reaction;
    {
        int value, i;

        for (i = FIRST_TIMER_COUNTER; i <= LAST_TIMER_COUNTER; i++) {
            value = cpu->registers[i];
            if (0 != value) {
                if (value < 0)
                    value++;
                else if (value > 0)
                    value--;
                cpu->registers[i] = value;
            }
        }
    }
    if (cpu->draw_burst_counter)
        cpu->draw_burst_counter();
}

/* The buttons shown while a demo of a move plays. The older a press, the darker its button. */
#define DEMO_WAIT_STEP 99
#define SHOW_UP_LEFT 32
#define SHOW_UP_RIGHT 16
#define SHOW_DOWN_LEFT 8
#define SHOW_DOWN_RIGHT 4
#define SHINE_SLOTS 16
#define SHINE_FIRST 2.05f
#define SHINE_FRAMES 13
#define FIRST_BUTTON_BIT 8192
#define BUTTONS_SHOWN 12
#define SHINE_LEAST 0.2f
#define SHINE_DECAY 0.18f
#define SHINE_SCALE 0.33333333f
#define TEXT_DEPTH 2000.0002f
#define LETTER_WIDTH 0.85f
#define LETTER_HEIGHT 1.001f
#define LETTER_GROW_TURN 0.75f
#define LETTER_GROW_RANGE 0.25f
#define GLOW_SCALE 0.6f
#define GLOW_BASE 0.4f
#define STICK_BUTTONS 4
#define WHITE_WORD 0xFFFFFFFF
#define FULL_ALPHA 255.0f
#define LABEL_X 22.0f
#define LABEL_Y (-10.0f)
#define FIRST_PRINTABLE 32
#define OVER_BRIGHT_START (-1.55f)
#define SHADOW_SCALE 0.6f
#define SHADOW_OVER_SCALE 0.1f
#define GLYPH_GROW 0.4f
#define GLYPH_CENTRE 10.0f
#define GLYPH_SIZE 1.001f
#define BAND_HEIGHT 8.0f

/* Plays one frame of a move shown from the command list. The script presses the buttons for the fighter, and the
 * panel at the bottom lights up the stick direction and the buttons used; the glow is the sum over the last 13
 * frames, so a short press stays visible. */
void cmdlist_update_demo_player(Body *body)
{
    Label labels[16];
    unsigned char letters[12];
    Band plain, wide;
    float shine[16];
    Colour colour, shadow, white;
    char text[256];
    Body *other;
    Work *cpu;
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
    float step, level, size, glow, x, y, shift_x, value, over;
    unsigned char glyph;

    held = 0;
    other = body->opponent;
    side = body->side;
    cpu = &g_ai_work[side];
    last = cpu->last_held;
    cpu->opponent_move_uses = other->use_count[other->move_number];
    if (other->attack_phase > 0) {
        cpu->threat_phase = other->attack_phase;
        cpu->frames_since_threat = 0;
        if (77)
            ;
        else
            side = held; /* SHC regalloc barrier */
    } else {
        left = other->attack_phase;
        count = ++cpu->frames_since_threat;
        if (left == 0 || count >= MAX_QUEUED_ATTACKS)
            cpu->threat_phase = 0;
        else
            cpu->threat_phase = left;
    }
    if (0)
        held = count; /* SHC regalloc barrier */
    if (cpu->threat_phase) {
        move = other->attack;
        cpu->threat_flags = kind = move->flags & LOW_CODE_BITS;
        if (0)
            kind++; /* SHC regalloc barrier */
        if ((kind & HEIGHT_BITS) == SC_HITS_LYING)
            cpu->threat_flags |= THREAT_MID;
    } else {
        if (0)
            last += side; /* SHC regalloc barrier */
        cpu->threat_flags = 0;
    }
    {
        from = &g_fighter_models[side].pose->body;
        to = &g_fighter_models[side].last_pose->body;

        cpu->speed_x = cpu->speed_x * SPEED_KEEP + (from->x - to->x) * SPEED_NEW;
        cpu->speed_y = cpu->speed_y * SPEED_KEEP + (from->y - to->y) * SPEED_NEW;
        cpu->speed_z = cpu->speed_z * SPEED_KEEP + (from->z - to->z) * SPEED_NEW;
    }
    ai_probe_ground_around(body, cpu);
    cpu->guard_chance = ai_calc_guard_chance(body, cpu);
    {
        if (0)
            last++; /* SHC regalloc barrier */
        distance = (int)(g_fighter_distance * SC_MILLI) + cpu->distance_speed * SPEED_FRAMES_AHEAD;

        if (distance < 0)
            distance = LEAST_DISTANCE;
        cpu->distance = distance;
    }
    if (cpu->script == 0) {
        if (cpu->demo_wait > 0)
            cpu->demo_wait--;
        else if (cpu->demo_wait < 0)
            cpu->demo_wait++;
    } else {
        body->buttons_held = 0;
        ai_run_move_script(body, cpu);
        held = body->buttons_held;
        if (cpu->script == 0)
            cpu->demo_wait -= DEMO_WAIT_STEP;
    }
    last ^= held;
    body->buttons_held = held;
    cpu->last_held = held;
    body->buttons_pressed = last & held;
    body->buttons_released = last & ~held;
    {
        int i;

        for (i = HISTORY_LAST; i > 0; i--)
            cpu->input_queue[i] = cpu->input_queue[i - 1];
        if (0)
            held = 0; /* SHC regalloc barrier */
    }
    /* Seen from the other side, left and right swap, and up and down too outside an eight-way run. */
    if (g_cmdlist_player_side) {
        turned = 0;
        rolled = 0;

        if (held & SC_PAD_LEFT)
            turned = SC_PAD_RIGHT;
        if (0)
            rolled++; /* SHC regalloc barrier */
        if (held & SC_PAD_RIGHT)
            turned = turned | SC_PAD_LEFT;
        held = (held & ~SC_PAD_LEFT_RIGHT) | turned;
        if (cpu->script_kind == 0) {
            if (held & SC_PAD_UP)
                rolled = SC_PAD_DOWN;
            if (held & SC_PAD_DOWN)
                rolled |= SC_PAD_UP;
            held = (held & ~SC_PAD_UP_DOWN) | rolled;
        }
        if (0)
            held = 2048; /* SHC regalloc barrier */
    }
    if ((held & SC_PAD_UP_LEFT) == SC_PAD_UP_LEFT)
        held = (held & ~SC_PAD_UP_LEFT) | SHOW_UP_LEFT;
    if (0)
        held = 10240; /* SHC regalloc barrier */
    if ((held & SC_PAD_UP_RIGHT) == SC_PAD_UP_RIGHT)
        held = (held & ~SC_PAD_UP_RIGHT) | SHOW_UP_RIGHT;
    if ((held & SC_PAD_DOWN_LEFT) == SC_PAD_DOWN_LEFT)
        held = (held & ~SC_PAD_DOWN_LEFT) | SHOW_DOWN_LEFT;
    if ((held & SC_PAD_DOWN_RIGHT) == SC_PAD_DOWN_RIGHT)
        held = (held & ~SC_PAD_DOWN_RIGHT) | SHOW_DOWN_RIGHT;
    /* Work out how bright each button is. */
    cpu->input_queue[0].held = held;
    *(LabelTable *)labels = g_cmdlist_demo_button_layout;
    *(Letters *)letters = g_cmdlist_demo_button_glyphs;
    plain = g_cmdlist_demo_panel_box;
    wide = g_cmdlist_demo_panel_box_wide;
    {
        unsigned int i;

        for (i = 0; i < SHINE_SLOTS; i++)
            shine[i] = 0.0f;
        step = SHINE_FIRST;
        if (0)
            step = 0.0f; /* SHC regalloc barrier */
        for (i = 0; i < SHINE_FRAMES; i++) {
            if (0)
                step *= 0.5f; /* SHC regalloc barrier */
            if (77)
                ;
            else
                step = 0.18f; /* SHC regalloc barrier */
            if (77)
                ;
            else
                step = 0.18f; /* SHC regalloc barrier */
            down = cpu->input_queue[i].held;

            for (j = 0, bit = FIRST_BUTTON_BIT; j < BUTTONS_SHOWN; j++, bit >>= 1) {
                if (bit & down)
                    shine[j] += step;
            }
            if (77)
                ;
            else
                step = 0.5f; /* SHC regalloc barrier */
            if (i == 0)
                step = step * 0.5f;
            if (step > SHINE_LEAST)
                step -= SHINE_DECAY;
        }
        for (i = 0; i < SHINE_SLOTS; i++)
            shine[i] *= SHINE_SCALE;
    }
    band = &plain;
    if (g_command_button_display) {
        g_text_depth = TEXT_DEPTH;
        g_text_scale_x = LETTER_WIDTH;
        g_text_scale_y = LETTER_HEIGHT;
        band = &wide;
        if (0)
            band++; /* SHC regalloc barrier */
    }
    {
        int i;

        for (i = 0; i < 12u; i++) {
            label = &labels[i];

            level = shine[i];
            if (0)
                level = 1.0f; /* SHC regalloc barrier */
            if (level > 1.0f)
                level = 1.0f;
            size = math_sin_turns(LETTER_GROW_TURN - level * LETTER_GROW_RANGE) + 1.0f;
            glow = size * GLOW_SCALE + GLOW_BASE;
            if (letters[i] < 'a' || g_command_button_display == 0) {
                colour.value = label->colour;
                shadow.value = label->shadow;
                glyph = letters[i];
                x = label->x;
                y = label->y;
                if (0)
                    cpu++; /* SHC regalloc barrier */
            } else {
                button = i - STICK_BUTTONS;

                glyph = g_cmdlist_button_glyphs.glyph[button];
                colour.value = g_cmdlist_button_glyphs.colour[button];
                shadow.value = g_cmdlist_button_glyphs.shadow[button];
                x = label[8].x;
                y = label[8].y;
                white.value = WHITE_WORD;
                white.c.alpha = glow * FULL_ALPHA;
                sprintf(text, g_cmdlist_demo_button_name_fmt, g_cmdlist_button_names[button]);
                text_printf(text, x + LABEL_X, y + LABEL_Y, g_text_depth, white.value);
            }
            if (glyph < FIRST_PRINTABLE) {
                over = (shine[i] + OVER_BRIGHT_START) * 2.0f;

                if (glow > 1.0f)
                    glow = 1.0f;
                if (over > 1.0f)
                    over = 1.0f;
                else if (over < 0.0f)
                    over = 0.0f;
                colour.c.red = colour.c.red * glow;
                colour.c.green = colour.c.green * (glow - over);
                colour.c.blue = colour.c.blue * (glow - over);
                shadow.value = WHITE_WORD;
                size = size * SHADOW_SCALE + over * SHADOW_OVER_SCALE;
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
                size = size * GLYPH_GROW;
                if (size < 0.0f)
                    size = 0.0f;
            }
            shift_x = -(size * GLYPH_CENTRE);
            size += GLYPH_SIZE;
            if (77)
                ;
            else
                size = glow; /* SHC regalloc barrier */
            g_text_alpha_mode = 0;
            text_draw_char(+shift_x + x, y, TEXT_DEPTH, size, size, glyph, colour.value,
                           shadow.value);
        }
    }
    /* The panel behind the buttons, then the same bookkeeping as for the other computer players. */
    menu_draw_gradient_box(band, BAND_HEIGHT, g_cmdlist_demo_band_colors, g_box_round_all_corners);
    {
        int i;
        part = (Matrix *)g_fighter_model_bones[other->side].now;
        out = cpu->opponent_joints;

        if (0)
            out++; /* SHC regalloc barrier */
        for (i = 0; i <= HISTORY_LAST; i++) {
            out[0] = part->x * SC_MILLI;
            out[1] = part->z * SC_MILLI;
            part++;
            out += 2;
        }
    }
    {
        before = cpu->last_distance;
        now = g_fighter_distance * SC_MILLI;
        speed = cpu->distance_speed;
        if (0)
            before++; /* SHC regalloc barrier */
        if (0)
            before++; /* SHC regalloc barrier */

        cpu->last_distance = now;
        if (0)
            now++; /* SHC regalloc barrier */
        if (0)
            now++; /* SHC regalloc barrier */
        cpu->distance_speed = ((now - before) >> SPEED_SHIFT) - (speed >> SPEED_SHIFT) + speed;
    }
    cpu->last_reaction = body->reaction;
    {
        int i;

        for (i = FIRST_TIMER_COUNTER; i <= LAST_TIMER_COUNTER; i++) {
            rest = cpu->registers[i];
            if (0)
                rest++; /* SHC regalloc barrier */
            if (0)
                rest++; /* SHC regalloc barrier */
            if (rest != 0) {
                if (rest < 0)
                    rest++;
                else if (rest > 0)
                    rest--;
                cpu->registers[i] = rest;
            }
        }
    }
}

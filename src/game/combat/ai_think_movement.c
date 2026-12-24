/* @unit 8c0997e0-8c09a360 -round=zero -speed */
/* Computer player: decides how to walk and when to close in. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"
typedef struct {
    short side;
    unsigned short level;
    unsigned short personality;
    unsigned short base_hold_time, unk_08, unk_0A, unk_0C;
    unsigned short mode; /* 0x0E */
    char unk_10[0x42 - 0x10];
    short character; /* 0x42 */
    char unk_44[0x4E - 0x44];
    unsigned short opponent_direction;
    char unk_50[0x5E - 0x50];
    short distance_speed;
    char unk_60[0x64 - 0x60];
    unsigned short guard_chance_high, skill, react_threshold, guard_threshold;
    short pause_frames;
    char unk_6E[0x78 - 0x6E];
    unsigned short guard_chance;
    char unk_7A[0x7E - 0x7A];
    short confidence;
    char unk_80[0x96 - 0x80];
    short last_move;
    char unk_98[0xA4 - 0x98];
    short taunting, decision_source;
    char unk_A8[0xB0 - 0xA8];
    void *script_start;
    int script;
    char unk_B8[0xC4 - 0xB8];
    float script_wait;
    char unk_C8[0xE4 - 0xC8];
    short victory_delay;
    char unk_E6[0xF8 - 0xE6];
    int hold_buttons;
    float hold_time;
} Entry;
typedef struct Body Body;
struct Body {
    char unk_0000[0x5C30];
    int character;
    char unk_5C34[0x5CE4 - 0x5C34];
    int on_right_side;
    char unk_5CE8[0x5D38 - 0x5CE8];
    Body *opponent; /* 0x5D38 */
    char unk_5D3C[0x7888 - 0x5D3C];
    int buttons_held;
    char unk_788C[0x78B8 - 0x788C];
    int input_enabled;
    char unk_78BC[0x7918 - 0x78BC];
    float opponent_angle;
    char unk_791C[0x7C04 - 0x791C];
    int attack;
    char unk_7C08[0x7C3C - 0x7C08];
    int move_number;
    char unk_7C40[0x7C54 - 0x7C40];
    int is_running;
    int reaction;
    char unk_7C5C[0x7C64 - 0x7C5C];
    int crouching;
    int lying;
    char unk_7C6C[0x7C7C - 0x7C6C];
    int throw_role;
    int guard;
    char unk_7C84[0x7CA0 - 0x7C84];
    int unk_7CA0;
    char unk_7CA4[0x86DC - 0x7CA4];
};
typedef union {
    int all[2];
    unsigned short v[4];
} Masks;
typedef struct {
    void *v[8];
} Moves;
extern Masks g_ai_random_direction_masks;
extern Moves g_ai_motion_input_scripts;
extern int g_match_scene;
extern int g_match_fight_time;
extern float g_fighter_distance;
extern char g_ai_script_no_yarare_ukemi[], g_ai_script_baka[], g_ai_script_run_temae_mawari[],
    g_ai_script_run_oku_mawari[];
extern int rand_lfsr(void);
extern unsigned int syTmrGenGetCount(void);
extern int rand(void);
extern int abs(int number);
typedef int Start(Body *body, Entry *ai, void *move);
extern volatile Start ai_start_move_script;
extern void ai_react_to_opponent(Body *body, Entry *ai, int a);

#define DEFAULT_COMMAND_MASK 0x8000400

int ai_get_default_command_mask(void)
{
    return DEFAULT_COMMAND_MASK;
}

/* How long the computer player waits between two changes of its walk. */
#define WAIT_SCALE 3
#define WAIT_ROUNDING 2048
#define WAIT_SHIFT 13
#define WAIT_LEAST 3

/* Moves in which a fighter gets up. */
#define MOVE_RISE_1 440
#define MOVE_RISE_2 455
#define MOVE_RISE_3 457
#define KO_SETTLE_TIME 3

/* Random walking: the buttons and the stick are rolled, then what does not fit is taken out again. */
#define STICK_AND_BUTTONS 0x3FC0
#define HORIZONTAL_AND_VERTICAL 768
#define STICK_AND_GUARD 0x3C40
#define STICK_GUARD_HORIZONTAL 0x3E40
#define WALK_LOW 0xE40
#define WALK_HIGH 0x2C00
#define UP_AND_GUARD 0x2040
#define HORIZONTAL_AND_GUARD 576
#define UP_AND_HORIZONTAL 0x2200
#define UP_DOWN_LEFT 0x3800
#define UP_DOWN_RIGHT 0x3400
#define ACT_ROLL_MARGIN 1024
#define LAST_OCTANT 7
#define NO_KICK_ROLL 2457
#define SKILL_TO_CHANCE 32768
#define SKILL_CHANCE_SHARE 4
#define ATTACK_ONLY_ROLL 20000
#define SIDE_ROLL_MARGIN 1999
#define RANDOM_DIRECTIONS 3
#define TAKI_ROLL_BIT 8
#define KEEP_AWAY_DISTANCE 1.6f
#define THEY_COME_CLOSER 2000
#define KEEP_AWAY_BASE 1488
#define TAKI_DISTANCE 3.0f
#define WAIT_SKILL_BONUS 16
#define MOST_LEVELS 7
#define CIRCLE_NEAR_ROLL 16384
#define SCRIPT_GUARD_CHANCE 2000
#define SCRIPT_ROLL_BIAS 999
#define SCRIPT_ROLL_MASK 23
#define RANDOM_SCRIPTS 7

/* Reacting to an opponent that comes closer. */
#define CLOSE_DISTANCE 4.0f
#define CLOSING_SPEED (-50)
#define CLOSING_CONFIDENCE 3000
#define CLOSING_GUARD_CHANCE 1500
#define CLOSING_ROLL_BIT 16
#define CLOSING_SPEED_WAITING (-45)
#define CLOSING_CONFIDENCE_WAITING 3500
#define CLOSING_GUARD_CHANCE_WAITING 900
#define TIMER_BITS 1234
#define CROUCH_DISTANCE 2.5f
#define STOP_CHANCE_SHARE 8

/* Lying: roll when the opponent is seen from the side of the head or feet. */
#define ROLL_DISTANCE 3.0f
#define ROLL_DISTANCE_WAITING 4.5f
#define HALF_TURN_12 2048
#define ROLL_ANGLE 1000
#define ROLL_ANGLE_WAITING 1600
#define SKILL_TO_ODDS 4
#define BACK_LEFT_OCTANT 6
#define BACK_RIGHT_OCTANT 3
#define WAIT_GUARD_SKILL 128
#define SKILL_TOP 255
#define SKILL_HOLD_SHARE 64
#define GUARD_CHANCE_HOLD_SHARE 1024

/* Sets how the computer player walks and guards next, or starts a move when the fighters are at the right distance. */
int ai_think_movement(Body *body, Entry *cpu)
{
    int part;
    Body *enemy = body->opponent;
    int skill = cpu->react_threshold;
    int wait = ((skill * WAIT_SCALE + WAIT_ROUNDING) >> WAIT_SHIFT) + WAIT_LEAST;
    int theirs = enemy->buttons_held;
    int buttons;
    int odds;
    /* Break the fall. */
    if (body->move_number == MOVE_RISE_1 || body->move_number == MOVE_RISE_2 ||
        body->move_number == MOVE_RISE_3) {
        if (((rand() >> 2) & 63) < cpu->skill && rand_lfsr() << 1 > cpu->react_threshold) {
            ai_start_move_script(body, cpu, g_ai_script_no_yarare_ukemi);
            return 0;
        }
    }
    /* Forget the last script. */
    cpu->script_start = g_ai_script_baka;
    cpu->script = 0;
    cpu->script_wait = 0.0f;
    cpu->decision_source = 1;
    cpu->last_move = -1;
    if (!body->input_enabled && cpu->victory_delay <= 0)
        return 0;
    if (g_match_scene == SC_SCENE_KO && g_match_fight_time > KO_SETTLE_TIME)
        return 0;
    /* Now and then choose a random direction and correct it to one that makes sense. */
    if (cpu->mode == 2 || (!(cpu->hold_time > 0.0f) && cpu->pause_frames <= 0 &&
                           (rand_lfsr() ^ rand()) % wait == 0)) {
        if (cpu->mode == 2)
            ;
        if (body->character == SC_CHAR_VOLDO || rand() > cpu->guard_threshold + ACT_ROLL_MARGIN ||
            cpu->opponent_direction == LAST_OCTANT || cpu->opponent_direction <= 1) {
            int before = body->buttons_held;
            int dist;
            int chance;
            buttons = rand_lfsr() << 1;
            buttons |= rand() & 1;
            buttons = (unsigned short)buttons;
            buttons |= ((rand() << 1) | (rand_lfsr() & 1)) << 16;
            buttons &= STICK_AND_BUTTONS;
            if (cpu->opponent_direction && (buttons & SC_BTN_VERTICAL)) {
                buttons &= ~SC_BTN_VERTICAL;
                buttons |= ~SC_BTN_HORIZONTAL;
            }
            if ((rand() & SC_ROLL_4096) < NO_KICK_ROLL)
                buttons &= ~SC_BTN_KICK;
            chance = skill * SKILL_TO_CHANCE / SKILL_CHANCE_SHARE;
            if (!enemy->reaction && (syTmrGenGetCount() & SC_ROLL_32768) >= chance)
                buttons &= SC_PAD_DIRECTIONS;
            else if (!(rand_lfsr() & SC_ROLL_8) ||
                     (enemy->reaction && rand_lfsr() < ATTACK_ONLY_ROLL))
                buttons &= SC_BTN_ATTACKS;
            if (enemy->unk_7CA0 || body->reaction == SC_REACTION_GUARD) {
                buttons &= ~SC_PAD_UP;
                if (!(buttons & SC_BTN_ATTACKS) &&
                    rand_lfsr() > cpu->react_threshold + SIDE_ROLL_MARGIN) {
                    Masks masks;
                    masks = g_ai_random_direction_masks;
                    buttons |= masks.v[rand() & RANDOM_DIRECTIONS];
                }
            }
            while ((buttons & SC_BTN_ATTACKS) == SC_BTN_ATTACKS)
                buttons &= rand_lfsr() & SC_BTN_ATTACKS;
            if ((buttons & HORIZONTAL_AND_VERTICAL) == HORIZONTAL_AND_VERTICAL &&
                body->character == SC_CHAR_TAKI && (!body->move_number || body->is_running)) {
                if (rand_lfsr() & TAKI_ROLL_BIT)
                    buttons &= ~SC_BTN_HORIZONTAL;
                else
                    buttons &= ~SC_BTN_VERTICAL;
            }
            if (g_fighter_distance > KEEP_AWAY_DISTANCE || enemy->lying ||
                cpu->opponent_direction) {
                if ((buttons & SC_BTN_ATTACKS) && (buttons & SC_BTN_GUARD))
                    buttons &= STICK_AND_GUARD;
                if (body->on_right_side)
                    part = UP_DOWN_LEFT;
                else
                    part = UP_DOWN_RIGHT;
                dist = (rand_lfsr() & SC_ROLL_1024) - ((theirs & part) ? THEY_COME_CLOSER : 0) +
                       KEEP_AWAY_BASE;
                if (!body->lying && (int)(g_fighter_distance * SC_MILLI) > dist) {
                    if (!body->move_number) {
                        if (!cpu->taunting && body->character == SC_CHAR_TAKI &&
                            !(rand_lfsr() & SC_ROLL_64) && g_fighter_distance < TAKI_DISTANCE &&
                            !(theirs & SC_PAD_UP_DOWN))
                            buttons = HORIZONTAL_AND_VERTICAL;
                        else if (((rand_lfsr() >> 6) & 15) < cpu->skill + WAIT_SKILL_BONUS) {
                            if ((int)(g_fighter_distance * SC_MILLI) > dist &&
                                cpu->guard_chance > cpu->guard_chance_high) {
                                ai_react_to_opponent(body, cpu, 1);
                                return 0;
                            }
                            if (rand() % (MOST_LEVELS - cpu->level) == 0) {
                                if (rand_lfsr() < CIRCLE_NEAR_ROLL)
                                    ai_start_move_script(body, cpu, g_ai_script_run_temae_mawari);
                                else
                                    ai_start_move_script(body, cpu, g_ai_script_run_oku_mawari);
                                return 0;
                            }
                        }
                    }
                } else if (body->is_running) {
                    if (!(rand_lfsr() & SC_ROLL_4))
                        buttons &= SC_BTN_KICK;
                } else if (!cpu->opponent_direction && cpu->guard_chance < SCRIPT_GUARD_CHANCE &&
                           !((rand() + SCRIPT_ROLL_BIAS) & SCRIPT_ROLL_MASK)) {
                    Moves moves;
                    moves = g_ai_motion_input_scripts;
                    ai_start_move_script(body, cpu, moves.v[(rand_lfsr() >> 3) & RANDOM_SCRIPTS]);
                    return 0;
                }
                if ((unsigned)part & theirs) {
                    while (0) { /* SHC regalloc barrier */
                        buttons = 0;
                    }
                    for (;;) {
                        break;
                    }
                    buttons &= ~SC_BTN_VERTICAL;
                }
            }
            if (g_fighter_distance < CLOSE_DISTANCE && cpu->distance_speed < CLOSING_SPEED &&
                (cpu->confidence < CLOSING_CONFIDENCE || cpu->guard_chance > CLOSING_GUARD_CHANCE ||
                 cpu->personality == 1)) {
                if (!(rand_lfsr() & CLOSING_ROLL_BIT)) {
                    ai_react_to_opponent(body, cpu, 1);
                    return 0;
                }
            }
            if (enemy->lying && (buttons & SC_BTN_ATTACKS)) {
                buttons &= ~UP_AND_HORIZONTAL;
                if (syTmrGenGetCount() & TIMER_BITS)
                    buttons |= SC_PAD_DOWN;
            }
            if (g_fighter_distance < CROUCH_DISTANCE && !body->is_running && !body->guard &&
                !body->throw_role) {
                if (rand_lfsr() + rand() / 2 > cpu->react_threshold / 2) {
                    if (!enemy->crouching)
                        buttons |= rand() & SC_PAD_DOWN;
                    else if (rand() & SC_PAD_DOWN)
                        buttons &= ~SC_PAD_DOWN;
                }
            }
            if ((syTmrGenGetCount() & SC_ROLL_32768) < skill / STOP_CHANCE_SHARE) {
                cpu->hold_buttons = 0;
                buttons = 0;
            }
            if (body->attack && (buttons & SC_BTN_GUARD)) {
                if ((rand_lfsr() & SC_ROLL_1024) > cpu->skill)
                    buttons &= ~SC_BTN_GUARD;
            }
            if (body->lying && g_fighter_distance < ROLL_DISTANCE &&
                abs(((int)(enemy->opponent_angle * SC_FIXED_ONE) & 4095) - HALF_TURN_12) <
                    ROLL_ANGLE) {
                buttons |= rand_lfsr();
                buttons &= SC_PAD_UP_DOWN;
                odds = cpu->skill / SKILL_TO_ODDS + 1;
                if (rand_lfsr() % odds == 0)
                    buttons |= rand();
            }
            if ((before & SC_BTN_ATTACKS) == (buttons & SC_BTN_ATTACKS)) {
                if ((rand_lfsr() & SC_ROLL_512) < cpu->skill)
                    buttons &= ~SC_BTN_ATTACKS;
            }
            if ((buttons & UP_AND_GUARD) == UP_AND_GUARD)
                buttons &= ~SC_BTN_GUARD;
            goto store;
        } else {
            buttons = rand_lfsr() << 1;
            buttons |= rand() & 1;
            buttons = (unsigned short)buttons;
            buttons |= ((rand() << 1) | (rand_lfsr() & 1)) << 16;
            if (body->lying || body->reaction) {
                buttons &= STICK_AND_BUTTONS;
                if (body->reaction && !body->lying) {
                    if (body->reaction != SC_REACTION_GUARD && (rand() & 1))
                        buttons &= SC_PAD_UP_DOWN;
                    else
                        buttons |= rand_lfsr() & HORIZONTAL_AND_VERTICAL;
                }
                if (body->lying && g_fighter_distance < ROLL_DISTANCE_WAITING &&
                    abs(((int)(enemy->opponent_angle * SC_FIXED_ONE) & 4095) - HALF_TURN_12) <
                        ROLL_ANGLE_WAITING) {
                    buttons |= rand_lfsr();
                    buttons &= SC_PAD_UP_DOWN;
                    odds = cpu->skill / SKILL_TO_ODDS + 1;
                    if (syTmrGenGetCount() % odds == 0)
                        buttons |= rand();
                }
            } else {
                if (cpu->opponent_direction >= BACK_LEFT_OCTANT ||
                    cpu->opponent_direction <= BACK_RIGHT_OCTANT)
                    buttons &= STICK_GUARD_HORIZONTAL;
                else
                    buttons &= STICK_AND_GUARD;
                if ((syTmrGenGetCount() & 1) || (cpu->hold_buttons & SC_BTN_GUARD))
                    buttons &= WALK_LOW;
                else
                    buttons &= WALK_HIGH;
                if (cpu->skill < WAIT_GUARD_SKILL || (rand() & SC_ROLL_256) >= cpu->skill) {
                    if (rand_lfsr() > cpu->react_threshold / 2)
                        buttons &= ~SC_BTN_GUARD;
                }
                if ((buttons & HORIZONTAL_AND_GUARD) == HORIZONTAL_AND_GUARD)
                    buttons &= ~SC_BTN_GUARD;
                if (g_fighter_distance < CLOSE_DISTANCE &&
                    cpu->distance_speed < CLOSING_SPEED_WAITING &&
                    (cpu->confidence < CLOSING_CONFIDENCE_WAITING ||
                     cpu->guard_chance > CLOSING_GUARD_CHANCE_WAITING || cpu->personality == 1)) {
                    if (!(rand_lfsr() & CLOSING_ROLL_BIT)) {
                        ai_react_to_opponent(body, cpu, 1);
                        return 0;
                    }
                }
            }
            if (cpu->character == SC_CHAR_TAKI &&
                (buttons & HORIZONTAL_AND_VERTICAL) == HORIZONTAL_AND_VERTICAL)
                buttons &= ~SC_BTN_VERTICAL;
        }
    store:
        cpu->hold_buttons = buttons;
        body->buttons_held = buttons;
        buttons = (SKILL_TOP - cpu->skill) / SKILL_HOLD_SHARE;
        if (buttons <= 0)
            buttons = 1;
        cpu->hold_time =
            cpu->base_hold_time + rand() % buttons + cpu->guard_chance / GUARD_CHANCE_HOLD_SHARE;
        if (cpu->pause_frames < wait >> cpu->level)
            cpu->pause_frames = wait >> cpu->level;
    } else {
        int last = cpu->hold_buttons;
        body->buttons_held = last;
    }
    body->buttons_held &= (SC_PAD_DIRECTIONS | SC_BTN_ALL);
    cpu->hold_buttons &= (SC_PAD_DIRECTIONS | SC_BTN_ALL);
    return 0;
}

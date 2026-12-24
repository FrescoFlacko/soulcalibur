/* @unit 8c019c20-8c01bde0 @fill 00 -round=zero -speed */
/* Tests the conditions a move script puts on starting a move. */
#include "game/sc_gameplay_defs.h"
/* Runs `n` tests of a move script, from `first` on, against a fighter and the opponent: 1 if all pass, 0 at the first that
 * fails. Codes from 0x8000 are not tests; they are copied to the fighter. */

typedef struct Fighter Fighter;
typedef struct {
    unsigned short op;
    short arg;
} Test;
typedef struct {
    float m[3][4];
    float x, y, z, w;
} Mtx;
typedef struct {
    char pad_00[0x13];
    unsigned char unk_13;
} Profile;
typedef struct {
    char pad_00[5];
    unsigned char unk_05;
    char pad_06[0x18];
    unsigned short unk_1E;
} Attack;
typedef struct {
    char pad_0000[0x70];
    int round_number;
    int scene;
    char pad_0078[0xF4];
    int unk_016C;
    char pad_0170[0x40];
    int stage_base_index;
    char pad_01B4[0x150];
    int stage_number;
    char pad_0308[0x4];
    int max_rounds;
    char pad_0310[0x18];
    int is_versus;
    char pad_032C[0x10];
    int streak_side;
} GameState;
struct Fighter {
    char pad_0000[0x5C0C];
    int side;
    char pad_5C10[0x4];
    int control_type;
    char pad_5C18[0x10];
    int unk_5C28;
    char pad_5C2C[0x9C];
    int announcer_character;
    char pad_5CCC[0xC];
    Profile *profile;
    char pad_5CDC[0x8];
    int on_right_side;
    char pad_5CE8[0x40];
    int style;
    char pad_5D2C[0xC];
    Fighter *opponent;
    char pad_5D3C[0x10];
    int whip_extended;
    int form;
    char pad_5D54[0x60];
    Mtx *last_pose_matrices;
    Mtx *last_root_matrix;
    char pad_5DBC[0x1B5C];
    float opponent_angle;
    float opponent_angle_abs;
    char pad_7920[0x18];
    int lying_roll_direction;
    int lying_pitch_direction;
    char pad_7940[0x8];
    int hit_sector;
    int lying_roll_quadrant;
    int lying_pitch_quadrant;
    char pad_7954[0x28];
    float scaled_distance;
    char pad_7980[0xC];
    float velocity_y;
    char pad_7990[0xC];
    float move_velocity_y;
    char pad_79A0[0x64];
    int motion_id;
    char pad_7A08[0x60];
    int next_move_delay;
    char pad_7A6C[0x4];
    int cancel;
    char pad_7A74[0x2C];
    int early_end_frame;
    char pad_7AA4[0x4];
    float speed;
    char pad_7AAC[0x1C];
    int tick;
    char pad_7ACC[0xB0];
    Test *tests[2];
    char pad_7B84[0x80];
    Attack *attack;
    char pad_7C08[0x24];
    int script_counter;
    char pad_7C30[0xC];
    int move_number;
    int move_bank;
    char pad_7C44[0x10];
    int is_running;
    int reaction;
    int lying_side;
    int back_turned;
    int crouching;
    int lying;
    int airborne;
    int unk_7C70;
    char pad_7C74[0x4];
    int is_backdashing;
    char pad_7C7C[0x4];
    int guard;
    char pad_7C84[0x4];
    int air_flags;
    char pad_7C8C[0x4];
    int attack_phase;
    char pad_7C94[0x8];
    int unk_7C9C;
    int unk_7CA0;
    int unk_7CA4;
    char pad_7CA8[0x1C];
    int defeat_kind;
    char pad_7CC8[0x5C];
    int charge_state;
    char pad_7D28[0x60];
    int attack_limbs;
    int attack_result;
    char pad_7D90[0x5C];
    int attack_swing;
    char pad_7DF0[0x4C];
    float stun_time;
    char pad_7E40[0x8];
    float down_time;
    char pad_7E4C[0x18];
    int counter_flags;
    char pad_7E68[0x30];
    int ringout_phase;
    char pad_7E9C[0x10];
    float ground_height;
    float frames_to_landing;
    int landed;
    char pad_7EB8[0x20];
    float movement_buildup;
    char pad_7EDC[0x5C];
    Test late[8];
    int order_count;
};

extern GameState g_match;
extern int g_script_opponent_on_left, g_script_opponent_on_right, g_script_facing_side0,
    g_script_facing_side1, g_system_region;
extern int rand(void);
extern int input_match_command(Fighter *f, int n);
extern int input_match_command_strict(Fighter *f, int n);

#define FIRST_COMMAND 0x8000
#define GROUND_MARGIN (-0.1f)
#define QUARTER_TURN 0.25f
#define HEIGHT_CODE_MASK 0xFF
#define RAND_BITS 0x7FFF
#define GUARD_CROUCHING 1
#define GUARD_STANDING 2
#define GUARD_ANY 3

/* Tests "n" conditions of a move script, starting with number "first", and returns 1 when all of them hold. Each one
 * is an SC_COND_* number with an argument. Entries of 0x8000 and up are no conditions but commands: they are put
 * aside in the fighter's `late` list, to be run if the move starts. SC_COND_ALWAYS ends the list early. */
int script_test_conditions(Fighter *f, int first, int count)
{
    register Test *test;
    register Fighter *foe;
    register Test *out;
    register int condition;
    register int arg;
    Mtx *node;

    foe = f->opponent;
    out = f->late;
    test = f->tests[f->move_bank] + first;
    for (; count > 0; test++, count--) {
        condition = test->op;
        arg = test->arg;
        /* A command for later. */
        if (condition >= FIRST_COMMAND) {
            *out = *test;
            f->order_count++;
            out++;
        } else
            switch (condition) {
            case SC_COND_ALWAYS:
                return 1;
            case SC_COND_ON_GROUND:
                if (arg == 0) {
                    node = f->last_root_matrix;
                } else {
                    node = &f->last_pose_matrices[arg];
                }
                if (f->landed == 0 && node->y + GROUND_MARGIN > f->ground_height)
                    return 0;
                if (f->velocity_y > 0.0f)
                    return 0;
                if (f->move_velocity_y > 0.0f)
                    return 0;
                break;
            case SC_COND_FOE_STANDING:
                if (foe->crouching != 0 || foe->lying != 0 || foe->airborne != 0)
                    return 0;
                break;
            case SC_COND_FOE_CROUCHING:
                if (foe->crouching == 0 || foe->lying != 0)
                    return 0;
                break;
            case SC_COND_FOE_AIRBORNE:
                if (foe->airborne == 0)
                    return 0;
                break;
            case SC_COND_FOE_NOT_AIRBORNE:
                if (foe->airborne != 0)
                    return 0;
                break;
            case SC_COND_CLOSER_THAN:
                if (f->scaled_distance >= arg / SC_MILLI)
                    return 0;
                break;
            case SC_COND_FARTHER_THAN:
                if (arg / SC_MILLI >= f->scaled_distance)
                    return 0;
                break;
            case 64:
                if (f->unk_7C70 == 0)
                    return 0;
                break;
            case 65:
                if (f->unk_7C70 != 0)
                    return 0;
                break;
            case 67:
                if (foe->unk_7C70 == 0)
                    return 0;
                break;
            case 68:
                if (foe->unk_7C70 != 0)
                    return 0;
                break;
            case 128:
                if (f->unk_7C9C == 0)
                    return 0;
                break;
            case 129:
                if (f->unk_7C9C != 0)
                    return 0;
                break;
            case SC_COND_RUNNING:
                if (f->is_running == 0)
                    return 0;
                break;
            case SC_COND_NOT_RUNNING:
                if (f->is_running != 0)
                    return 0;
                break;
            case SC_COND_BACKDASHING:
                if (f->is_backdashing == 0)
                    return 0;
                break;
            case SC_COND_NOT_BACKDASHING:
                if (f->is_backdashing != 0)
                    return 0;
                break;
            case SC_COND_RUNNING_AND_BACKDASHING:
                if (f->is_backdashing == 0 || f->is_running == 0)
                    return 0;
                break;
            case SC_COND_NOT_RUNNING_AND_BACKDASHING:
                if (f->is_backdashing != 0 && f->is_running != 0)
                    return 0;
                break;
            case 136:
                if (foe->unk_7C9C == 0)
                    return 0;
                break;
            case 137:
                if (foe->unk_7C9C != 0)
                    return 0;
                break;
            case SC_COND_FOE_RUNNING:
                if (foe->is_running == 0)
                    return 0;
                break;
            case SC_COND_FOE_NOT_RUNNING:
                if (foe->is_running != 0)
                    return 0;
                break;
            case SC_COND_FOE_BACKDASHING:
                if (foe->is_backdashing == 0)
                    return 0;
                break;
            case SC_COND_FOE_NOT_BACKDASHING:
                if (foe->is_backdashing != 0)
                    return 0;
                break;
            case SC_COND_FOE_RUNNING_AND_BACKDASHING:
                if (foe->is_backdashing == 0 || foe->is_running == 0)
                    return 0;
                break;
            case SC_COND_FOE_NOT_RUNNING_AND_BACKDASHING:
                if (foe->is_backdashing != 0 && foe->is_running != 0)
                    return 0;
                break;
            case SC_COND_FOE_GUARDING:
                switch (arg) {
                case 0:
                    break;
                case GUARD_CROUCHING:
                    if (foe->guard == 0 || foe->crouching == 0)
                        return 0;
                    break;
                case GUARD_STANDING:
                    if (foe->guard == 0 || foe->crouching != 0)
                        return 0;
                    break;
                case GUARD_ANY:
                    if (foe->guard == 0)
                        return 0;
                    break;
                }
                break;
            case SC_COND_FOE_NOT_GUARDING:
                switch (arg) {
                case 0:
                    break;
                case GUARD_CROUCHING:
                    if (foe->guard != 0 && foe->crouching != 0)
                        return 0;
                    break;
                case GUARD_STANDING:
                    if (foe->guard != 0 && foe->crouching == 0)
                        return 0;
                    break;
                case GUARD_ANY:
                    if (foe->guard != 0)
                        return 0;
                    break;
                }
                break;
            /* Lying and airborne, for the fighter and then for the opponent. */
            case SC_COND_LYING:
                if (f->lying == 0)
                    return 0;
                break;
            case SC_COND_NOT_LYING:
                if (f->lying != 0)
                    return 0;
                break;
            case SC_COND_LYING_SIDE_PLUS:
                if (f->lying == 0 || f->lying_side <= 0)
                    return 0;
                break;
            case SC_COND_NOT_LYING_SIDE_PLUS:
                if (f->lying != 0 && f->lying_side > 0)
                    return 0;
                break;
            case SC_COND_LYING_SIDE_MINUS:
                if (f->lying == 0 || f->lying_side >= 0)
                    return 0;
                break;
            case SC_COND_NOT_LYING_SIDE_MINUS:
                if (f->lying != 0 && f->lying_side < 0)
                    return 0;
                break;
            case SC_COND_AIR_FLAGS:
                if (f->air_flags == 0)
                    return 0;
                break;
            case SC_COND_NO_AIR_FLAGS:
                if (f->air_flags != 0)
                    return 0;
                break;
            case 114:
                if (f->unk_7CA0 == 0)
                    return 0;
                break;
            case 115:
                if (f->unk_7CA0 != 0)
                    return 0;
                break;
            case 116:
                if (f->unk_7CA4 == 0)
                    return 0;
                break;
            case 117:
                if (f->unk_7CA4 != 0)
                    return 0;
                break;
            case SC_COND_FOE_LYING:
                if (foe->lying == 0)
                    return 0;
                break;
            case SC_COND_FOE_NOT_LYING:
                if (foe->lying != 0)
                    return 0;
                break;
            case SC_COND_FOE_LYING_SIDE_PLUS:
                if (foe->lying == 0 || foe->lying_side <= 0)
                    return 0;
                break;
            case SC_COND_FOE_NOT_LYING_SIDE_PLUS:
                if (foe->lying != 0 && foe->lying_side > 0)
                    return 0;
                break;
            case SC_COND_FOE_LYING_SIDE_MINUS:
                if (foe->lying == 0 || foe->lying_side >= 0)
                    return 0;
                break;
            case SC_COND_FOE_NOT_LYING_SIDE_MINUS:
                if (foe->lying != 0 && foe->lying_side < 0)
                    return 0;
                break;
            case SC_COND_FOE_AIR_FLAGS:
                if (foe->air_flags == 0)
                    return 0;
                break;
            case SC_COND_FOE_NO_AIR_FLAGS:
                if (foe->air_flags != 0)
                    return 0;
                break;
            case 124:
                if (foe->unk_7CA0 == 0)
                    return 0;
                break;
            case 125:
                if (foe->unk_7CA0 != 0)
                    return 0;
                break;
            case 126:
                if (foe->unk_7CA4 == 0)
                    return 0;
                break;
            case 127:
                if (foe->unk_7CA4 != 0)
                    return 0;
                break;
            /* Where the opponent stands, and from which side each is seen. */
            case SC_COND_FOE_NOT_AHEAD:
                if (f->opponent_angle_abs < QUARTER_TURN)
                    return 0;
                break;
            case SC_COND_FOE_AHEAD:
                if (f->opponent_angle_abs >= QUARTER_TURN)
                    return 0;
                break;
            case SC_COND_FOE_ON_LEFT:
                if (g_script_opponent_on_left == 0)
                    return 0;
                break;
            case SC_COND_FOE_NOT_ON_LEFT:
                if (f->opponent_angle >= 0.0f && f->opponent_angle_abs >= QUARTER_TURN)
                    return 0;
                break;
            case SC_COND_FOE_ON_RIGHT:
                if (g_script_opponent_on_right == 0)
                    return 0;
                break;
            case SC_COND_FOE_NOT_ON_RIGHT:
                if (f->opponent_angle <= 0.0f && f->opponent_angle_abs >= QUARTER_TURN)
                    return 0;
                break;
            case SC_COND_SECTOR_FRONT:
                if (f->hit_sector != SC_SECTOR_FRONT)
                    return 0;
                break;
            case SC_COND_SECTOR_LEFT:
                if (f->hit_sector != SC_SECTOR_LEFT)
                    return 0;
                break;
            case SC_COND_SECTOR_RIGHT:
                if (f->hit_sector != SC_SECTOR_RIGHT)
                    return 0;
                break;
            case SC_COND_SECTOR_BACK:
                if (f->hit_sector != SC_SECTOR_BACK)
                    return 0;
                break;
            case SC_COND_FOE_SECTOR_FRONT:
                if (foe->hit_sector != SC_SECTOR_FRONT)
                    return 0;
                break;
            case SC_COND_FOE_SECTOR_LEFT:
                if (foe->hit_sector != SC_SECTOR_LEFT)
                    return 0;
                break;
            case SC_COND_FOE_SECTOR_RIGHT:
                if (foe->hit_sector != SC_SECTOR_RIGHT)
                    return 0;
                break;
            case SC_COND_FOE_SECTOR_BACK:
                if (foe->hit_sector != SC_SECTOR_BACK)
                    return 0;
                break;
            /* Motion and attack. */
            case SC_COND_PLAYING_FORWARD:
                if (f->speed < 0.0f)
                    return 0;
                break;
            case SC_COND_PLAYING_BACKWARD:
                if (f->speed >= 0.0f)
                    return 0;
                break;
            case SC_COND_ATTACK_LANDED:
                if (f->attack_result < 1)
                    return 0;
                break;
            case SC_COND_ATTACK_PENDING:
                if (f->attack_result != 0)
                    return 0;
                break;
            case SC_COND_IN_RECOVERY:
                if (f->attack_phase != SC_ATTACK_RECOVERY)
                    return 0;
                break;
            case SC_COND_FOE_COUNTER_FLAGS:
                if (!(foe->counter_flags & arg))
                    return 0;
                break;
            case SC_COND_FOE_ATTACKING:
                if (foe->attack_phase <= 0)
                    return 0;
                break;
            case SC_COND_FOE_NOT_ATTACKING:
                if (foe->attack_phase > 0)
                    return 0;
                break;
            case SC_COND_FOE_ATTACKING_STANDING:
                if (foe->attack_phase <= 0 || foe->crouching != 0 || foe->lying != 0 ||
                    foe->airborne != 0)
                    return 0;
                break;
            case SC_COND_FOE_ATTACKING_CROUCHING:
                if (foe->attack_phase <= 0 || foe->crouching == 0)
                    return 0;
                break;
            case SC_COND_FOE_SWING_IS:
                if (foe->attack_swing != arg)
                    return 0;
                break;
            case SC_COND_FOE_SWING_HAS:
                if (!(foe->attack_swing & arg))
                    return 0;
                break;
            case SC_COND_FOE_LIMBS_ARE:
                if (foe->attack_limbs != arg)
                    return 0;
                break;
            case SC_COND_FOE_LIMBS_HAVE:
                if (!(foe->attack_limbs & arg))
                    return 0;
                break;
            case SC_COND_FOE_ATTACK_CODE_IS:
                if ((foe->attack->unk_1E & HEIGHT_CODE_MASK) != arg)
                    return 0;
                break;
            case SC_COND_FOE_ATTACK_CODE_HAS:
                if (!(foe->attack->unk_1E & arg))
                    return 0;
                break;
            case 98:
                if (foe->attack == 0)
                    return 0;
                if (foe->attack->unk_05 == arg)
                    return 0;
                break;
            case 99:
                if (foe->attack == 0)
                    return 0;
                if (foe->attack->unk_05 == arg)
                    return 0;
                break;
            case 100:
                if (foe->attack == 0)
                    return 0;
                if (foe->attack->unk_05 == arg)
                    return 0;
                break;
            case 177:
                if (f->attack == 0)
                    return 0;
                if (f->attack->unk_05 == arg)
                    return 0;
                break;
            case 178:
                if (f->attack == 0)
                    return 0;
                if (f->attack->unk_05 == arg)
                    return 0;
                break;
            case 179:
                if (f->attack == 0)
                    return 0;
                if (f->attack->unk_05 == arg)
                    return 0;
                break;
            case SC_COND_SET_CANCEL:
                f->cancel = 1;
                break;
            case SC_COND_CHARGED:
                if (f->charge_state < SC_CHARGE_AURA_RISE)
                    return 0;
                break;
            case SC_COND_NOT_CHARGED:
                if (f->charge_state >= SC_CHARGE_AURA_RISE)
                    return 0;
                break;
            /* Where a hit landed on the opponent, by the fighter's own stance. */
            case SC_COND_STANDING_AT_FOE_FRONT:
                if (f->attack_result == -1 || foe->hit_sector != SC_SECTOR_FRONT ||
                    f->crouching != 0 || f->lying != 0)
                    return 0;
                break;
            case SC_COND_STANDING_AT_FOE_BACK:
                if (f->attack_result == -1 || foe->hit_sector != SC_SECTOR_BACK ||
                    f->crouching != 0 || f->lying != 0)
                    return 0;
                break;
            case SC_COND_STANDING_AT_FOE_LEFT:
                if (f->attack_result == -1 || foe->hit_sector != SC_SECTOR_LEFT ||
                    f->crouching != 0 || f->lying != 0)
                    return 0;
                break;
            case SC_COND_STANDING_AT_FOE_RIGHT:
                if (f->attack_result == -1 || foe->hit_sector != SC_SECTOR_RIGHT ||
                    f->crouching != 0 || f->lying != 0)
                    return 0;
                break;
            case SC_COND_CROUCHING_AT_FOE_FRONT:
                if (f->attack_result == -1 || foe->hit_sector != SC_SECTOR_FRONT ||
                    f->crouching == 0 || f->lying != 0)
                    return 0;
                break;
            case SC_COND_CROUCHING_AT_FOE_BACK:
                if (f->attack_result == -1 || foe->hit_sector != SC_SECTOR_BACK ||
                    f->crouching == 0 || f->lying != 0)
                    return 0;
                break;
            case SC_COND_CROUCHING_AT_FOE_LEFT:
                if (f->attack_result == -1 || foe->hit_sector != SC_SECTOR_LEFT ||
                    f->crouching == 0 || f->lying != 0)
                    return 0;
                break;
            case SC_COND_CROUCHING_AT_FOE_RIGHT:
                if (f->attack_result == -1 || foe->hit_sector != SC_SECTOR_RIGHT ||
                    f->crouching == 0 || f->lying != 0)
                    return 0;
                break;
            case SC_COND_AT_FOE_FRONT:
                if (f->attack_result == -1 || foe->hit_sector != SC_SECTOR_FRONT || f->lying != 0)
                    return 0;
                break;
            case SC_COND_AT_FOE_BACK:
                if (f->attack_result == -1 || foe->hit_sector != SC_SECTOR_BACK || f->lying != 0)
                    return 0;
                break;
            case SC_COND_AT_FOE_LEFT:
                if (f->attack_result == -1 || foe->hit_sector != SC_SECTOR_LEFT || f->lying != 0)
                    return 0;
                break;
            case SC_COND_AT_FOE_RIGHT:
                if (f->attack_result == -1 || foe->hit_sector != SC_SECTOR_RIGHT || f->lying != 0)
                    return 0;
                break;
            /* Timers and input. */
            case SC_COND_DOWN_TIME_OVER:
                if (f->down_time > 0.0f)
                    return 0;
                break;
            case SC_COND_STUN_TIME_OVER:
                if (f->stun_time > 0.0f)
                    return 0;
                break;
            case SC_COND_STUN_TIME_AT_MOST:
                if (arg < f->stun_time)
                    return 0;
                break;
            case SC_COND_FRAMES_LEFT_AT_MOST:
                if (f->early_end_frame - f->tick > arg)
                    return 0;
                break;
            case SC_COND_COMMAND_INPUT:
                if (input_match_command(f, arg) == 0)
                    return 0;
                break;
            case SC_COND_COMMAND_INPUT_STRICT:
                if (input_match_command_strict(f, arg) == 0)
                    return 0;
                break;
            /* The match and the characters. */
            case SC_COND_MODE_CLEARED:
                if (g_match.scene != SC_SCENE_MODE_CLEAR || f->defeat_kind != SC_DEFEAT_NONE)
                    return 0;
                break;
            case SC_COND_WON_ROUND:
                if (f->ringout_phase >= 1)
                    return 0;
                if (g_match.scene != SC_SCENE_RESULT && g_match.scene != SC_SCENE_DEMO_SHOWCASE)
                    return 0;
                if (f->defeat_kind != SC_DEFEAT_NONE)
                    return 0;
                break;
            case SC_COND_LOST_ROUND:
                if (f->ringout_phase >= 1)
                    return 0;
                switch (f->defeat_kind) {
                case SC_DEFEAT_NONE:
                    return 0;
                case 5:
                    return 0;
                }
                break;
            case 171:
                if (f->profile->unk_13 != arg)
                    return 0;
                break;
            case 172:
                if (foe->profile->unk_13 != arg)
                    return 0;
                break;
            case SC_COND_RANDOM_CHANCE:
                if ((rand() & RAND_BITS) * (1.0f / 32768.0f) < 1.0f / arg)
                    return 0;
                break;
            case SC_COND_FOE_GUARD_STUNNED:
                if (foe->stun_time <= 0.0f || foe->guard == 0)
                    return 0;
                break;
            case SC_COND_RIVAL_INTRO_HUMAN:
                if (g_match.scene != SC_SCENE_INTRO_RIVAL || f->control_type != SC_CONTROL_HUMAN)
                    return 0;
                break;
            case SC_COND_RIVAL_INTRO_CPU:
                if (g_match.scene != SC_SCENE_INTRO_RIVAL || f->control_type != SC_CONTROL_CPU)
                    return 0;
                break;
            case SC_COND_STYLE_IS:
                if (f->style != arg)
                    return 0;
                break;
            case SC_COND_FOE_STYLE_IS:
                if (foe->style != arg)
                    return 0;
                break;
            case SC_COND_SAME_STYLE:
                if (f->style != foe->style)
                    return 0;
                break;
            case SC_COND_ANNOUNCER_CHARACTER:
                if (arg == 1) {
                    if (f->announcer_character != SC_CHAR_MITSURUGI &&
                        f->announcer_character != SC_CHAR_ARTHUR)
                        return 0;
                } else {
                    if (f->announcer_character != arg)
                        return 0;
                }
                break;
            case SC_COND_FOE_ANNOUNCER_CHARACTER:
                if (arg == 1) {
                    if (foe->announcer_character != SC_CHAR_MITSURUGI &&
                        foe->announcer_character != SC_CHAR_ARTHUR)
                        return 0;
                } else {
                    if (foe->announcer_character != arg)
                        return 0;
                }
                break;
            case SC_COND_SAME_ANNOUNCER_CHARACTER:
                if (f->announcer_character != foe->announcer_character)
                    return 0;
                break;
            case 175:
                if (f->unk_5C28 != 0)
                    return 0;
                break;
            case 176:
                if (f->unk_5C28 == 0)
                    return 0;
                break;
            case SC_COND_ON_LEFT_SIDE:
                if (f->on_right_side != 0)
                    return 0;
                break;
            case SC_COND_ON_RIGHT_SIDE:
                if (f->on_right_side == 0)
                    return 0;
                break;
            case SC_COND_ON_LEFT_SIDE_TURNED:
                if (f->on_right_side != 0 || f->back_turned == 0)
                    return 0;
                break;
            case SC_COND_ON_RIGHT_SIDE_TURNED:
                if (f->on_right_side == 0 || f->back_turned == 0)
                    return 0;
                break;
            case SC_COND_FACING_SIDE_0:
                if (g_script_facing_side0 == 0)
                    return 0;
                break;
            case SC_COND_FACING_SIDE_1:
                if (g_script_facing_side1 == 0)
                    return 0;
                break;
            case SC_COND_LANDS_WITHIN:
                if (arg < f->frames_to_landing)
                    return 0;
                break;
            case SC_COND_FOE_MOVE_NUMBER:
                if (foe->move_number != arg)
                    return 0;
                break;
            case SC_COND_ROUND_NUMBER:
                if (g_match.round_number != arg)
                    return 0;
                break;
            case SC_COND_LAST_ROUND:
                if (g_match.round_number < g_match.max_rounds)
                    return 0;
                break;
            case SC_COND_SCENE_IS:
                if (arg == 0) {
                    if (g_match.scene != SC_SCENE_READY && g_match.scene != SC_SCENE_INTRO_BOTH &&
                        g_match.scene != SC_SCENE_INTRO_NEW_FIGHTER)
                        return 0;
                } else {
                    if (g_match.scene != arg)
                        return 0;
                }
                break;
            case SC_COND_MOTION_ID:
                if (f->motion_id != arg)
                    return 0;
                break;
            case SC_COND_NOT_VERSUS:
            case SC_COND_NOT_VERSUS_2:
                if (g_match.is_versus != 0)
                    return 0;
                break;
            case SC_COND_VERSUS:
            case SC_COND_VERSUS_2:
                if (g_match.is_versus == 0)
                    return 0;
                break;
            case SC_COND_SOLO_CPU:
                if (g_match.is_versus != 0 || f->control_type == SC_CONTROL_HUMAN)
                    return 0;
                break;
            case SC_COND_SOLO_HUMAN:
                if (g_match.is_versus != 0 || f->control_type != SC_CONTROL_HUMAN)
                    return 0;
                break;
            case SC_COND_VERSUS_STREAK_SIDE:
                if (g_match.is_versus == 0 || g_match.streak_side != f->side)
                    return 0;
                break;
            case SC_COND_VERSUS_NOT_STREAK_SIDE:
                if (g_match.is_versus == 0 || g_match.streak_side == f->side)
                    return 0;
                break;
            case SC_COND_SOLO_STAGE_NUMBER:
                if (g_match.is_versus != 0 || g_match.stage_number != arg - 1)
                    return 0;
                break;
            case SC_COND_STAGE_ROW:
                if (g_match.stage_base_index != arg)
                    return 0;
                break;
            case SC_COND_STREAK_SIDE_OR_HUMAN:
                if (g_match.is_versus != 0) {
                    if (f->side != g_match.streak_side)
                        return 0;
                } else {
                    if (f->control_type == SC_CONTROL_CPU)
                        return 0;
                }
                break;
            case SC_COND_NOT_STREAK_SIDE_OR_CPU:
                if (g_match.is_versus != 0) {
                    if (f->side == g_match.streak_side)
                        return 0;
                } else {
                    if (f->control_type != SC_CONTROL_CPU)
                        return 0;
                }
                break;
            /* How a falling body is turned. */
            case SC_COND_ROLL_QUADRANT:
                if (f->lying_roll_quadrant != arg)
                    return 0;
                break;
            case SC_COND_ROLL_NOT_MINUS:
                if (f->lying_roll_direction == -1)
                    return 0;
                break;
            case SC_COND_ROLL_NOT_PLUS:
                if (f->lying_roll_direction == 1)
                    return 0;
                break;
            case SC_COND_PITCH_QUADRANT:
                if (f->lying_pitch_quadrant != arg)
                    return 0;
                break;
            case SC_COND_PITCH_NOT_MINUS:
                if (f->lying_pitch_direction == -1)
                    return 0;
                break;
            case SC_COND_PITCH_NOT_PLUS:
                if (f->lying_pitch_direction == 1)
                    return 0;
                break;
            /* Moves waiting to start, script counter and weapon form. */
            case SC_COND_MOVE_DELAYED:
                if (f->next_move_delay <= 0)
                    return 0;
                break;
            case SC_COND_MOVE_DELAYED_IN_REACTION:
                if (f->next_move_delay <= 0)
                    return 0;
                if (f->reaction == SC_REACTION_NONE)
                    return 0;
                break;
            case SC_COND_MOVE_DELAYED_GUARDING:
                if (f->next_move_delay <= 0)
                    return 0;
                if (f->guard == 0)
                    return 0;
                break;
            case SC_COND_MOVE_READY:
                if (f->next_move_delay > 0)
                    return 0;
                break;
            case SC_COND_MOVE_READY_IN_REACTION:
                if (f->next_move_delay > 0)
                    return 0;
                if (f->reaction == SC_REACTION_NONE)
                    return 0;
                break;
            case SC_COND_MOVE_READY_NOT_GUARDING:
                if (f->next_move_delay > 0)
                    return 0;
                if (f->guard > 0)
                    return 0;
                break;
            case SC_COND_COUNTER_IS:
                if (f->script_counter != arg)
                    return 0;
                break;
            case SC_COND_COUNTER_AT_LEAST:
                if (f->script_counter < arg)
                    return 0;
                break;
            case SC_COND_COUNTER_AT_MOST:
                if (f->script_counter > arg)
                    return 0;
                break;
            case SC_COND_WHIP_EXTENDED:
                if (f->whip_extended == 0)
                    return 0;
                break;
            case SC_COND_WHIP_NOT_EXTENDED:
                if (f->whip_extended != 0)
                    return 0;
                break;
            case SC_COND_FORM_IS:
                if (f->form != arg)
                    return 0;
                break;
            case SC_COND_MOVEMENT_BUILDUP:
                if (f->movement_buildup < arg / SC_FIXED_ONE)
                    return 0;
                break;
            case SC_COND_FOE_MOVEMENT_BUILDUP:
                if (foe->movement_buildup < arg / SC_FIXED_ONE)
                    return 0;
                break;
            case 173:
                if (g_match.unk_016C > arg)
                    return 0;
                break;
            case SC_COND_REGION:
                if (g_system_region != arg)
                    return 0;
                break;
            case SC_COND_FOE_ATTACK_CODE_SET_CANCEL:
                if ((foe->attack->unk_1E & HEIGHT_CODE_MASK) != arg)
                    return 0;
                f->cancel = 1;
                break;
            case SC_COND_FOE_GROUNDED_SET_CANCEL:
                if (foe->airborne != 0)
                    return 0;
                if (foe->air_flags != 0)
                    return 0;
                f->cancel = 1;
                break;
            case SC_COND_LANDED_ON_HIGH_CATCH:
                if (f->attack_result < 1)
                    return 0;
                if ((foe->attack->unk_1E & HEIGHT_CODE_MASK) != SC_HEIGHT_HIGH_CATCH)
                    return 0;
                break;
            case SC_COND_LANDED_ON_HIGH:
                if (f->attack_result < 1 ||
                    (foe->attack->unk_1E & HEIGHT_CODE_MASK) != SC_HEIGHT_HIGH)
                    return 0;
                break;
            case SC_COND_LANDED_ON_MID:
                if (f->attack_result < 1 ||
                    (foe->attack->unk_1E & HEIGHT_CODE_MASK) != SC_HEIGHT_MID)
                    return 0;
                break;
            case SC_COND_LANDED_ON_MID_GROUND:
                if (f->attack_result < 1 ||
                    (foe->attack->unk_1E & HEIGHT_CODE_MASK) != SC_HEIGHT_MID_GROUND)
                    return 0;
                break;
            case SC_COND_LANDED_ON_LOW:
                if (f->attack_result < 1 ||
                    (foe->attack->unk_1E & HEIGHT_CODE_MASK) != SC_HEIGHT_LOW_NO_AIR)
                    return 0;
                break;
            case SC_COND_LANDED_ON_LOW_GROUND:
                if (f->attack_result < 1 ||
                    (foe->attack->unk_1E & HEIGHT_CODE_MASK) != SC_HEIGHT_LOW_GROUND_NO_AIR)
                    return 0;
                break;
            case SC_COND_LANDED_ON_SPECIAL_MID:
                if (f->attack_result < 1 ||
                    (foe->attack->unk_1E & HEIGHT_CODE_MASK) != SC_HEIGHT_SPECIAL_MID)
                    return 0;
                break;
            case SC_COND_LANDED_ON_SPECIAL_MID_GROUND:
                if (f->attack_result < 1 ||
                    (foe->attack->unk_1E & HEIGHT_CODE_MASK) != SC_HEIGHT_SPECIAL_MID_GROUND)
                    return 0;
                break;
            case SC_COND_LANDED_ON_SPECIAL_MID_NO_AIR:
                if (f->attack_result < 1 ||
                    (foe->attack->unk_1E & HEIGHT_CODE_MASK) != SC_HEIGHT_SPECIAL_MID_NO_AIR)
                    return 0;
                break;
            case 43:
                break;
            default:
                break;
            }
    }
    return 1;
}

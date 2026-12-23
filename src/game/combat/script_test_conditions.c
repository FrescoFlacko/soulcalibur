/* @unit 8c019c20-8c01bde0 @fill 00 -round=zero -speed */
/* Runs `n` tests of a move script, from `first` on, against a fighter and the opponent: 1 if all pass, 0 at the first that
 * fails. Codes from 0x8000 are not tests; they are copied to the fighter. */

typedef struct Fighter Fighter;
typedef struct { unsigned short op; short arg; } Test;
typedef struct { float m[3][4]; float x, y, z, w; } Mtx;
typedef struct { char pad_00[0x13]; unsigned char unk_13; } Profile;
typedef struct { char pad_00[5]; unsigned char unk_05; char pad_06[0x18]; unsigned short unk_1E; } Attack;
typedef struct {
    char pad_0000[0x70];
    int unk_0070;
    int scene;
    char pad_0078[0xF4];
    int unk_016C;
    char pad_0170[0x40];
    int stage_base_index;
    char pad_01B4[0x150];
    int win_count;
    char pad_0308[0x4];
    int unk_030C;
    char pad_0310[0x18];
    int is_versus;
    char pad_032C[0x10];
    int win_streak_side;
} GameState;
struct Fighter {
    char pad_0000[0x5C0C];
    int side;
    char pad_5C10[0x4];
    int cpu;
    char pad_5C18[0x10];
    int unk_5C28;
    char pad_5C2C[0x9C];
    int character;
    char pad_5CCC[0xC];
    Profile *profile;
    char pad_5CDC[0x8];
    int screen_side;
    char pad_5CE8[0x40];
    int style;
    char pad_5D2C[0xC];
    Fighter *opponent;
    char pad_5D3C[0x10];
    int unk_5D4C;
    int unk_5D50;
    char pad_5D54[0x60];
    Mtx *joints;
    Mtx *body_node;
    char pad_5DBC[0x1B5C];
    float opponent_angle;
    float opponent_angle_abs;
    char pad_7920[0x18];
    int lying_roll_sign;
    int lying_pitch_sign;
    char pad_7940[0x8];
    int opponent_direction;
    int lying_roll;
    int lying_pitch;
    char pad_7954[0x28];
    float opponent_distance;
    char pad_7980[0xC];
    float velocity_y;
    char pad_7990[0xC];
    float knockback_y;
    char pad_79A0[0x64];
    int motion_number;
    char pad_7A08[0x60];
    int move_wait;
    char pad_7A6C[0x4];
    int cancel;
    char pad_7A74[0x2C];
    int move_end_frame;
    char pad_7AA4[0x4];
    float motion_speed;
    char pad_7AAC[0x1C];
    int motion_frame;
    char pad_7ACC[0xB0];
    Test *tests[2];
    char pad_7B84[0x80];
    Attack *attack;
    char pad_7C08[0x24];
    int script_variable;
    char pad_7C30[0xC];
    int move;
    int move_set;
    char pad_7C44[0x10];
    int running;
    int reaction;
    int lying_side;
    int facing_away;
    int crouching;
    int down;
    int airborne;
    int unk_7C70;
    char pad_7C74[0x4];
    int unk_7C78;
    char pad_7C7C[0x4];
    int guarding;
    char pad_7C84[0x4];
    int rising;
    char pad_7C8C[0x4];
    int attack_phase;
    char pad_7C94[0x8];
    int unk_7C9C;
    int unk_7CA0;
    int unk_7CA4;
    char pad_7CA8[0x1C];
    int ko_state;
    char pad_7CC8[0x5C];
    int charge_level;
    char pad_7D28[0x60];
    int hit_level;
    int attack_result;
    char pad_7D90[0x5C];
    int swing_type;
    char pad_7DF0[0x4C];
    float unk_7E3C;
    char pad_7E40[0x8];
    float unk_7E48;
    char pad_7E4C[0x18];
    int counter_kind;
    char pad_7E68[0x30];
    int ringout_state;
    char pad_7E9C[0x10];
    float ground_y;
    float frames_to_landing;
    int unk_7EB4;
    char pad_7EB8[0x20];
    float run_buildup;
    char pad_7EDC[0x5C];
    Test orders[8];
    int order_count;
};

extern GameState g_match;
extern int g_script_opponent_on_left, g_script_opponent_on_right, g_script_facing_side0, g_script_facing_side1, g_system_region;
extern int rand(void);
extern int input_match_command(Fighter *f, int n);
extern int input_match_command_strict(Fighter *f, int n);

int script_test_conditions(Fighter *f, int first, int n)
{
    register Test *test;
    register Fighter *foe;
    register Test *out;
    register int op;
    register int arg;
    Mtx *node;

    foe = f->opponent;
    out = f->orders;
    test = f->tests[f->move_set] + first;
    for (; n > 0; test++, n--) {
        op = test->op;
        arg = test->arg;
        if (op >= 0x8000) {
            *out = *test;
            f->order_count++;
            out++;
        } else switch (op) {
            case 0:
                return 1;
            case 1:
                if (arg == 0) {
                    node = f->body_node;
                } else {
                    node = &f->joints[arg];
                }
                if (f->unk_7EB4 == 0 && node->y + -0.1f > f->ground_y) return 0;
                if (f->velocity_y > 0.0f) return 0;
                if (f->knockback_y > 0.0f) return 0;
                break;
            case 2:
                if (foe->crouching != 0 || foe->down != 0 || foe->airborne != 0) return 0;
                break;
            case 3:
                if (foe->crouching == 0 || foe->down != 0) return 0;
                break;
            case 6:
                if (foe->airborne == 0) return 0;
                break;
            case 7:
                if (foe->airborne != 0) return 0;
                break;
            case 8:
                if (f->opponent_distance >= arg / 1000.0f) return 0;
                break;
            case 9:
                if (arg / 1000.0f >= f->opponent_distance) return 0;
                break;
            case 64:
                if (f->unk_7C70 == 0) return 0;
                break;
            case 65:
                if (f->unk_7C70 != 0) return 0;
                break;
            case 67:
                if (foe->unk_7C70 == 0) return 0;
                break;
            case 68:
                if (foe->unk_7C70 != 0) return 0;
                break;
            case 128:
                if (f->unk_7C9C == 0) return 0;
                break;
            case 129:
                if (f->unk_7C9C != 0) return 0;
                break;
            case 130:
                if (f->running == 0) return 0;
                break;
            case 131:
                if (f->running != 0) return 0;
                break;
            case 132:
                if (f->unk_7C78 == 0) return 0;
                break;
            case 133:
                if (f->unk_7C78 != 0) return 0;
                break;
            case 134:
                if (f->unk_7C78 == 0 || f->running == 0) return 0;
                break;
            case 135:
                if (f->unk_7C78 != 0 && f->running != 0) return 0;
                break;
            case 136:
                if (foe->unk_7C9C == 0) return 0;
                break;
            case 137:
                if (foe->unk_7C9C != 0) return 0;
                break;
            case 138:
                if (foe->running == 0) return 0;
                break;
            case 139:
                if (foe->running != 0) return 0;
                break;
            case 140:
                if (foe->unk_7C78 == 0) return 0;
                break;
            case 141:
                if (foe->unk_7C78 != 0) return 0;
                break;
            case 142:
                if (foe->unk_7C78 == 0 || foe->running == 0) return 0;
                break;
            case 143:
                if (foe->unk_7C78 != 0 && foe->running != 0) return 0;
                break;
            case 192:
                switch (arg) {
                    case 0:
                        break;
                    case 1:
                        if (foe->guarding == 0 || foe->crouching == 0) return 0;
                        break;
                    case 2:
                        if (foe->guarding == 0 || foe->crouching != 0) return 0;
                        break;
                    case 3:
                        if (foe->guarding == 0) return 0;
                        break;
                }
                break;
            case 193:
                switch (arg) {
                    case 0:
                        break;
                    case 1:
                        if (foe->guarding != 0 && foe->crouching != 0) return 0;
                        break;
                    case 2:
                        if (foe->guarding != 0 && foe->crouching == 0) return 0;
                        break;
                    case 3:
                        if (foe->guarding != 0) return 0;
                        break;
                }
                break;
            case 106:
                if (f->down == 0) return 0;
                break;
            case 107:
                if (f->down != 0) return 0;
                break;
            case 108:
                if (f->down == 0 || f->lying_side <= 0) return 0;
                break;
            case 109:
                if (f->down != 0 && f->lying_side > 0) return 0;
                break;
            case 110:
                if (f->down == 0 || f->lying_side >= 0) return 0;
                break;
            case 111:
                if (f->down != 0 && f->lying_side < 0) return 0;
                break;
            case 112:
                if (f->rising == 0) return 0;
                break;
            case 113:
                if (f->rising != 0) return 0;
                break;
            case 114:
                if (f->unk_7CA0 == 0) return 0;
                break;
            case 115:
                if (f->unk_7CA0 != 0) return 0;
                break;
            case 116:
                if (f->unk_7CA4 == 0) return 0;
                break;
            case 117:
                if (f->unk_7CA4 != 0) return 0;
                break;
            case 4:
                if (foe->down == 0) return 0;
                break;
            case 5:
                if (foe->down != 0) return 0;
                break;
            case 118:
                if (foe->down == 0 || foe->lying_side <= 0) return 0;
                break;
            case 119:
                if (foe->down != 0 && foe->lying_side > 0) return 0;
                break;
            case 120:
                if (foe->down == 0 || foe->lying_side >= 0) return 0;
                break;
            case 121:
                if (foe->down != 0 && foe->lying_side < 0) return 0;
                break;
            case 122:
                if (foe->rising == 0) return 0;
                break;
            case 123:
                if (foe->rising != 0) return 0;
                break;
            case 124:
                if (foe->unk_7CA0 == 0) return 0;
                break;
            case 125:
                if (foe->unk_7CA0 != 0) return 0;
                break;
            case 126:
                if (foe->unk_7CA4 == 0) return 0;
                break;
            case 127:
                if (foe->unk_7CA4 != 0) return 0;
                break;
            case 10:
                if (f->opponent_angle_abs < 0.25f) return 0;
                break;
            case 147:
                if (f->opponent_angle_abs >= 0.25f) return 0;
                break;
            case 11:
                if (g_script_opponent_on_left == 0) return 0;
                break;
            case 148:
                if (f->opponent_angle >= 0.0f && f->opponent_angle_abs >= 0.25f) return 0;
                break;
            case 12:
                if (g_script_opponent_on_right == 0) return 0;
                break;
            case 149:
                if (f->opponent_angle <= 0.0f && f->opponent_angle_abs >= 0.25f) return 0;
                break;
            case 13:
                if (f->opponent_direction != 0) return 0;
                break;
            case 14:
                if (f->opponent_direction != 2) return 0;
                break;
            case 15:
                if (f->opponent_direction != 1) return 0;
                break;
            case 16:
                if (f->opponent_direction != 3) return 0;
                break;
            case 17:
                if (foe->opponent_direction != 0) return 0;
                break;
            case 18:
                if (foe->opponent_direction != 2) return 0;
                break;
            case 19:
                if (foe->opponent_direction != 1) return 0;
                break;
            case 20:
                if (foe->opponent_direction != 3) return 0;
                break;
            case 21:
                if (f->motion_speed < 0.0f) return 0;
                break;
            case 22:
                if (f->motion_speed >= 0.0f) return 0;
                break;
            case 23:
                if (f->attack_result < 1) return 0;
                break;
            case 24:
                if (f->attack_result != 0) return 0;
                break;
            case 25:
                if (f->attack_phase != -1) return 0;
                break;
            case 26:
                if (!(foe->counter_kind & arg)) return 0;
                break;
            case 27:
                if (foe->attack_phase <= 0) return 0;
                break;
            case 28:
                if (foe->attack_phase > 0) return 0;
                break;
            case 29:
                if (foe->attack_phase <= 0 || foe->crouching != 0 || foe->down != 0 || foe->airborne != 0) return 0;
                break;
            case 30:
                if (foe->attack_phase <= 0 || foe->crouching == 0) return 0;
                break;
            case 92:
                if (foe->swing_type != arg) return 0;
                break;
            case 93:
                if (!(foe->swing_type & arg)) return 0;
                break;
            case 94:
                if (foe->hit_level != arg) return 0;
                break;
            case 95:
                if (!(foe->hit_level & arg)) return 0;
                break;
            case 96:
                if ((foe->attack->unk_1E & 0xFF) != arg) return 0;
                break;
            case 97:
                if (!(foe->attack->unk_1E & arg)) return 0;
                break;
            case 98:
                if (foe->attack == 0) return 0;
                if (foe->attack->unk_05 == arg) return 0;
                break;
            case 99:
                if (foe->attack == 0) return 0;
                if (foe->attack->unk_05 == arg) return 0;
                break;
            case 100:
                if (foe->attack == 0) return 0;
                if (foe->attack->unk_05 == arg) return 0;
                break;
            case 177:
                if (f->attack == 0) return 0;
                if (f->attack->unk_05 == arg) return 0;
                break;
            case 178:
                if (f->attack == 0) return 0;
                if (f->attack->unk_05 == arg) return 0;
                break;
            case 179:
                if (f->attack == 0) return 0;
                if (f->attack->unk_05 == arg) return 0;
                break;
            case 101:
                f->cancel = 1;
                break;
            case 198:
                if (f->charge_level < 6) return 0;
                break;
            case 199:
                if (f->charge_level >= 6) return 0;
                break;
            case 31:
                if (f->attack_result == -1 || foe->opponent_direction != 0 || f->crouching != 0 || f->down != 0) return 0;
                break;
            case 32:
                if (f->attack_result == -1 || foe->opponent_direction != 3 || f->crouching != 0 || f->down != 0) return 0;
                break;
            case 33:
                if (f->attack_result == -1 || foe->opponent_direction != 2 || f->crouching != 0 || f->down != 0) return 0;
                break;
            case 34:
                if (f->attack_result == -1 || foe->opponent_direction != 1 || f->crouching != 0 || f->down != 0) return 0;
                break;
            case 35:
                if (f->attack_result == -1 || foe->opponent_direction != 0 || f->crouching == 0 || f->down != 0) return 0;
                break;
            case 36:
                if (f->attack_result == -1 || foe->opponent_direction != 3 || f->crouching == 0 || f->down != 0) return 0;
                break;
            case 37:
                if (f->attack_result == -1 || foe->opponent_direction != 2 || f->crouching == 0 || f->down != 0) return 0;
                break;
            case 38:
                if (f->attack_result == -1 || foe->opponent_direction != 1 || f->crouching == 0 || f->down != 0) return 0;
                break;
            case 39:
                if (f->attack_result == -1 || foe->opponent_direction != 0 || f->down != 0) return 0;
                break;
            case 40:
                if (f->attack_result == -1 || foe->opponent_direction != 3 || f->down != 0) return 0;
                break;
            case 41:
                if (f->attack_result == -1 || foe->opponent_direction != 2 || f->down != 0) return 0;
                break;
            case 42:
                if (f->attack_result == -1 || foe->opponent_direction != 1 || f->down != 0) return 0;
                break;
            case 53:
                if (f->unk_7E48 > 0.0f) return 0;
                break;
            case 54:
                if (f->unk_7E3C > 0.0f) return 0;
                break;
            case 70:
                if (arg < f->unk_7E3C) return 0;
                break;
            case 82:
                if (f->move_end_frame - f->motion_frame > arg) return 0;
                break;
            case 55:
                if (input_match_command(f, arg) == 0) return 0;
                break;
            case 56:
                if (input_match_command_strict(f, arg) == 0) return 0;
                break;
            case 180:
                if (g_match.scene != 13 || f->ko_state != 0) return 0;
                break;
            case 57:
                if (f->ringout_state >= 1) return 0;
                if (g_match.scene != 24 && g_match.scene != 18) return 0;
                if (f->ko_state != 0) return 0;
                break;
            case 58:
                if (f->ringout_state >= 1) return 0;
                switch (f->ko_state) {
                    case 0:
                        return 0;
                    case 5:
                        return 0;
                }
                break;
            case 171:
                if (f->profile->unk_13 != arg) return 0;
                break;
            case 172:
                if (foe->profile->unk_13 != arg) return 0;
                break;
            case 154:
                if ((rand() & 0x7FFF) * (1.0f / 32768.0f) < 1.0f / arg) return 0;
                break;
            case 151:
                if (foe->unk_7E3C <= 0.0f || foe->guarding == 0) return 0;
                break;
            case 102:
                if (g_match.scene != 9 || f->cpu != 0) return 0;
                break;
            case 103:
                if (g_match.scene != 9 || f->cpu != 1) return 0;
                break;
            case 104:
                if (f->style != arg) return 0;
                break;
            case 105:
                if (foe->style != arg) return 0;
                break;
            case 156:
                if (f->style != foe->style) return 0;
                break;
            case 152:
                if (arg == 1) {
                    if (f->character != 1 && f->character != 10) return 0;
                } else {
                    if (f->character != arg) return 0;
                }
                break;
            case 153:
                if (arg == 1) {
                    if (foe->character != 1 && foe->character != 10) return 0;
                } else {
                    if (foe->character != arg) return 0;
                }
                break;
            case 155:
                if (f->character != foe->character) return 0;
                break;
            case 175:
                if (f->unk_5C28 != 0) return 0;
                break;
            case 176:
                if (f->unk_5C28 == 0) return 0;
                break;
            case 59:
                if (f->screen_side != 0) return 0;
                break;
            case 60:
                if (f->screen_side == 0) return 0;
                break;
            case 61:
                if (f->screen_side != 0 || f->facing_away == 0) return 0;
                break;
            case 62:
                if (f->screen_side == 0 || f->facing_away == 0) return 0;
                break;
            case 73:
                if (g_script_facing_side0 == 0) return 0;
                break;
            case 74:
                if (g_script_facing_side1 == 0) return 0;
                break;
            case 63:
                if (arg < f->frames_to_landing) return 0;
                break;
            case 66:
                if (foe->move != arg) return 0;
                break;
            case 69:
                if (g_match.unk_0070 != arg) return 0;
                break;
            case 167:
                if (g_match.unk_0070 < g_match.unk_030C) return 0;
                break;
            case 150:
                if (arg == 0) {
                    if (g_match.scene != 0 && g_match.scene != 4 && g_match.scene != 5) return 0;
                } else {
                    if (g_match.scene != arg) return 0;
                }
                break;
            case 75:
                if (f->motion_number != arg) return 0;
                break;
            case 157:
            case 160:
                if (g_match.is_versus != 0) return 0;
                break;
            case 158:
            case 159:
                if (g_match.is_versus == 0) return 0;
                break;
            case 163:
                if (g_match.is_versus != 0 || f->cpu == 0) return 0;
                break;
            case 164:
                if (g_match.is_versus != 0 || f->cpu != 0) return 0;
                break;
            case 161:
                if (g_match.is_versus == 0 || g_match.win_streak_side != f->side) return 0;
                break;
            case 162:
                if (g_match.is_versus == 0 || g_match.win_streak_side == f->side) return 0;
                break;
            case 169:
                if (g_match.is_versus != 0 || g_match.win_count != arg - 1) return 0;
                break;
            case 170:
                if (g_match.stage_base_index != arg) return 0;
                break;
            case 165:
                if (g_match.is_versus != 0) {
                    if (f->side != g_match.win_streak_side) return 0;
                } else {
                    if (f->cpu == 1) return 0;
                }
                break;
            case 166:
                if (g_match.is_versus != 0) {
                    if (f->side == g_match.win_streak_side) return 0;
                } else {
                    if (f->cpu != 1) return 0;
                }
                break;
            case 83:
                if (f->lying_roll != arg) return 0;
                break;
            case 84:
                if (f->lying_roll_sign == -1) return 0;
                break;
            case 85:
                if (f->lying_roll_sign == 1) return 0;
                break;
            case 86:
                if (f->lying_pitch != arg) return 0;
                break;
            case 87:
                if (f->lying_pitch_sign == -1) return 0;
                break;
            case 88:
                if (f->lying_pitch_sign == 1) return 0;
                break;
            case 76:
                if (f->move_wait <= 0) return 0;
                break;
            case 77:
                if (f->move_wait <= 0) return 0;
                if (f->reaction == 0) return 0;
                break;
            case 78:
                if (f->move_wait <= 0) return 0;
                if (f->guarding == 0) return 0;
                break;
            case 79:
                if (f->move_wait > 0) return 0;
                break;
            case 80:
                if (f->move_wait > 0) return 0;
                if (f->reaction == 0) return 0;
                break;
            case 81:
                if (f->move_wait > 0) return 0;
                if (f->guarding > 0) return 0;
                break;
            case 89:
                if (f->script_variable != arg) return 0;
                break;
            case 90:
                if (f->script_variable < arg) return 0;
                break;
            case 91:
                if (f->script_variable > arg) return 0;
                break;
            case 144:
                if (f->unk_5D4C == 0) return 0;
                break;
            case 145:
                if (f->unk_5D4C != 0) return 0;
                break;
            case 181:
                if (f->unk_5D50 != arg) return 0;
                break;
            case 194:
                if (f->run_buildup < arg / 4096.0f) return 0;
                break;
            case 195:
                if (foe->run_buildup < arg / 4096.0f) return 0;
                break;
            case 173:
                if (g_match.unk_016C > arg) return 0;
                break;
            case 174:
                if (g_system_region != arg) return 0;
                break;
            case 182:
                if ((foe->attack->unk_1E & 0xFF) != arg) return 0;
                f->cancel = 1;
                break;
            case 196:
                if (foe->airborne != 0) return 0;
                if (foe->rising != 0) return 0;
                f->cancel = 1;
                break;
            case 183:
                if (f->attack_result < 1) return 0;
                if ((foe->attack->unk_1E & 0xFF) != 129) return 0;
                break;
            case 184:
                if (f->attack_result < 1 || (foe->attack->unk_1E & 0xFF) != 73) return 0;
                break;
            case 185:
                if (f->attack_result < 1 || (foe->attack->unk_1E & 0xFF) != 75) return 0;
                break;
            case 186:
                if (f->attack_result < 1 || (foe->attack->unk_1E & 0xFF) != 111) return 0;
                break;
            case 187:
                if (f->attack_result < 1 || (foe->attack->unk_1E & 0xFF) != 19) return 0;
                break;
            case 188:
                if (f->attack_result < 1 || (foe->attack->unk_1E & 0xFF) != 55) return 0;
                break;
            case 189:
                if (f->attack_result < 1 || (foe->attack->unk_1E & 0xFF) != 91) return 0;
                break;
            case 190:
                if (f->attack_result < 1 || (foe->attack->unk_1E & 0xFF) != 127) return 0;
                break;
            case 191:
                if (f->attack_result < 1 || (foe->attack->unk_1E & 0xFF) != 27) return 0;
                break;
            case 43:
                break;
            default:
                break;
        }
    }
    return 1;
}

/* @unit 8c012aa0-8c013aa0 -round=zero -speed */
/* A fighter's input and timing: directions seen from its side, command history, attack phase and counter hits. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

extern GameState g_match;
extern Tape g_battle_mode_work;
extern float g_hit_shake_amplitude_table[];
extern float g_wind_sway_scale;
extern void wind_update_fighter_gust(Hit *hit);
extern int g_input_direction_table[16];
extern int g_input_direction_table_mirrored[16];
extern unsigned short *g_input_command_table[];
extern void fighter_load_move_header(Fighter *p0, int n1, int n2);
extern short g_push_mode_table[];
extern int g_mission_max_attack_level[];
extern int attack_get_height_class(int n);
extern void fighter_set_hit_node_mask(Fighter *f, int a, int b);
extern float g_air_combo_damage_table[];
extern float math_fixed12_to_float(int angle);

void input_history_clear(Fighter *f, int v);

/* The code of a hit shake: frames above bit 8, the kind above bit 4, the row of the amplitude table below. */
#define SHAKE_KIND_SHIFT 4
#define SHAKE_NIBBLE 15
#define SHAKE_FRAMES_SHIFT 8
#define SHAKE_TO_SIDE 3
#define SHAKE_TO_OTHER_SIDE 4
#define SHAKE_DOWN 5
#define SHAKE_UP 6
#define SHAKE_WITH_SWING 7
#define SHAKE_ACROSS_A 8
#define SHAKE_ACROSS_B 9
#define SHAKE_PITCH 0.258f
#define SHAKE_ACROSS_PITCH 0.004f
#define SHAKE_FADE 0.9375f
#define SHAKE_LEAST_LEVEL 0.00078f

/* Starts a hit shake from a packed code: bits 0-3 pick the amplitude, bits 4-7 the direction and bits 8-15 the number
 * of frames. Directions 1 to 4 are relative to the way the fighter faces, 5 and 6 are up and down, 7 follows the
 * swing of the attack, and 8 and 9 go across the line between the fighters. "flip" takes the side of the opponent for
 * those last two. */
void hit_shake_setup(Fighter *f, Hit *hit, int code, int flip)
{
    int kind = (code >> SHAKE_KIND_SHIFT) & SHAKE_NIBBLE;
    int amplitude_index = SHAKE_NIBBLE & code;
    register int frames = (unsigned char)(code >> SHAKE_FRAMES_SHIFT);
    float frames_f = frames;
    float y = f->angle;
    Fighter *who;

    if (flip)
        who = f->opponent;
    else
        who = f;
    hit->kind = kind;
    hit->time = frames_f;
    hit->level = 1.0f;
    hit->amplitude = g_hit_shake_amplitude_table[amplitude_index];
    switch (kind) {
    case 0:
        break;
    case 1:
        hit->pitch = 0.0f;
        hit->yaw = y;
        break;
    case 2:
        hit->pitch = 0.0f;
        hit->yaw = y + 0.5f;
        break;
    case SHAKE_TO_SIDE:
        hit->pitch = 0.0f;
        hit->yaw = y + SC_QUARTER_TURN;
        break;
    case SHAKE_TO_OTHER_SIDE:
        hit->pitch = 0.0f;
        hit->yaw = y + -SC_QUARTER_TURN;
        break;
    case SHAKE_DOWN:
        hit->pitch = -SHAKE_PITCH;
        hit->yaw = 0.0f;
        break;
    case SHAKE_UP:
        hit->pitch = SHAKE_PITCH;
        hit->yaw = 0.0f;
        break;
    case SHAKE_WITH_SWING:
        hit->pitch = f->attack_swing_pitch;
        hit->yaw = y + f->attack_swing_yaw;
        break;
    case SHAKE_ACROSS_B:
        hit->pitch = SHAKE_ACROSS_PITCH;
        if (who->side != 0)
            hit->yaw = -g_match.fighter_angle + SC_QUARTER_TURN;
        else
            hit->yaw = -SC_QUARTER_TURN + -g_match.fighter_angle;
        break;
    case SHAKE_ACROSS_A:
        hit->pitch = SHAKE_ACROSS_PITCH;
        if (0 == who->side)
            hit->yaw = -g_match.fighter_angle + SC_QUARTER_TURN;
        else
            hit->yaw = -SC_QUARTER_TURN + -g_match.fighter_angle;
        break;
    }
}

void hit_shake_step(Fighter *f, Hit *hit)
{
    switch (hit->kind) {
    case 0:
        hit->wind_x = hit->wind_y = hit->wind_z = 0.0f;
        return;
        break;
    default:
        wind_update_fighter_gust(hit);
        break;
    }
    if (0.0f > (float)(--hit->time)) {
        hit->level = hit->level * SHAKE_FADE;
        if (!(hit->level > SHAKE_LEAST_LEVEL))
            hit->kind = 0;
    }
}

void fighter_update_hit_shakes(Fighter *f)
{
    Hit *hit;
    float k;

    hit_shake_step(f, (Hit *)&f->first_hit_shake);
    hit = (Hit *)&f->second_hit_shake;
    k = hit->amplitude;
    hit->amplitude *= g_wind_sway_scale;
    hit_shake_step(f, hit);
    hit->amplitude = k;
}

void input_clear_fighter(Fighter *f)
{
    f->buttons_held.i_7888 = f->buttons_pressed.i_7890 = 0;
    input_history_clear(f, 0);
}

/* Directions of the stick are numbered like the keys of a number pad. */
#define STICK_UP 8
#define DIRECTION_SHIFT 10
#define STICK_PRESSED_FIRST 10
#define STICK_DIRECTIONS 9
#define BUTTON_SHIFT 6
#define PRESSED_SHIFT 4

void input_decode_direction(Fighter *f)
{
    int key = f->buttons_held.i_7888;
    int flip = 0;
    int *dir;
    int now;
    int *time;
    int i;

    if (f->control_type == SC_CONTROL_CPU &&
        !(g_match.rule == SC_RULE_PRACTICE && g_battle_mode_work.unk_0000 == 2))
        f->on_right_side = 0;
    if (f->on_right_side == 0) {
        if (f->back_turned)
            flip = 1;
    } else {
        if (f->back_turned == 0)
            flip = 1;
    }
    if (!flip) {
        dir = g_input_direction_table;
        f->vertical_button_a = SC_PAD_UP;
        f->vertical_stick_a = STICK_UP;
        f->vertical_button_b = SC_PAD_DOWN;
        f->vertical_stick_b = 2;
        f->buttons_mirrored.i_788C = key;
    } else {
        dir = g_input_direction_table_mirrored;
        f->vertical_button_a = SC_PAD_DOWN;
        f->vertical_stick_a = 2;
        f->vertical_button_b = SC_PAD_UP;
        f->vertical_stick_b = STICK_UP;
        f->buttons_mirrored.i_788C = key & ~SC_PAD_LEFT_RIGHT;
        if (key & SC_PAD_LEFT)
            f->buttons_mirrored.i_788C |= SC_PAD_RIGHT;
        if (key & SC_PAD_RIGHT)
            f->buttons_mirrored.i_788C |= SC_PAD_LEFT;
    }
    f->stick.i_7898 = now = dir[(key & SC_PAD_DIRECTIONS) >> DIRECTION_SHIFT];
    f->stick_pressed = dir[(f->buttons_pressed.u_7890 & SC_PAD_DIRECTIONS) >> DIRECTION_SHIFT] +
                       STICK_PRESSED_FIRST;
    time = &f->dir_time[1];
    for (i = 1; i <= STICK_DIRECTIONS; i++, time++) {
        if (i == now)
            (*time)++;
        else
            *time = 0;
    }
    f->attack_held = (key & SC_BTN_ALL) >> BUTTON_SHIFT;
    f->attack_pressed = ((f->buttons_pressed.u_7890 & SC_BTN_ALL) >> BUTTON_SHIFT) << PRESSED_SHIFT;
}

/* The history of inputs is a ring. A command lists a gap, a key and a time for each step; keys from 0x100 up are directions. */
#define HISTORY_SIZE 256
#define HISTORY_LAST 255
#define COMMAND_END 0xffff
#define KEY_DIRECTION 0x100

void input_history_clear(Fighter *f, int mark)
{
    short *p = (short *)f->hist;
    int i;

    for (i = 0; i < HISTORY_SIZE; i++)
        *p++ = 0;
    if (mark) {
        f->hist[0].dir = mark;
        f->history_index = 1;
    } else
        f->history_index = 0;
}

void input_history_record(Fighter *f)
{
    f->hist[f->history_index].dir = f->stick.b_7898;
    f->hist[f->history_index].button = f->buttons_mirrored.u_788C >> BUTTON_SHIFT;
    if (++f->history_index >= HISTORY_SIZE)
        f->history_index = 0;
}

typedef struct {
    Hist *first;
} Ring;

int input_match_command(register Fighter *f, int command)
{
    register unsigned short *cmd = g_input_command_table[command];
    register Hist *p = f->hist;
    register Hist *first;
    Ring ring;
    int gap, key, len;

    ring.first = p;
    p += f->history_index - 1;
    first = ring.first;
    while ((gap = *cmd++) != COMMAND_END) {
        key = *cmd++;
        len = *cmd++;
        if (key >= KEY_DIRECTION) {
            key -= KEY_DIRECTION;
            while (gap--) {
                if (p < first)
                    p = &f->hist[HISTORY_LAST];
                if (key == p->dir)
                    goto hit1;
                p--;
            }
            return 0;
        hit1:
            while (len--) {
                if (p < first)
                    p = &f->hist[HISTORY_LAST];
                if (key != p->dir)
                    return 0;
                p--;
            }
        } else {
            while (gap--) {
                if (p < first)
                    p = &f->hist[HISTORY_LAST];
                if (p->button & key)
                    goto hit2;
                p--;
            }
            return 0;
        hit2:
            while (len--) {
                if (p < first)
                    p = &f->hist[HISTORY_LAST];
                if (!(p->button & key))
                    return 0;
                p--;
            }
        }
    }
    return 1;
}

int input_match_command_strict(register Fighter *f, int command)
{
    register unsigned short *cmd = g_input_command_table[command];
    Hist *first = f->hist;
    register Hist *p = &first[f->history_index - 1];
    int last = cmd[1];
    int gap, key, len, now;

    while ((gap = *cmd++) != COMMAND_END) {
        key = *cmd++;
        len = *cmd++;
        if (key >= KEY_DIRECTION) {
            key -= KEY_DIRECTION;
            while (gap--) {
                if (p < first)
                    p = &f->hist[HISTORY_LAST];
                now = p->dir;
                if (key == now)
                    goto hit1;
                p--;
                if (now != last)
                    return 0;
            }
            return 0;
        hit1:
            last = key;
            while (len--) {
                if (p < first)
                    p = &f->hist[HISTORY_LAST];
                if (key != p->dir)
                    return 0;
                p--;
            }
        } else {
            while (gap--) {
                if (p < first)
                    p = &f->hist[HISTORY_LAST];
                now = (p--)->button;
                if (now & key)
                    goto hit2;
                if (!(now & last))
                    return 0;
            }
            return 0;
        hit2:
            last = key;
            while (len--) {
                if (p < first)
                    p = &f->hist[HISTORY_LAST];
                if (!(p->button & key))
                    return 0;
                p--;
            }
        }
    }
    return 1;
}

void fighter_check_early_move_end(Fighter *f)
{
    if (f->early_end_frame == 0)
        return;
    if (f->tick < f->early_end_frame)
        return;
    if (f->throw_role)
        f->throw_role = SC_THROW_ENDED;
    fighter_load_move_header(f, f->follow_header, 0);
}

/* How fast the speed of a motion follows its target. */
#define SPEED_EASE_CHARGING 0.5f
#define SPEED_EASE 0.25f
#define SPEED_LOSS_KEEP 0.75f
#define PUSH_MODE_SHIFT 25
#define PUSH_MODE_MASK 7

int motion_advance_frame(Fighter *f)
{
    float pos = f->frame;
    float rate;
    float step;

    f->form_time++;
    rate = f->charge_state != SC_CHARGE_CHARGING ? SPEED_EASE : SPEED_EASE_CHARGING;
    f->speed += (f->target_speed - f->speed) * rate;
    step = f->speed - (f->speed_loss > 1.0f ? 1.0f : f->speed_loss);
    step *= f->run_speed_scale;
    step *= f->unk_7ED4;
    step *= f->motion_rate;
    f->last_frame = f->frame;
    pos += step;
    f->frames_played += step < 0.0f ? -step : step;
    f->tick = pos;
    f->ticks_played = f->frames_played;
    f->frame = pos;
    f->speed_loss = f->speed_loss * SPEED_LOSS_KEEP;
    if (pos < f->end_frame && !(pos < 0.0f)) {
        if (pos > f->end_frame - 1.0f)
            return -1;
        return 0;
    }
    if (f->reaction == SC_REACTION_LAUNCHED && !(step > 0.0f))
        return 0;
    return 1;
}

void fighter_set_airborne(Fighter *f, int state)
{
    f->airborne = state;
    switch (state) {
    case 1:
        if (f->push_mode == 0)
            f->push_mode = 1;
        break;
    case -1:
        f->push_mode = 1;
        break;
    case 0:
        f->air_combo_count = 0;
        break;
    }
}

void fighter_clear_airborne(Fighter *f)
{
    f->airborne = 0;
    if (f->push_mode == 1)
        f->push_mode = 0;
}

void fighter_set_push_mode_from_flags(Fighter *f, unsigned int flags)
{
    int idx = (flags >> PUSH_MODE_SHIFT) & PUSH_MODE_MASK;
    f->push_mode = g_push_mode_table[idx];
    fighter_set_airborne(f, f->airborne);
}

typedef struct {
    unsigned int flags;
    unsigned char damage;
    unsigned char power;
    unsigned char start;
    unsigned char end;
    unsigned char pad_08[4];
    unsigned char push_index;
    unsigned char air_push_index;
    unsigned char reaction_index;
    unsigned char pad_0F[15];
    unsigned short attack_code;
} AttackInfo;

typedef struct {
    char pad[0x10];
} Elem16;

typedef struct {
    char pad[0x6];
} Elem6;

/* Hit shapes of an attack, as bits: the weapon, and the feet and knees. */
#define SHAPE_BITS 0x007FFFFF
#define WEAPON_SHAPES 0x00780000
#define WEAPON_SHAPES_A 0x00280000
#define KICK_SHAPES 0x0006F0C0
#define MAX_ATTACK_POWER 15
#define ATTACK_SOUND_WHIP 4
#define ATTACK_SOUND_KICK 8
#define ATTACK_SOUND_BODY 7

/* An attack code: the height in the low byte, then two rules. */
#define CODE_HEIGHT_MASK 0xFF
#define CODE_LOCK_GUARD 0x100
#define CODE_STANCE_RULE 0xE00
#define SHAKE_CODE_ATTACKER 0x3291
#define SHAKE_CODE_OPPONENT 0x3C71
#define SHAKE_DAMAGE_SCALE 7.0f

/* Moves an attack from startup to its active frames and on to recovery. While it runs, its power and sound are kept
 * up to date; on the first active frame its hit data is copied to the fighter: the attack code, the limbs that hit,
 * the reaction tables and the two hit shakes. */
void fighter_update_attack_phase(Fighter *f)
{
    register AttackInfo *atk = (AttackInfo *)f->attack;
    register unsigned int flags = atk->flags;
    float start = atk->start;
    float end = atk->end;
    float pos = f->frame;
    unsigned int code;
    register int prev;
    float amp;
    register int neg1 = -1;

    flags &= SHAPE_BITS;

    /* No attack under way. */
    if (f->attack_phase <= 0) {
        f->attack_power = neg1;
        f->unk_7E78 = neg1;
        if (f->attack_phase == SC_ATTACK_IDLE) {
            f->opponent->hit_stance_rule = 0;
            f->attack_stance_rule = 0;
        }
    } else {
        /* Past the last active frame: recovery. */
        if (pos > end && f->attack_started) {
            f->attack_phase = neg1;
            return;
        }
        f->attack_sound_count = 1;
        if (g_match.rule == SC_RULE_MISSION && g_mission_max_attack_level[f->side]) {
            f->attack_power = MAX_ATTACK_POWER;
        } else {
            f->attack_power = (f->charge_power + atk->power) > MAX_ATTACK_POWER
                                  ? MAX_ATTACK_POWER
                                  : (f->charge_power + atk->power);
        }
        if (f->charge_state == SC_CHARGE_CHARGING)
            f->trail_power = f->attack_power;
        /* The limbs that hit decide the kind of swing and the sound. */
        if (flags & WEAPON_SHAPES) {
            f->swing_kind = 0;
            if (f->style == SC_CHAR_IVY) {
                f->attack_sound = ATTACK_SOUND_WHIP;
            } else if (flags & WEAPON_SHAPES_A) {
                f->attack_sound = f->hit_sound_a;
            } else {
                f->attack_sound = f->hit_sound_b;
            }
        } else if (flags & KICK_SHAPES) {
            f->swing_kind = 2;
            f->attack_sound = ATTACK_SOUND_KICK;
        } else {
            f->swing_kind = 1;
            f->attack_sound = ATTACK_SOUND_BODY;
        }
        /* The first active frame. */
        if (start > pos)
            return;
        if (f->attack_started)
            return;
        prev = f->attack_phase;
        f->attack_phase = SC_ATTACK_ACTIVE;
        f->attack_started = 1;
        if (f->attack_phase == prev)
            return;
        code = atk->attack_code;
        f->attack_mask = flags & ~2;
        f->attack_code = code & CODE_HEIGHT_MASK;
        f->attack_height = attack_get_height_class(f->attack_code);
        f->reaction_moves_standing =
            (char *)(&((Elem16 *)f->reaction_tables_a[f->move_bank])[atk->push_index]);
        f->reaction_moves_lying =
            (char *)(&((Elem16 *)f->reaction_tables_b[f->move_bank])[atk->air_push_index]);
        f->reaction_moves_guard =
            (char *)(&((Elem6 *)f->reaction_tables_c[f->move_bank])[atk->reaction_index]);
        fighter_set_hit_node_mask(f, 0, f->attack_mask);
        if (code & CODE_LOCK_GUARD)
            f->lock_guard_height = 1;
        else
            f->lock_guard_height = 0;
        f->attack_stance_rule = code & CODE_STANCE_RULE;
        amp = f->attack_damage;
        hit_shake_setup(f, (Hit *)&f->first_hit_shake, SHAKE_CODE_ATTACKER, 0);
        hit_shake_setup(f, (Hit *)&f->second_hit_shake, SHAKE_CODE_OPPONENT, 1);
        ((Hit *)&f->first_hit_shake)->amplitude = amp * SHAKE_DAMAGE_SCALE;
        ((Hit *)&f->second_hit_shake)->amplitude = amp * SHAKE_DAMAGE_SCALE;
    }
}

int fighter_is_outside_active_frames(Fighter *f)
{
    int ret = 1;
    AttackInfo *atk;
    int start, end, pos;

    if (f->attack_phase != SC_ATTACK_IDLE) {
        atk = (AttackInfo *)f->attack;
        start = atk->start;
        end = atk->end;
        pos = f->tick;
        switch (f->swing_kind) {
        case 0:
            if (pos >= start && pos < end)
                ret = 0;
            break;
        case 1:
            if (pos >= start && pos < end)
                ret = 0;
            break;
        case 2:
            if (pos >= start && pos < end)
                ret = 0;
            break;
        }
    }
    return ret;
}

typedef struct {
    char pad[26];
    unsigned char counter_scale_index;
    unsigned char moving_scale_index;
    unsigned char advancing_scale_index;
} MoveTab;

typedef struct {
    unsigned short stun_scale;
    unsigned short push_scale;
    char pad_0004[0x10];
} HitScale;

/* How much harder a hit lands, by what the fighter was doing. */
#define LAST_AIR_COMBO_ROW 9
#define SCALE_BACKDASHING 1.1f
#define SCALE_RUNNING 1.07f
#define SCALE_AIRBORNE 1.05f
#define SCALE_LYING_PLUS 0.75f
#define SCALE_LYING_MINUS 0.8f
#define SCALE_CROUCHING 1.03f
#define SCALE_FROM_BEHIND 1.15f
#define SCALE_FROM_SIDE 1.07f
#define SCALE_COUNTER 1.2f
#define RECENT_MOVES 4
#define NO_MOVE 0xFFFF
#define COUNTED_MOVES 1000

/* Works out how much harder a hit lands. The damage scale depends on the stance of the fighter who is hit, the side
 * it comes from and whether it interrupts an attack (counter hit), a run or a backdash. Hits in an air combo use a
 * falling table instead. The kind of counter then picks the entry that scales push and stun. */
void fighter_calc_counter_scale(register Fighter *f)
{
    int kind = -1;
    float scale = 1.0f;
    int scale_index;
    MoveTab *attack;
    HitScale *entry;

    if ((g_match.forced_counter_type == SC_COUNTER_NONE || g_match.rule != SC_RULE_MISSION) &&
        f->airborne && f->air_combo_count >= 1) {
        {
            int combo = f->air_combo_count;
            if (combo > LAST_AIR_COMBO_ROW)
                combo = LAST_AIR_COMBO_ROW;
            scale = g_air_combo_damage_table[combo] * scale;
        }
        scale *= 1.0f;
    } else {
        if (f->opponent->unk_7E78 == 0 || f->charge_state == SC_CHARGE_AURA_FADE) {
            f->attack_phase = SC_ATTACK_STARTUP;
        } else if (f->is_backdashing || g_match.forced_counter_type == SC_COUNTER_BACKDASH) {
            kind = 2;
            scale = SCALE_BACKDASHING;
        } else if (f->is_running || g_match.forced_counter_type == SC_COUNTER_RUN) {
            kind = 1;
            scale = SCALE_RUNNING;
        } else if (f->airborne) {
            scale = SCALE_AIRBORNE;
        } else if (f->lying_side == 1) {
            scale = SCALE_LYING_PLUS;
        } else if (f->lying_side == -1) {
            scale = SCALE_LYING_MINUS;
        } else if (f->crouching) {
            scale = SCALE_CROUCHING;
        } else {
            scale = 1.0f;
        }

        /* A hit from behind or from the side does more. */
        switch (f->hit_sector) {
        case SC_SECTOR_FRONT:
            scale *= 1.0f;
            break;
        case SC_SECTOR_BACK:
            scale *= SCALE_FROM_BEHIND;
            break;
        case SC_SECTOR_RIGHT:
            scale = scale * SCALE_FROM_SIDE;
            break;
        case SC_SECTOR_LEFT:
            scale = scale * SCALE_FROM_SIDE;
            break;
        }

        /* Hit during an attack: a counter hit. */
        if (g_match.forced_counter_type == SC_COUNTER_ATTACK) {
            kind = 0;
            scale = scale * SCALE_COUNTER;
        } else {
            switch (f->attack_phase) {
            case SC_ATTACK_STARTUP:
            case SC_ATTACK_ACTIVE:
                kind = 0;
                scale = scale * SCALE_COUNTER;
                break;
            default:
                scale *= 1.0f;
                break;
            }
        }
    }

    /* Each attack has its own scale entry per kind of counter. */
    attack = (MoveTab *)f->incoming_attack;
    switch (kind) {
    case SC_COUNTER_NONE:
        scale_index = 0;
        break;
    case SC_COUNTER_ATTACK:
        scale_index = attack->counter_scale_index;
        break;
    case SC_COUNTER_RUN:
        scale_index = attack->moving_scale_index;
        break;
    case SC_COUNTER_BACKDASH:
        scale_index = attack->advancing_scale_index;
        break;
    }

    entry = &((HitScale *)g_match.counter_scales)[scale_index];
    f->counter_kind = kind;
    f->counter_entry = entry;
    f->damage_multiplier = scale;
    f->push_multiplier = math_fixed12_to_float(entry->push_scale);
    f->stun_multiplier = math_fixed12_to_float(entry->stun_scale);
    f->counter_flags = 1 << kind;
}

void fighter_clear_move_stats(Fighter *f)
{
    unsigned short *recent_moves = f->unk_806C;
    unsigned char *recent_a = f->unk_8074;
    unsigned char *recent_b = f->unk_8078;
    unsigned char *use_count;
    int i;

    f->unk_8068 = 0;
    f->unk_8064 = 0;
    for (i = 0; i < RECENT_MOVES; i++) {
        *recent_moves++ = NO_MOVE;
        *recent_a++ = 0;
        *recent_b++ = 0;
    }
    use_count = f->use_count;
    for (i = 0; i < COUNTED_MOVES; i++)
        *use_count++ = 0;
}

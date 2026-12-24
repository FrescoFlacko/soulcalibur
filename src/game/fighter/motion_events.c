/* @unit 8c013f00-8c0166e0 @fill NOP:00 -round=zero -speed */
/* Motion scripts: runs a move's timed commands (sounds, effects, state changes) as its frames go by. */
#include "game/sc_gameplay_defs.h"
#define MAX(a, b) ((a) > (b) ? (a) : (b))

typedef struct {
    unsigned char time, op;
    short arg;
} Event;
typedef struct {
    union {
        unsigned short word;
        unsigned char op;
    } code;
    short arg;
} Order;
typedef struct {
    int flags;
    char pad_0004[10];
    unsigned short first;
    char pad_0010[7];
    unsigned char count;
} MoveHead;
typedef struct {
    char pad_0000[9];
    unsigned char stun_time;
} AttackData;
typedef struct {
    char pad_0000[84];
} HitShake;
typedef struct Fighter {
    char pad_0000[0x5BFC];
    int trail_mask;
    char pad_5C00[0x128];
    int style;
    char pad_5D2C[0xC];
    struct Fighter *opponent;
    char pad_5D3C[0x10];
    int whip_extended;
    int form;
    int form_time;
    int visible_parts;
    char pad_5D5C[0x4C];
    int hidden;
    char pad_5DAC[0x1A90];
    int expression;
    char pad_7840[0xC];
    int hit_sound_a;
    int hit_sound_b;
    char pad_7854[0xC];
    int attack_sound;
    int attack_sound_variant;
    char pad_7868[0x4];
    int hit_sound;
    int hit_sound_variant;
    int hit_sound_count;
    char pad_7878[0x60];
    float offset_x;
    char pad_78DC[0x1C];
    float angle;
    char pad_78FC[0xC];
    float heading;
    char pad_790C[0x4];
    int turn_pending;
    char pad_7914[0x4];
    float opponent_angle;
    char pad_791C[0x28];
    float lying_angle;
    char pad_7948[0x44];
    float velocity_y;
    char pad_7990[0x18];
    float gravity;
    float gravity_limit;
    char pad_79B0[0x8];
    float last_move_y;
    char pad_79BC[0x2C];
    float hold_distance_step;
    char pad_79EC[0x4];
    int turn_offset_mode;
    int turn_offset_frames;
    float turn_offset_step;
    float turn_offset_target;
    float turn_offset_start;
    char pad_7A04[0x50];
    int hold_next_move;
    int move_variation;
    int continue_motion;
    char pad_7A60[0x8];
    int next_move_delay;
    int skip_cancel_rules;
    char pad_7A70[0x4];
    float next_move_frame;
    int next_move;
    char pad_7A7C[0x4];
    int next_move_on_counter;
    int next_move_on_hit;
    int next_move_on_guard;
    char pad_7A8C[0x4];
    int alternate_next_move;
    int follow_header;
    char pad_7A98[0xC];
    float base_speed;
    float speed;
    float target_speed;
    char pad_7AB0[0x4];
    float start_frame;
    float end_frame;
    float frame;
    char pad_7AC0[0x4];
    float last_frame;
    int tick;
    int tick_count;
    char pad_7AD0[0x80];
    int guard_impact_move;
    char pad_7B54[0x30];
    Event *event_tables[2];
    char pad_7B8C[0x44];
    MoveHead *move_header;
    char pad_7BD4[0xC];
    Event *next_event;
    Event *first_event;
    char pad_7BE8[0x1C];
    AttackData *attack;
    char pad_7C08[0x24];
    int script_counter;
    char pad_7C30[0x10];
    int move_bank;
    char pad_7C44[0x4];
    int move_flags;
    int flags_to_set;
    int flags_to_keep;
    int is_running;
    int reaction;
    int lying_side;
    char pad_7C60[0x4];
    int crouching;
    int lying;
    char pad_7C6C[0x4];
    int unk_7C70;
    int unk_7C74;
    int is_backdashing;
    int throw_role;
    int guard;
    int guard_point;
    int air_flags;
    char pad_7C8C[0x4];
    int attack_phase;
    char pad_7C94[0x80];
    float charge_level;
    char pad_7D18[0xC];
    int charge_state;
    char pad_7D28[0x18];
    float charge_limit;
    char pad_7D44[0x14];
    float life_recovery;
    char pad_7D5C[0x4];
    float attack_scale;
    float defense_scale;
    char pad_7D68[0x70];
    int contact_point[4];
    int contact_bone;
    char pad_7DEC[0x34];
    int lock_guard_height;
    char pad_7E24[0x4];
    int attack_stance_rule;
    int hit_stance_rule;
    int move_stance_rule;
    float damage;
    float pending_damage;
    float stun_time;
    float stun_power;
    char pad_7E44[0x4];
    float down_time;
    float down_power;
    float pending_down_time;
    char pad_7E54[0x38];
    int can_fall_off_ring;
    int ringout_state;
    int fall_phase;
    char pad_7E98[0x20];
    float release_frame;
    char pad_7EBC[0x2C];
    int look_mode;
    char pad_7EEC[0x34];
    int guard_impact_on;
    int attack_power;
    int trail_power;
    Event *constant_events;
    int constant_event_count;
    int event_count;
    Order late[8];
    int order_count;
    int event_index;
    char pad_7F60[0xC];
    int dim_state;
    int dim_time;
    float dim_level;
    float dim_target;
    float dim_step;
    HitShake first_hit_shake;
    HitShake second_hit_shake;
    char pad_8028[0x20];
    float camera_follow_rate;
    char pad_804C[0x654];
    float track_scale;
    float trackability;
    float track_bonus;
    char pad_86AC[0x30];
} Fighter;
typedef struct {
    char pad_0000[0x64];
    int rule;
    char pad_0068[0xC];
    int scene;
    char pad_0078[0x354 - 0x78];
    int replay_recording;
} GameState;
typedef struct {
    char pad_0000[0x180];
    int effects_on;
} System;
typedef struct {
    int mode;
} Camera;
typedef struct {
    int on;
    float x, y, z;
} CameraShake;

extern GameState g_match;
extern System g_system;
extern Camera g_camera_state;
extern CameraShake g_camera_shake_state;
extern char k_msg_bad_change_motion_end_effect[];
extern int rand(void);
extern void replay_record_event(Fighter *f, int a);
extern void fighter_clear_airborne(Fighter *f);
extern void fighter_set_airborne(Fighter *f, int a);
extern void fighter_ringout_reset(Fighter *f);
extern void fighter_start_eight_way_run(Fighter *f, int a);
extern void fighter_set_move_velocity(Fighter *f, float a, float b);
extern void fighter_clear_velocity(Fighter *f);
extern float math_fixed12_to_float(int angle);
extern void fighter_update_turn_offset(Fighter *f);
extern float math_wrap_half_turn(float x);
extern void fighter_update_opponent_angle(Fighter *f);
extern void fighter_reset_combo_count(Fighter *f);
extern void fighter_set_homing_params(Fighter *f, int a);
extern void pose_overlay_start_motion(Fighter *f, int a);
extern void pose_overlay_start_fade(Fighter *f, float a);
extern void pose_clear_limb_goals(Fighter *f);
extern void fighter_set_push_mode_from_flags(Fighter *f, int a);
extern void pose_set_foot_pins(Fighter *f, int a);
extern void fighter_play_sound(Fighter *f, int a);
extern void effect_start_dust(Fighter *f, int a);
extern void effect_start_ground_burst(Fighter *f, int a);
extern void fighter_load_move_header(Fighter *f, int a, int b);
extern void charge_begin(Fighter *f, int a);
extern void charge_set_frame_window(Fighter *f, int a);
extern void charge_set_rate(Fighter *f, int a);
extern void charge_set_state(Fighter *f, int a);
extern void fighter_clear_buffered_move(Fighter *f);
extern void charge_reset(Fighter *f);
extern void fighter_start_move(Fighter *f, int a);
extern void vibration_start(Fighter *f, int id, float scale);
extern void weapon_set_visible_parts(Fighter *f, int a);
extern void hit_shake_setup(Fighter *f, HitShake *t, int n, int side);
extern void cloth_push_links_along_axis(Fighter *f, float a);
extern void trail_start_styled(Fighter *f, int a, int b, int c);
extern void trail_start_color(Fighter *f, int a, int b, int c);
extern void trail_set_time(Fighter *f, int a, int b);
extern void effect_kill_for_fighter(Fighter *f);
extern void effect_start_weapon_burst(Fighter *f, int a);
extern void trail_set_next_style(Fighter *f, int a);
extern void trail_set_current_style(Fighter *f, int a);
extern void effect_spawn_contact_flash(Fighter *f, int a);
extern void effect_spawn_drift_picture(Fighter *f, int a, int b);
extern void effect_start_body_flames(Fighter *f, int a);
extern void effect_start_limb_flames(Fighter *f, int a);
extern void effect_start_aura_lines(Fighter *f, int a);
extern void effect_start_aura_motes(Fighter *f, int a);
extern void effect_start_joint_sparks(Fighter *f, int a);
extern void hitbox_set_contact_from_slot(Fighter *f, int a);
extern void flash_light_start(Fighter *f, int a);
extern void input_history_clear(Fighter *f, int a);
extern void effect_set_contact_spot(Fighter *f, float x, float y, float z, int n);
extern void camera_select_throw_shot(Fighter *f, int a);
extern void weapon_set_katar_angles(Fighter *f, int a);
extern void weapon_set_katar_spin(Fighter *f, int a);
extern void subtitle_start_win_quote(Fighter *f, int a);
extern void debug_log_stub(char *format, ...);
void motion_run_op(Fighter *f, int op, int arg);

/* Times of a move's events: from 221 up they count from the end of the move; the last two are special. */
#define EVENT_FROM_END 221
#define EVENT_END_BASE 254
#define EVENT_AT_START 254
#define EVENT_ALWAYS 255
#define FAR_FRAME 9999.0f
#define MOTION_FLAGS_RELEASE 0x100002
#define ORDER_ON_CANCEL 0x4000
#define LAST_SKIPPED_STATE_OP 122

void motion_events_begin(Fighter *f)
{
    MoveHead *head = f->move_header;
    Event *event;
    int i, left, flags;
    float end;

    f->next_event = f->first_event = f->event_tables[f->move_bank] + head->first;
    f->event_index = 0;
    f->constant_event_count = 0;
    f->event_count = head->count;
    event = f->next_event;
    left = f->event_count;
    for (i = 0; i < left; i++, event++) {
        if (event->time != EVENT_AT_START)
            break;
        motion_run_op(f, event->op, event->arg);
        f->event_count--;
        f->next_event++;
    }
    event = f->next_event;
    f->constant_events = event;
    left = f->event_count;
    for (i = 0; i < left; i++, event++) {
        if (event->time == EVENT_ALWAYS) {
            f->constant_event_count++;
            f->event_count--;
            f->next_event++;
        } else
            break;
    }
    event = f->next_event;
    left = f->event_count;
    end = FAR_FRAME;
    flags = f->throw_role | (head->flags & MOTION_FLAGS_RELEASE);
    for (i = 0; i < left; i++, event++) {
        switch (event->op) {
        case 190:
            end = event->time;
            goto done;
        case 66:
        case 17: {
            float time = event->time;
            if (end > time)
                end = time;
        } break;
        case 3:
        case 16:
            flags = 1;
            break;
        }
    }
    if (flags == 0)
        end = FAR_FRAME;
done:
    f->release_frame = end - 1.0f;
}

void motion_events_update(register Fighter *f)
{
    register int now = (int)f->frame;
    register Event *event;
    register int i;
    int event_time;

    now = now > 0 ? now : 0;
    if (g_match.rule == SC_RULE_CHARACTER_PROFILES)
        return;
    event = f->constant_events;
    for (i = 0; i < f->constant_event_count; i++, event++)
        motion_run_op(f, event->op, event->arg);
    event = f->next_event;
    for (i = f->event_index; i < f->event_count; i++, event++) {
        event_time = event->time;
        if (event_time >= EVENT_FROM_END)
            event_time = f->tick_count + event_time - EVENT_END_BASE;
        if (now >= event_time) {
            motion_run_op(f, event->op, event->arg);
            f->next_event++;
            f->event_index++;
        }
    }
}

void motion_orders_run_entry(Fighter *f)
{
    Order *p = f->late;
    int left = f->order_count;

    for (; left > 0; left--, p++) {
        if (!(p->code.word & ORDER_ON_CANCEL))
            motion_run_op(f, p->code.op, p->arg);
    }
}

void motion_orders_run_cancel(Fighter *f)
{
    Order *p = f->late;
    int left = f->order_count;

    for (; left > 0; left--, p++) {
        if (p->code.word & ORDER_ON_CANCEL)
            motion_run_op(f, p->code.op, p->arg);
    }
}

void motion_events_skip_to_frame(Fighter *f)
{
    register Event *event = f->next_event;
    register int now = (int)f->last_frame;
    register int i;
    int time;

    for (i = f->event_index; i < f->event_count; i++, event++) {
        time = event->time;
        if (time >= EVENT_FROM_END)
            time = f->tick_count + time - EVENT_END_BASE;
        if (now >= time) {
            if (event->op < LAST_SKIPPED_STATE_OP)
                motion_run_op(f, event->op, event->arg);
            f->next_event++;
            f->event_index++;
        }
    }
}

void fighter_reset_screen_dim(Fighter *f)
{
    f->dim_state = 0;
    f->dim_level = f->dim_target = 0.0f;
}

/* Dimming of the screen: the level in the high byte of the argument, the frames in the low one. */
#define DIM_LEVEL_MASK 0xff00
#define DIM_LEVEL_SHIFT 4
#define DIM_ONE 4096
#define DIM_FRAMES_MASK 255
#define DIM_FADING_OUT 3
#define DIM_LONGEST 120
#define DIM_STEP_OUT 0.125f
#define OP_NUMBER_SHIFT 16
#define MOVE_FLAG_27 0x8000000
#define AIR_FLAG_NO_LIFT 0x100000
#define RAND_BITS 0x7fff
#define RAND_SCALE 3.0517578125e-05f /* 1/32768 */
#define VELOCITY_ANGLE_SHIFT 4
#define VELOCITY_ANGLE_MASK 0xff0
#define VELOCITY_SPEED_MASK 0xff
#define TURN_MODE_SHIFT 14
#define TURN_MODE_MASK 3
#define TURN_TARGET_MASK 0x7f
#define TURN_TARGET_SHIFT 5
#define TURN_FRAMES_SHIFT 7
#define TURN_FRAMES_MASK 0x7f
#define STUN_STEP 6.0f

void fighter_start_screen_dim(Fighter *f, unsigned int code)
{
    f->dim_target = math_fixed12_to_float(DIM_ONE - ((code & DIM_LEVEL_MASK) >> DIM_LEVEL_SHIFT));
    f->dim_step = f->dim_target / (float)(code & DIM_FRAMES_MASK);
    f->dim_state = 1;
    f->dim_time = 0;
}

void fighter_end_screen_dim(Fighter *f, unsigned int frames)
{
    f->dim_target = 0.0f;
    f->dim_step = f->dim_level / (float)frames;
    f->dim_state = DIM_FADING_OUT;
    f->dim_time = 0;
}

void fighter_update_screen_dim(Fighter *f)
{
    if (f->charge_state >= SC_CHARGE_AURA_RISE) {
        f->dim_state = 0;
        f->dim_level = f->charge_level / 2.0f;
        return;
    }
    switch (f->dim_state) {
    case 0:
        break;
    case 1:
        f->dim_level += f->dim_step;
        if (!(f->dim_level < f->dim_target)) {
            f->dim_level = f->dim_target;
            f->dim_state = 2;
            f->dim_time = 0;
        }
        break;
    case 2:
        if (f->dim_time > DIM_LONGEST) {
            f->dim_state = DIM_FADING_OUT;
            f->dim_step = DIM_STEP_OUT;
        }
        break;
    case DIM_FADING_OUT:
        f->dim_level -= f->dim_step;
        if (!(f->dim_level > 0.0f)) {
            f->dim_level = 0.0f;
            f->dim_state = 0;
        }
        break;
    }
    f->dim_time++;
}

int motion_op_is_effect_only(int id)
{
    switch (id) {
    case SC_OP_EXPRESSION:
    case SC_OP_KATAR_ANGLES:
    case SC_OP_KATAR_SPIN:
    case SC_OP_WHIP_EXTEND:
    case SC_OP_HIDE_FIGHTER:
    case SC_OP_PLAY_SOUND:
    case SC_OP_CAMERA_SHAKE_Y:
    case SC_OP_CAMERA_SHAKE_X:
    case SC_OP_CAMERA_SHAKE_Z:
    case SC_OP_FLASH_LIGHT:
    case SC_OP_SCREEN_DIM_START:
    case SC_OP_SCREEN_DIM_END:
    case SC_OP_FIRST_HIT_SHAKE:
    case SC_OP_SECOND_HIT_SHAKE:
    case 0x8087:
    case 0x80a8:
    case SC_OP_PUSH_CLOTH:
    case 0x80c2:
    case 0x80c1:
    case 0x80c3:
        return 1;
    }
    return 0;
}

/* Dust and sounds of the feet and of a fall. */
#define SOUND_STEP 144
#define SOUND_GROUND_HIT 148
#define DUST_FOOT_1 0x10000
#define DUST_FOOT_2 0x80000
#define DUST_BODY 0x72484
#define DUST_BOTH_FEET 0x90000
#define GROUND_BURST 1094

/* Camera shake: thousandths in the low bits; bit 15 turns the direction round. */
#define SHAKE_REVERSED 0x8000
#define SHAKE_VIBRATION_SCALE 100.0f
#define NEXT_MOVE_FLAG 0x800
#define CHARGE_STATE_SHIFT 13
#define CHARGE_STATE_MASK 7
#define CHARGE_LEVEL_MASK 0x1fff

/* Damage in eighths: a guarded or blocked part counts half. */
#define EIGHTHS_FULL 8
#define EIGHTHS_HALF 4
#define EIGHTHS 8.0f
#define VIBRATION_SCALE 1.5f
#define VIBRATION_BUMP 10.0f
#define CLOTH_PUSH_SCALE 2.2f
#define FLASH_KIND_MASK 24
#define FLASH_KIND_SHIFT 3
#define CONTACT_FLASH_FRAMES 20
#define TRAIL_POWER_MAX 15

/* Runs one command of a move script. "op" is the SC_OP_* number (the top bit may be missing) and "arg" its 16-bit
 * argument. This is the switchboard between the move data and the rest of the game: state flags, speed, homing,
 * damage from throws, sounds, effects and the camera. While a replay is recorded, the commands it needs to look and
 * sound right are stored as well. */
void motion_run_op(Fighter *f, int op, int arg)
{
    register Fighter *opp;
    register int eighths;
    register float eighths_f;
    register float d;
    register float e;

    opp = f->opponent;
    op |= SC_MOVE_IS_OP;
    if (g_system.effects_on <= 0 && !motion_op_is_effect_only(op))
        return;
    /* These commands are left out of the replay. */
    if (g_match.replay_recording) {
        switch (op) {
        case SC_OP_SET_SPEED:
        case SC_OP_FREEZE_SPEED:
        case SC_OP_RESTORE_SPEED:
        case SC_OP_REVERSE_SPEED:
        case SC_OP_FIT_SPEED_TO_STUN:
        case SC_OP_NEXT_START_FRAME:
        case SC_OP_NEXT_START_HERE:
        case SC_OP_NEXT_START_MIRRORED:
        case SC_OP_CONTINUE_MOTION:
        case SC_OP_CONTINUE_MOTION_HERE:
        case SC_OP_TURN:
        case SC_OP_DOWN_TIME_MINUS_1:
        case SC_OP_DOWN_TIME_MINUS_2:
        case SC_OP_DOWN_TIME_CLEAR:
        case SC_OP_STUN_TIME_MINUS_1:
        case SC_OP_STUN_TIME_MINUS_6:
        case SC_OP_STUN_TIME_CLEAR:
        case 0x8026:
        case 0x8027:
        case SC_OP_OVERLAY_START:
        case SC_OP_HIT_OPPONENT_8_8:
        case SC_OP_HIT_OPPONENT_4_8:
        case SC_OP_HIT_OPPONENT_2_8:
        case SC_OP_HIT_OPPONENT_1_8:
        case SC_OP_HIT_SELF_8_8:
        case SC_OP_HIT_SELF_4_8:
        case SC_OP_HIT_SELF_2_8:
        case SC_OP_HIT_SELF_1_8:
        case SC_OP_CLEAR_INPUT_HISTORY:
        case SC_OP_OVERLAY_FADE:
        case SC_OP_CLEAR_LIMB_GOALS:
        case SC_OP_SET_HOMING:
        case SC_OP_OPEN_CANCEL_WINDOW:
        case 0x8038:
        case SC_OP_HOLD_DISTANCE_STEP:
        case SC_OP_TRACK_SCALE:
        case SC_OP_FOLLOW_HEADER:
        case SC_OP_NEXT_MOVE:
        case SC_OP_TURN_OFFSET:
        case SC_OP_CAN_FALL_OFF_ON:
        case SC_OP_CAN_FALL_OFF_OFF:
        case SC_OP_MOVE_VELOCITY:
        case SC_OP_NEXT_MOVE_IN_RING:
        case SC_OP_TARGET_SPEED:
        case SC_OP_OPPONENT_START_MOVE:
        case SC_OP_TRACKABILITY:
        case SC_OP_TRACK_BONUS:
        case SC_OP_CLEAR_BUFFERED_MOVE:
        case SC_OP_CONTINUE_FROM_FRAME:
        case SC_OP_LOCK_GUARD_HEIGHT:
        case SC_OP_MOVE_STANCE_RULE:
        case SC_OP_ATTACK_STANCE_RULE:
        case SC_OP_OPPONENT_ADD_STUN:
        case SC_OP_OPPONENT_ADD_DAMAGE:
        case SC_OP_FACE_OPPONENT:
        case SC_OP_GUARD_POINT:
        case SC_OP_COUNTER_CLEAR:
        case SC_OP_COUNTER_ADD:
        case SC_OP_COUNTER_SET:
        case SC_OP_ANGLE_FROM_LYING:
        case SC_OP_HOLD_NEXT_MOVE:
        case SC_OP_THROW_CAMERA:
        case 0x809a:
        case SC_OP_USE_ALTERNATE_NEXT_MOVE:
        case SC_OP_CAMERA_FOLLOW_RATE:
        case SC_OP_CAMERA_FOLLOW_RATE_2:
        case SC_OP_OPPONENT_IMPACT_MOVE:
        case SC_OP_END_MOTION:
        case SC_OP_MOVE_VARIATION:
        case SC_OP_START_FALL:
        case SC_OP_CONTACT_HIT_EFFECT:
        case SC_OP_RINGOUT_RESET:
        case SC_OP_EIGHT_WAY_RUN:
        case SC_OP_NEXT_MOVE_ON_COUNTER:
        case SC_OP_THROW_END:
        case SC_OP_CAMERA_MODE:
        case SC_OP_LIFE_RECOVERY:
        case SC_OP_SKIP_CANCEL_RULES:
        case SC_OP_CHARGE_WINDOW:
        case SC_OP_CHARGE_RATE:
        case SC_OP_NEXT_MOVE_ON_HIT:
        case SC_OP_NEXT_MOVE_ON_GUARD:
        case 0x80be:
        case 0x80bf:
        case SC_OP_SET_FORM:
        case SC_OP_CHARGE_STATE:
        case 0x80c5:
        case SC_OP_PUSH_MODE:
            break;
        case SC_OP_TRAIL_SET_TIME:
        case SC_OP_TRAIL_START_STYLED:
        case SC_OP_TRAIL_START_COLOR:
        case SC_OP_DUST_BOTH_FEET:
        case SC_OP_DUST_FOOT_1:
        case SC_OP_DUST_FOOT_2:
        case SC_OP_STEP_DUST_1:
        case SC_OP_STEP_DUST_2:
        case SC_OP_STEP_DUST_BOTH:
            if (f->ringout_state)
                return;
        default:
            replay_record_event(f, (unsigned char)op << OP_NUMBER_SHIFT | (unsigned short)arg);
            break;
        }
    }
    /* Flags of the fighter's state. */
    switch (op) {
    case SC_OP_CROUCH_ON:
        f->crouching = 1;
        f->flags_to_set |= 1;
        break;
    case SC_OP_CROUCH_OFF:
        f->crouching = 0;
        f->flags_to_keep &= ~1;
        break;
    case SC_OP_LYING_ON:
        f->lying = 1;
        fighter_clear_airborne(f);
        if (!(f->move_flags & MOVE_FLAG_27))
            f->reaction = SC_REACTION_LYING;
        break;
    case SC_OP_LYING_OFF:
        f->lying = 0;
        break;
    case SC_OP_AIRBORNE_ON:
        fighter_set_airborne(f, 1);
        break;
    case SC_OP_AIRBORNE_OFF:
        fighter_clear_airborne(f);
        break;
    case 0x800d:
        f->unk_7C70 = 1;
        break;
    case 0x800e:
        f->unk_7C70 = 0;
        break;
    case 0x8007:
        f->unk_7C74 = 1;
        break;
    case 0x8008:
        f->unk_7C74 = 0;
        break;
    case SC_OP_LOOK_ON:
        f->look_mode = 1;
        break;
    case SC_OP_LOOK_OFF:
        f->look_mode = 0;
        break;
    case SC_OP_GUARD_ON:
        f->guard = 1;
        break;
    case SC_OP_GUARD_OFF:
        f->guard = 0;
        break;
    case SC_OP_GUARD_IMPACT_ON:
        f->guard_impact_on = 1;
        break;
    case SC_OP_GUARD_IMPACT_OFF:
        f->guard_impact_on = 0;
        break;
    case SC_OP_RUNNING_ON:
        f->is_running = 1;
        break;
    case SC_OP_RUNNING_OFF:
        f->is_running = 0;
        break;
    case SC_OP_BACKDASH_ON:
        f->is_backdashing = 1;
        break;
    case SC_OP_BACKDASH_OFF:
        f->is_backdashing = 0;
        break;
    case SC_OP_CAN_FALL_OFF_ON:
        f->can_fall_off_ring = 1;
        break;
    case SC_OP_CAN_FALL_OFF_OFF:
        if (f->ringout_state != 1)
            f->can_fall_off_ring = 0;
        break;
    case SC_OP_GUARD_POINT:
        f->guard_point = arg;
        break;
    /* Falling and lying. */
    case SC_OP_START_FALL:
        f->fall_phase = 1;
        f->velocity_y = f->last_move_y;
        f->gravity = f->gravity_limit;
        break;
    case SC_OP_THROW_END:
        if (f->throw_role)
            f->offset_x = 0.0f;
        f->throw_role = SC_THROW_NONE;
        break;
    case SC_OP_RINGOUT_RESET:
        fighter_ringout_reset(f);
        break;
    case SC_OP_AIR_FLAG:
        if (arg) {
            f->air_flags |= AIR_FLAG_NO_LIFT;
        } else {
            f->air_flags &= ~AIR_FLAG_NO_LIFT;
            fighter_clear_airborne(f);
        }
        break;
    case SC_OP_LYING_SIDE_PLUS:
        if (arg)
            f->lying_side = 1;
        else
            f->lying_side = 0;
        break;
    case SC_OP_LYING_SIDE_MINUS:
        if (arg)
            f->lying_side = -1;
        else
            f->lying_side = 0;
        break;
    case SC_OP_LOCK_GUARD_HEIGHT:
        if (arg)
            f->lock_guard_height = 1;
        else
            f->lock_guard_height = 0;
        break;
    case SC_OP_EIGHT_WAY_RUN:
        fighter_start_eight_way_run(f, arg);
        break;
    case SC_OP_MOVE_STANCE_RULE:
        f->move_stance_rule = arg;
        break;
    case SC_OP_ATTACK_STANCE_RULE:
        f->attack_stance_rule = opp->hit_stance_rule = arg;
        break;
    case SC_OP_OPPONENT_ADD_STUN:
        opp->stun_time += (float)arg;
        break;
    case SC_OP_MOVE_VARIATION:
        f->move_variation =
            (int)((float)(rand() & RAND_BITS) * (float)(arg >= 1 ? arg : 1) * RAND_SCALE);
        break;
    /* Movement. */
    case SC_OP_LAUNCH_FORWARD:
        fighter_set_move_velocity(f, 0.0f, (float)arg / SC_MILLI);
        fighter_set_airborne(f, 1);
        break;
    case SC_OP_LAUNCH_BACKWARD:
        fighter_set_move_velocity(f, 0.5f, (float)arg / SC_MILLI);
        fighter_set_airborne(f, 1);
        break;
    case SC_OP_STOP_AND_LAND:
        fighter_clear_velocity(f);
        fighter_clear_airborne(f);
        break;
    case SC_OP_STOP:
        fighter_clear_velocity(f);
        break;
    case SC_OP_MOVE_VELOCITY:
        fighter_set_move_velocity(
            f, math_fixed12_to_float(arg >> VELOCITY_ANGLE_SHIFT & VELOCITY_ANGLE_MASK),
            (float)(arg & VELOCITY_SPEED_MASK) / SC_MILLI);
        break;
    case SC_OP_TURN_OFFSET:
        f->turn_offset_mode = arg >> TURN_MODE_SHIFT & TURN_MODE_MASK;
        f->turn_offset_target = math_wrap_half_turn(
            math_fixed12_to_float((arg & TURN_TARGET_MASK) << TURN_TARGET_SHIFT));
        f->turn_offset_frames = arg >> TURN_FRAMES_SHIFT & TURN_FRAMES_MASK;
        f->turn_offset_start = f->frame;
        if (f->turn_offset_mode == 2) {
            if (f->turn_offset_frames)
                f->turn_offset_step = f->turn_offset_target / (float)f->turn_offset_frames;
            else
                f->turn_offset_step =
                    f->turn_offset_target * 1.0f / MAX(1.0f, f->end_frame - f->turn_offset_start);
        }
        fighter_update_turn_offset(f);
        break;
    /* The next move and the speed of the motion. */
    case SC_OP_NEXT_MOVE_ON_COUNTER:
        f->next_move_on_counter = arg;
        break;
    case SC_OP_NEXT_MOVE_ON_HIT:
        f->next_move_on_hit = arg;
        break;
    case SC_OP_NEXT_MOVE_ON_GUARD:
        f->next_move_on_guard = arg;
        break;
    case SC_OP_RESTORE_SPEED:
        f->target_speed = f->speed = f->base_speed;
        break;
    case SC_OP_REVERSE_SPEED:
        f->target_speed = f->speed = -f->speed;
        break;
    case SC_OP_PLAY_FORWARD:
        f->target_speed = f->speed = f->base_speed;
        break;
    case SC_OP_PLAY_BACKWARD:
        f->target_speed = f->speed = -f->base_speed;
        break;
    case SC_OP_FIT_SPEED_TO_STUN:
        if (f->stun_time > 0.0f)
            f->target_speed = f->speed = (f->end_frame - f->frame) / f->stun_time;
        break;
    case SC_OP_SET_SPEED:
        f->target_speed = f->speed = math_fixed12_to_float(arg);
        break;
    case SC_OP_TARGET_SPEED:
        f->target_speed = math_fixed12_to_float(arg);
        break;
    case SC_OP_FREEZE_SPEED:
        f->target_speed = f->speed = 0.0f;
        break;
    case SC_OP_NEXT_START_FRAME:
        f->start_frame = (float)arg;
        break;
    case SC_OP_CONTINUE_FROM_FRAME:
        f->start_frame = (float)arg;
        f->last_frame = f->start_frame;
        f->continue_motion = 1;
        break;
    case SC_OP_NEXT_START_HERE:
        f->start_frame = f->frame;
        break;
    case SC_OP_NEXT_START_MIRRORED:
        f->start_frame = f->end_frame - f->frame > 0.0f ? f->end_frame - f->frame : 0.0f;
        f->last_frame = f->start_frame + f->speed;
        break;
    case SC_OP_CONTINUE_MOTION:
        f->continue_motion = 1;
        break;
    case SC_OP_CONTINUE_MOTION_HERE:
        f->start_frame = f->frame;
        f->continue_motion = 1;
        break;
    case SC_OP_TURN: {
        float d = math_fixed12_to_float(arg);
        f->angle += d;
        f->angle = math_wrap_half_turn(f->angle);
        f->heading += d;
        f->heading = math_wrap_half_turn(f->heading);
    }
        fighter_update_opponent_angle(f);
        break;
    case SC_OP_ANGLE_FROM_LYING:
        f->angle = f->lying_angle + math_wrap_half_turn((float)arg);
        f->turn_pending = 0;
        break;
    case SC_OP_DOWN_TIME_MINUS_1:
        f->down_time -= 1.0f;
        break;
    case SC_OP_DOWN_TIME_MINUS_2:
        f->down_time -= 2.0f;
        break;
    case SC_OP_DOWN_TIME_CLEAR:
        f->down_time = 0.0f;
        break;
    case SC_OP_STUN_TIME_MINUS_1:
        f->stun_time -= 1.0f;
        if (f->stun_time < 0.0f) {
            f->speed = f->target_speed = 1.0f;
            if (f->opponent->attack_phase == SC_ATTACK_IDLE)
                fighter_reset_combo_count(f);
        }
        break;
    case SC_OP_STUN_TIME_MINUS_6:
        f->stun_time -= STUN_STEP;
        if (f->stun_time < 0.0f)
            f->speed = f->target_speed = 1.0f;
        break;
    case SC_OP_STUN_TIME_CLEAR:
        f->stun_time = 0.0f;
        break;
    /* Turning and tracking. */
    case SC_OP_SET_HOMING:
        fighter_set_homing_params(f, arg);
        break;
    case SC_OP_FACE_OPPONENT:
        f->angle += f->opponent_angle + math_fixed12_to_float(arg);
        break;
    case SC_OP_TRACK_SCALE:
        f->track_scale = math_fixed12_to_float(arg);
        break;
    case SC_OP_TRACKABILITY:
        f->trackability = math_fixed12_to_float(arg);
        break;
    case SC_OP_TRACK_BONUS:
        f->track_bonus = math_fixed12_to_float(arg);
        break;
    case SC_OP_HOLD_DISTANCE_STEP:
        f->hold_distance_step = (float)arg / SC_MILLI;
        break;
    case SC_OP_OVERLAY_START:
        pose_overlay_start_motion(f, arg);
        switch (arg) {
        case 0:
        case 1:
            f->look_mode = 1;
            break;
        }
        break;
    case SC_OP_OVERLAY_FADE:
        pose_overlay_start_fade(f, math_fixed12_to_float(-arg));
        break;
    case SC_OP_CLEAR_LIMB_GOALS:
        pose_clear_limb_goals(f);
        break;
    case SC_OP_PUSH_MODE:
        fighter_set_push_mode_from_flags(f, arg);
        break;
    case SC_OP_FOOT_PINS:
        pose_set_foot_pins(f, arg);
        break;
    /* Steps, sounds and dust. */
    case SC_OP_STEP_PIN_1:
        pose_set_foot_pins(f, 1);
        fighter_play_sound(f, SOUND_STEP);
        break;
    case SC_OP_STEP_PIN_2:
        pose_set_foot_pins(f, 2);
        fighter_play_sound(f, SOUND_STEP);
        break;
    case SC_OP_STEP_PIN_1_DUST:
        pose_set_foot_pins(f, 1);
        fighter_play_sound(f, SOUND_STEP);
        effect_start_dust(f, DUST_FOOT_1);
        break;
    case SC_OP_STEP_PIN_2_DUST:
        pose_set_foot_pins(f, 2);
        fighter_play_sound(f, SOUND_STEP);
        effect_start_dust(f, DUST_FOOT_2);
        break;
    case SC_OP_STEP_SOUND:
    case SC_OP_STEP_SOUND_2:
        fighter_play_sound(f, SOUND_STEP);
        break;
    case SC_OP_DUST_FOOT_1:
        effect_start_dust(f, DUST_FOOT_1);
        break;
    case SC_OP_DUST_FOOT_2:
        effect_start_dust(f, DUST_FOOT_2);
        break;
    case SC_OP_STEP_DUST_1:
        fighter_play_sound(f, SOUND_STEP);
        effect_start_dust(f, DUST_FOOT_1);
        break;
    case SC_OP_STEP_DUST_2:
        fighter_play_sound(f, SOUND_STEP);
        effect_start_dust(f, DUST_FOOT_2);
        break;
    case SC_OP_STEP_DUST_BOTH:
        fighter_play_sound(f, SOUND_STEP);
        effect_start_dust(f, DUST_FOOT_1);
        effect_start_dust(f, DUST_FOOT_2);
        break;
    case SC_OP_STOMP_BURST:
        fighter_play_sound(f, SOUND_GROUND_HIT);
        effect_start_ground_burst(f, GROUND_BURST);
        g_camera_shake_state.y = (float)((unsigned short)arg & ~SHAKE_REVERSED) / SC_MILLI;
        if (arg & SHAKE_REVERSED)
            g_camera_shake_state.on = 1;
        else
            g_camera_shake_state.on = 0;
        break;
    case SC_OP_STOMP_DUST:
        fighter_play_sound(f, SOUND_GROUND_HIT);
        effect_start_dust(f, DUST_BODY);
        g_camera_shake_state.y = (float)((unsigned short)arg & ~SHAKE_REVERSED) / SC_MILLI;
        if (arg & SHAKE_REVERSED)
            g_camera_shake_state.on = 1;
        else
            g_camera_shake_state.on = 0;
        break;
    /* Next moves, cancels and charging. */
    case SC_OP_FOLLOW_HEADER:
        f->follow_header = arg;
        break;
    case SC_OP_NEXT_MOVE:
        f->next_move = arg;
        break;
    case SC_OP_NEXT_MOVE_IN_RING:
        if (!f->ringout_state)
            f->next_move = arg | NEXT_MOVE_FLAG;
        break;
    case SC_OP_OPEN_CANCEL_WINDOW:
        if (!f->ringout_state) {
            fighter_load_move_header(f, f->follow_header, 0);
            f->next_move_delay = arg;
        }
        break;
    case SC_OP_HOLD_NEXT_MOVE:
        if (arg)
            f->hold_next_move = 1;
        else
            f->hold_next_move = 0;
        break;
    case SC_OP_SKIP_CANCEL_RULES:
        f->skip_cancel_rules = 1;
        break;
    case SC_OP_CHARGE_BEGIN:
        charge_begin(f, arg);
        break;
    case SC_OP_CHARGE_WINDOW:
        charge_set_frame_window(f, arg);
        break;
    case SC_OP_CHARGE_RATE:
        charge_set_rate(f, arg);
        break;
    case SC_OP_CHARGE_STATE:
        charge_set_state(f, arg);
        break;
    case SC_OP_CHARGE_AURA:
        f->charge_state = (arg >> CHARGE_STATE_SHIFT & CHARGE_STATE_MASK) + 6;
        f->charge_limit = math_fixed12_to_float(arg & CHARGE_LEVEL_MASK);
        break;
    case SC_OP_HIDE_FIGHTER:
        f->hidden = arg;
        break;
    case SC_OP_CLEAR_BUFFERED_MOVE:
        fighter_clear_buffered_move(f);
        break;
    case SC_OP_USE_ALTERNATE_NEXT_MOVE:
        if (f->alternate_next_move != -1) {
            f->next_move = f->alternate_next_move;
            f->next_move_frame = 0.0f;
            fighter_clear_buffered_move(f);
        }
        break;
    case SC_OP_OPPONENT_START_MOVE:
        opp->order_count = 0;
        charge_reset(opp);
        fighter_start_move(opp, arg);
        break;
    case SC_OP_OPPONENT_IMPACT_MOVE:
        opp->guard_impact_move = arg;
        break;
    case SC_OP_COUNTER_CLEAR:
        f->script_counter = 0;
        break;
    case SC_OP_COUNTER_ADD:
        f->script_counter += arg;
        break;
    case SC_OP_COUNTER_SET:
        f->script_counter = arg;
        break;
    /* Damage. */
    case SC_OP_HIT_OPPONENT_8_8:
        eighths = EIGHTHS_FULL;
        goto hit;
    case SC_OP_HIT_OPPONENT_4_8:
        eighths = EIGHTHS_HALF;
        goto hit;
    case SC_OP_HIT_OPPONENT_2_8:
        eighths = 2;
        goto hit;
    case SC_OP_HIT_OPPONENT_1_8:
        eighths = 1;
    hit:
        if (!(arg & 1)) {
            float stun = opp->damage * (eighths_f = eighths) / EIGHTHS;
            opp->pending_damage += stun;
            d = opp->down_power * eighths_f / EIGHTHS;
            opp->pending_down_time += d;
        }
        vibration_start(opp, opp->hit_sound, d * VIBRATION_SCALE);
        if (!(arg & 2)) {
            float stun = opp->stun_power * (float)eighths / EIGHTHS;
            opp->stun_time += stun;
        }
        opp->life_recovery = 0.0f;
        break;
    case SC_OP_OPPONENT_ADD_DAMAGE: {
        float d = (float)arg * f->attack_scale * opp->defense_scale;
        if (g_match.rule == SC_RULE_MISSION && mission_filter_hit(opp))
            break;
        opp->pending_damage += d;
        vibration_start(opp, opp->hit_sound, d * VIBRATION_SCALE);
    } break;
    case SC_OP_HIT_SELF_8_8:
        eighths = EIGHTHS_FULL;
        goto self;
    case SC_OP_HIT_SELF_4_8:
        eighths = EIGHTHS_HALF;
        goto self;
    case SC_OP_HIT_SELF_2_8:
        eighths = 2;
        goto self;
    case SC_OP_HIT_SELF_1_8:
        eighths = 1;
    self:
        eighths_f = eighths;
        if (!(arg & 1)) {
            e = f->damage * eighths_f / EIGHTHS;
            f->pending_damage += e;
            e = f->down_power * eighths_f / EIGHTHS;
            f->pending_down_time += e;
        }
        vibration_start(f, f->hit_sound, e * 2.0f);
        if (!(arg & 2)) {
            float stun = f->stun_power * eighths_f / EIGHTHS;
            f->stun_time = stun;
        }
        f->life_recovery = 0.0f;
        break;
    case SC_OP_LIFE_RECOVERY:
        if (g_match.scene == SC_SCENE_FIGHT) {
            if (g_match.rule != SC_RULE_MISSION || !mission_is_hit_limit_rule()) {
                f->life_recovery = (float)arg;
                vibration_start(f, 0, (float)arg * 2.0f);
            }
        }
        break;
    case SC_OP_STUN_FROM_ATTACK:
        f->stun_time = opp->attack->stun_time;
        vibration_start(f, 0, VIBRATION_BUMP);
        break;
    /* The camera and the picture. */
    case SC_OP_CAMERA_SHAKE_Y:
        g_camera_shake_state.y = (float)((unsigned short)arg & ~SHAKE_REVERSED) / SC_MILLI;
        if (arg & SHAKE_REVERSED)
            g_camera_shake_state.on = 1;
        else
            g_camera_shake_state.on = 0;
        vibration_start(opp, 0, g_camera_shake_state.y * SHAKE_VIBRATION_SCALE);
        vibration_start(f, 0, g_camera_shake_state.y * SHAKE_VIBRATION_SCALE);
        break;
    case SC_OP_CAMERA_SHAKE_X:
        g_camera_shake_state.x = (float)((unsigned short)arg & ~SHAKE_REVERSED) / SC_MILLI;
        if (arg & SHAKE_REVERSED)
            g_camera_shake_state.on = 1;
        else
            g_camera_shake_state.on = 0;
        vibration_start(opp, 0, g_camera_shake_state.x * SHAKE_VIBRATION_SCALE);
        vibration_start(f, 0, g_camera_shake_state.x * SHAKE_VIBRATION_SCALE);
        break;
    case SC_OP_CAMERA_SHAKE_Z:
        g_camera_shake_state.z = (float)((unsigned short)arg & ~SHAKE_REVERSED) / SC_MILLI;
        if (arg & SHAKE_REVERSED)
            g_camera_shake_state.on = 1;
        else
            g_camera_shake_state.on = 0;
        vibration_start(opp, 0, g_camera_shake_state.z * SHAKE_VIBRATION_SCALE);
        vibration_start(f, 0, g_camera_shake_state.z * SHAKE_VIBRATION_SCALE);
        break;
    case SC_OP_WEAPON_PARTS:
        weapon_set_visible_parts(f, arg);
        break;
    case SC_OP_CAMERA_FOLLOW_RATE:
        f->camera_follow_rate = math_fixed12_to_float(arg);
        break;
    case SC_OP_CAMERA_FOLLOW_RATE_2:
        f->camera_follow_rate = math_fixed12_to_float(arg);
        break;
    case SC_OP_FIRST_HIT_SHAKE:
        hit_shake_setup(f, &f->first_hit_shake, arg, 0);
        break;
    case SC_OP_SECOND_HIT_SHAKE:
        hit_shake_setup(f, &f->second_hit_shake, arg, 1);
        break;
    case SC_OP_PUSH_CLOTH:
        cloth_push_links_along_axis(f, (float)arg / SC_MILLI * CLOTH_PUSH_SCALE);
        break;
    case SC_OP_DUST_BODY:
        effect_start_dust(f, DUST_BODY);
        break;
    case SC_OP_DUST_BOTH_FEET:
        effect_start_dust(f, DUST_BOTH_FEET);
        break;
    /* Trails and effects. */
    case SC_OP_TRAIL_SET_TIME:
    case SC_OP_TRAIL_START_STYLED:
    case SC_OP_TRAIL_START_COLOR: {
        int kind = (arg & FLASH_KIND_MASK) >> FLASH_KIND_SHIFT;
        int span = f->tick_count - f->tick;
        int len;
        int col;
        f->trail_power = f->attack_power;
        switch (kind) {
        case 0:
            len = span;
            col = 3;
            break;
        case 1:
            len = span;
            col = 4;
            break;
        case 2:
            len = span;
            col = 7;
            break;
        case 3:
            len = span * 6144 / 4096;
            col = 14;
            break;
        }
        switch (op) {
        case SC_OP_TRAIL_START_STYLED:
            trail_start_styled(f, len, col, arg);
            break;
        case SC_OP_TRAIL_START_COLOR:
            trail_start_color(f, len, col, arg);
            break;
        case SC_OP_TRAIL_SET_TIME:
            trail_set_time(f, len, arg);
            break;
        }
    } break;
    case SC_OP_KILL_EFFECTS:
        effect_kill_for_fighter(f);
        break;
    case SC_OP_TRAIL_MASK:
        f->trail_mask = arg;
        break;
    case SC_OP_WEAPON_BURST:
        effect_start_weapon_burst(f, arg);
        break;
    case SC_OP_TRAIL_NEXT_STYLE:
        trail_set_next_style(f, arg);
        break;
    case SC_OP_TRAIL_CURRENT_STYLE:
        trail_set_current_style(f, arg);
        break;
    case SC_OP_CONTACT_FLASH:
        effect_spawn_contact_flash(f, CONTACT_FLASH_FRAMES);
        break;
    case SC_OP_DRIFT_PICTURE_A:
        effect_spawn_drift_picture(f, 0, 0x8004);
        effect_spawn_drift_picture(f, 0, 0x8182);
        break;
    case SC_OP_DRIFT_PICTURE_B:
        effect_spawn_drift_picture(f, 0, 0x8004);
        effect_spawn_drift_picture(f, 0, 0x8202);
        break;
    case SC_OP_BODY_FLAMES:
        effect_start_body_flames(f, arg);
        break;
    case SC_OP_LIMB_FLAMES:
        effect_start_limb_flames(f, arg);
        break;
    case SC_OP_AURA_LINES:
        effect_start_aura_lines(f, arg);
        break;
    case SC_OP_AURA_MOTES:
        effect_start_aura_motes(f, arg);
        break;
    case SC_OP_JOINT_SPARKS:
        effect_start_joint_sparks(f, arg);
        break;
    case SC_OP_CONTACT_HIT_EFFECT:
        hitbox_set_contact_from_slot(opp, arg);
        replay_record_event(f, effect_spawn_hit(opp, &opp->contact_point, opp->contact_bone, 6));
        break;
    case SC_OP_FLASH_LIGHT:
        flash_light_start(f, arg);
        break;
    case SC_OP_SCREEN_DIM_START:
        fighter_start_screen_dim(f, arg);
        break;
    case SC_OP_SCREEN_DIM_END:
        fighter_end_screen_dim(f, arg);
        break;
    case SC_OP_GROUND_BURST:
        effect_start_ground_burst(f, arg);
        break;
    case SC_OP_CLEAR_INPUT_HISTORY:
        input_history_clear(f, arg);
        break;
    case SC_OP_PLAY_SOUND:
        fighter_play_sound(f, arg);
        break;
    case SC_OP_EXPRESSION:
        if (g_match.scene != SC_SCENE_PROFILE)
            f->expression = arg;
        break;
    case SC_OP_CONTACT_SPOT:
        effect_set_contact_spot(f, 0.0f, 0.0f, 0.0f, arg);
        break;
    case SC_OP_ATTACK_SOUND:
        switch (arg) {
        case 0:
            if (f->style == SC_CHAR_IVY) {
                if (f->whip_extended)
                    f->attack_sound = 4;
                else
                    f->attack_sound = 1;
            } else {
                f->attack_sound = f->hit_sound_a;
            }
            break;
        case 1:
            if (f->style == SC_CHAR_IVY) {
                if (f->whip_extended)
                    f->attack_sound = 4;
                else
                    f->attack_sound = 1;
            } else {
                f->attack_sound = f->hit_sound_b;
            }
            break;
        case 2:
            f->attack_sound = 7;
            break;
        case 3:
            f->attack_sound = 8;
            break;
        }
        f->opponent->hit_sound = f->attack_sound;
        f->opponent->hit_sound_count = 1;
        break;
    case SC_OP_TRAIL_POWER:
        f->trail_power = arg > TRAIL_POWER_MAX ? TRAIL_POWER_MAX : arg;
        break;
    case SC_OP_ATTACK_SOUND_VARIANT:
        f->attack_sound_variant = f->opponent->hit_sound_variant = arg;
        break;
    case SC_OP_VISIBLE_PARTS:
        f->visible_parts = arg;
        break;
    case SC_OP_THROW_CAMERA:
        if (mission_is_enemy_wave_rule())
            break;
        camera_select_throw_shot(f, arg);
        break;
    case 0x809a:
        if (mission_is_enemy_wave_rule())
            return;
        break;
    case SC_OP_CAMERA_MODE:
        g_camera_state.mode = arg;
        break;
    case SC_OP_KATAR_ANGLES:
        weapon_set_katar_angles(f, arg);
        break;
    case SC_OP_KATAR_SPIN:
        weapon_set_katar_spin(f, arg);
        break;
    case SC_OP_WHIP_EXTEND:
        f->whip_extended = arg;
        break;
    case SC_OP_SET_FORM:
        f->form = arg;
        f->form_time = 0;
        break;
    case SC_OP_WIN_QUOTE:
        subtitle_start_win_quote(f, arg);
        break;
    case SC_OP_END_MOTION:
        debug_log_stub(k_msg_bad_change_motion_end_effect);
        break;
    case 0x8026:
    case 0x8027:
    case 0x8038:
    case 0x803e:
    case 0x8067:
    case 0x8068:
    case 0x806c:
    case 0x806d:
    case 0x806e:
    case 0x806f:
    case 0x8070:
    case 0x8071:
    case 0x8072:
    case 0x8073:
    case 0x8074:
    case 0x8075:
    case 0x8076:
    case 0x8077:
    case 0x8078:
    case 0x8079:
    case 0x8087:
    case 0x8097:
    case 0x8098:
    case 0x80a2:
    case 0x80a8:
    case 0x80b9:
    case 0x80ba:
    case 0x80be:
    case 0x80bf:
    case 0x80c1:
    case 0x80c2:
    case 0x80c3:
    case 0x80c5:
        break;
    }
}

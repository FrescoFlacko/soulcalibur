/* @unit 8c013f00-8c0166e0 @fill NOP:00 -round=zero -speed */
#define MAX(a, b) ((a) > (b) ? (a) : (b))

typedef struct { unsigned char time, op; short arg; } Event;
typedef struct { union { unsigned short word; unsigned char op; } code; short arg; } Order;
typedef struct { int flags; char pad_0004[10]; unsigned short first; char pad_0010[7]; unsigned char count; } MoveHead;
typedef struct { char pad_0000[9]; unsigned char stun_time; } AttackData;
typedef struct { char pad_0000[84]; } HitShake;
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
    int hit_count;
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
    int repeat_count;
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
    int forced_move;
    char pad_7B54[0x30];
    Event *event_tables[2];
    char pad_7B8C[0x44];
    MoveHead *move;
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
    int is_moving;
    int reaction;
    int lying_side;
    char pad_7C60[0x4];
    int crouching;
    int lying;
    char pad_7C6C[0x4];
    int unk_7C70;
    int unk_7C74;
    int is_advancing;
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
    Order orders[8];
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
typedef struct { char pad_0000[0x180]; int effects_on; } System;
typedef struct { int mode; } Camera;
typedef struct { int on; float x, y, z; } CameraShake;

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

void motion_events_begin(Fighter *f)
{
    MoveHead *head = f->move;
    Event *e;
    int i, n, flags;
    float end;

    f->next_event = f->first_event = f->event_tables[f->move_bank] + head->first;
    f->event_index = 0;
    f->constant_event_count = 0;
    f->event_count = head->count;
    e = f->next_event;
    n = f->event_count;
    for (i = 0; i < n; i++, e++) {
        if (e->time != 254)
            break;
        motion_run_op(f, e->op, e->arg);
        f->event_count--;
        f->next_event++;
    }
    e = f->next_event;
    f->constant_events = e;
    n = f->event_count;
    for (i = 0; i < n; i++, e++) {
        if (e->time == 255) {
            f->constant_event_count++;
            f->event_count--;
            f->next_event++;
        } else
            break;
    }
    e = f->next_event;
    n = f->event_count;
    end = 9999.0f;
    flags = f->throw_role | (head->flags & 0x100002);
    for (i = 0; i < n; i++, e++) {
        switch (e->op) {
        case 190:
            end = e->time;
            goto done;
        case 66:
        case 17:
            {
                float v = e->time;
                if (end > v)
                    end = v;
            }
            break;
        case 3:
        case 16:
            flags = 1;
            break;
        }
    }
    if (flags == 0)
        end = 9999.0f;
done:
    f->release_frame = end - 1.0f;
}

void motion_events_update(register Fighter *f)
{
    register int now = (int)f->frame;
    register Event *e;
    register int i;
    int t;

    now = now > 0 ? now : 0;
    if (g_match.rule == 13)
        return;
    e = f->constant_events;
    for (i = 0; i < f->constant_event_count; i++, e++)
        motion_run_op(f, e->op, e->arg);
    e = f->next_event;
    for (i = f->event_index; i < f->event_count; i++, e++) {
        t = e->time;
        if (t >= 221)
            t = f->tick_count + t - 254;
        if (now >= t) {
            motion_run_op(f, e->op, e->arg);
            f->next_event++;
            f->event_index++;
        }
    }
}

void motion_orders_run_entry(Fighter *f)
{
    Order *p = f->orders;
    int n = f->order_count;

    for (; n > 0; n--, p++) {
        if (!(p->code.word & 0x4000))
            motion_run_op(f, p->code.op, p->arg);
    }
}

void motion_orders_run_cancel(Fighter *f)
{
    Order *p = f->orders;
    int n = f->order_count;

    for (; n > 0; n--, p++) {
        if (p->code.word & 0x4000)
            motion_run_op(f, p->code.op, p->arg);
    }
}

void motion_events_skip_to_frame(Fighter *f)
{
    register Event *e = f->next_event;
    register int now = (int)f->last_frame;
    register int i;
    int t;

    for (i = f->event_index; i < f->event_count; i++, e++) {
        t = e->time;
        if (t >= 221)
            t = f->tick_count + t - 254;
        if (now >= t) {
            if (e->op < 122)
                motion_run_op(f, e->op, e->arg);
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

void fighter_start_screen_dim(Fighter *f, unsigned int code)
{
    f->dim_target = math_fixed12_to_float(4096 - ((code & 0xff00) >> 4));
    f->dim_step = f->dim_target / (float)(code & 255);
    f->dim_state = 1;
    f->dim_time = 0;
}

void fighter_end_screen_dim(Fighter *f, unsigned int n)
{
    f->dim_target = 0.0f;
    f->dim_step = f->dim_level / (float)n;
    f->dim_state = 3;
    f->dim_time = 0;
}

void fighter_update_screen_dim(Fighter *f)
{
    if (f->charge_state >= 6) {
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
        if (f->dim_time > 120) {
            f->dim_state = 3;
            f->dim_step = 0.125f;
        }
        break;
    case 3:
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
    case 0x8045:
    case 0x8056:
    case 0x8057:
    case 0x8058:
    case 0x806b:
    case 0x807a:
    case 0x807b:
    case 0x807c:
    case 0x807d:
    case 0x8082:
    case 0x8083:
    case 0x8084:
    case 0x8085:
    case 0x8086:
    case 0x8087:
    case 0x80a8:
    case 0x80b5:
    case 0x80c2:
    case 0x80c1:
    case 0x80c3:
        return 1;
    }
    return 0;
}

void motion_run_op(Fighter *f, int op, int arg)
{
    register Fighter *o;
    register int n;
    register float v;
    register float d;
    register float e;

    o = f->opponent;
    op |= 0x8000;
    if (g_system.effects_on <= 0 && !motion_op_is_effect_only(op))
        return;
    if (g_match.replay_recording) {
        switch (op) {
        case 0x8013:
        case 0x8014:
        case 0x8015:
        case 0x8016:
        case 0x8019:
        case 0x801a:
        case 0x801b:
        case 0x801c:
        case 0x801d:
        case 0x801e:
        case 0x801f:
        case 0x8020:
        case 0x8021:
        case 0x8022:
        case 0x8023:
        case 0x8024:
        case 0x8025:
        case 0x8026:
        case 0x8027:
        case 0x8028:
        case 0x8029:
        case 0x802a:
        case 0x802b:
        case 0x802c:
        case 0x802d:
        case 0x802e:
        case 0x802f:
        case 0x8030:
        case 0x8031:
        case 0x8034:
        case 0x8035:
        case 0x8036:
        case 0x8037:
        case 0x8038:
        case 0x8039:
        case 0x803a:
        case 0x803b:
        case 0x803c:
        case 0x803f:
        case 0x8041:
        case 0x8042:
        case 0x8043:
        case 0x8044:
        case 0x8046:
        case 0x8047:
        case 0x8048:
        case 0x8049:
        case 0x804a:
        case 0x804b:
        case 0x8052:
        case 0x805b:
        case 0x805c:
        case 0x805d:
        case 0x805e:
        case 0x805f:
        case 0x8065:
        case 0x8092:
        case 0x8093:
        case 0x8094:
        case 0x8095:
        case 0x8096:
        case 0x8099:
        case 0x809a:
        case 0x809b:
        case 0x809c:
        case 0x809d:
        case 0x809e:
        case 0x80a1:
        case 0x80a3:
        case 0x80a6:
        case 0x80a7:
        case 0x80a9:
        case 0x80aa:
        case 0x80b0:
        case 0x80b1:
        case 0x80b2:
        case 0x80b3:
        case 0x80b4:
        case 0x80b7:
        case 0x80b8:
        case 0x80bc:
        case 0x80bd:
        case 0x80be:
        case 0x80bf:
        case 0x80c0:
        case 0x80c4:
        case 0x80c5:
        case 0x80c6:
            break;
        case 0x8033:
        case 0x803d:
        case 0x8060:
        case 0x8080:
        case 0x8090:
        case 0x8091:
        case 0x80ab:
        case 0x80ac:
        case 0x80ad:
            if (f->ringout_state)
                return;
        default:
            replay_record_event(f, (unsigned char)op << 16 | (unsigned short)arg);
            break;
        }
    }
    switch (op) {
    case 0x8001:
        f->crouching = 1;
        f->flags_to_set |= 1;
        break;
    case 0x8002:
        f->crouching = 0;
        f->flags_to_keep &= ~1;
        break;
    case 0x8005:
        f->lying = 1;
        fighter_clear_airborne(f);
        if (!(f->move_flags & 0x8000000))
            f->reaction = 7;
        break;
    case 0x8006:
        f->lying = 0;
        break;
    case 0x8003:
        fighter_set_airborne(f, 1);
        break;
    case 0x8004:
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
    case 0x8009:
        f->look_mode = 1;
        break;
    case 0x800a:
        f->look_mode = 0;
        break;
    case 0x800b:
        f->guard = 1;
        break;
    case 0x800c:
        f->guard = 0;
        break;
    case 0x804c:
        f->guard_impact_on = 1;
        break;
    case 0x804d:
        f->guard_impact_on = 0;
        break;
    case 0x804e:
        f->is_moving = 1;
        break;
    case 0x804f:
        f->is_moving = 0;
        break;
    case 0x8050:
        f->is_advancing = 1;
        break;
    case 0x8051:
        f->is_advancing = 0;
        break;
    case 0x8041:
        f->can_fall_off_ring = 1;
        break;
    case 0x8042:
        if (f->ringout_state != 1)
            f->can_fall_off_ring = 0;
        break;
    case 0x8065:
        f->guard_point = arg;
        break;
    case 0x80a6:
        f->fall_phase = 1;
        f->velocity_y = f->last_move_y;
        f->gravity = f->gravity_limit;
        break;
    case 0x80b1:
        if (f->throw_role)
            f->offset_x = 0.0f;
        f->throw_role = 0;
        break;
    case 0x80a9:
        fighter_ringout_reset(f);
        break;
    case 0x8053:
        if (arg) {
            f->air_flags |= 0x100000;
        } else {
            f->air_flags &= ~0x100000;
            fighter_clear_airborne(f);
        }
        break;
    case 0x8054:
        if (arg)
            f->lying_side = 1;
        else
            f->lying_side = 0;
        break;
    case 0x8055:
        if (arg)
            f->lying_side = -1;
        else
            f->lying_side = 0;
        break;
    case 0x8052:
        if (arg)
            f->lock_guard_height = 1;
        else
            f->lock_guard_height = 0;
        break;
    case 0x80aa:
        fighter_start_eight_way_run(f, arg);
        break;
    case 0x805b:
        f->move_stance_rule = arg;
        break;
    case 0x805c:
        f->attack_stance_rule = o->hit_stance_rule = arg;
        break;
    case 0x805d:
        o->stun_time += (float)arg;
        break;
    case 0x80a3:
        f->move_variation = (int)((float)(rand() & 0x7fff) * (float)(arg >= 1 ? arg : 1) * 3.0517578125e-05f);
        break;
    case 0x800f:
        fighter_set_move_velocity(f, 0.0f, (float)arg / 1000.0f);
        fighter_set_airborne(f, 1);
        break;
    case 0x8010:
        fighter_set_move_velocity(f, 0.5f, (float)arg / 1000.0f);
        fighter_set_airborne(f, 1);
        break;
    case 0x8011:
        fighter_clear_velocity(f);
        fighter_clear_airborne(f);
        break;
    case 0x8012:
        fighter_clear_velocity(f);
        break;
    case 0x8043:
        fighter_set_move_velocity(f, math_fixed12_to_float(arg >> 4 & 0xff0), (float)(arg & 0xff) / 1000.0f);
        break;
    case 0x803f:
        f->turn_offset_mode = arg >> 14 & 3;
        f->turn_offset_target = math_wrap_half_turn(math_fixed12_to_float((arg & 0x7f) << 5));
        f->turn_offset_frames = arg >> 7 & 0x7f;
        f->turn_offset_start = f->frame;
        if (f->turn_offset_mode == 2) {
            if (f->turn_offset_frames)
                f->turn_offset_step = f->turn_offset_target / (float)f->turn_offset_frames;
            else
                f->turn_offset_step = f->turn_offset_target * 1.0f / MAX(1.0f, f->end_frame - f->turn_offset_start);
        }
        fighter_update_turn_offset(f);
        break;
    case 0x80b0:
        f->next_move_on_counter = arg;
        break;
    case 0x80bc:
        f->next_move_on_hit = arg;
        break;
    case 0x80bd:
        f->next_move_on_guard = arg;
        break;
    case 0x8015:
        f->target_speed = f->speed = f->base_speed;
        break;
    case 0x8016:
        f->target_speed = f->speed = -f->speed;
        break;
    case 0x8017:
        f->target_speed = f->speed = f->base_speed;
        break;
    case 0x8018:
        f->target_speed = f->speed = -f->base_speed;
        break;
    case 0x8019:
        if (f->stun_time > 0.0f)
            f->target_speed = f->speed = (f->end_frame - f->frame) / f->stun_time;
        break;
    case 0x8013:
        f->target_speed = f->speed = math_fixed12_to_float(arg);
        break;
    case 0x8046:
        f->target_speed = math_fixed12_to_float(arg);
        break;
    case 0x8014:
        f->target_speed = f->speed = 0.0f;
        break;
    case 0x801a:
        f->start_frame = (float)arg;
        break;
    case 0x804b:
        f->start_frame = (float)arg;
        f->last_frame = f->start_frame;
        f->continue_motion = 1;
        break;
    case 0x801b:
        f->start_frame = f->frame;
        break;
    case 0x801c:
        f->start_frame = f->end_frame - f->frame > 0.0f ? f->end_frame - f->frame : 0.0f;
        f->last_frame = f->start_frame + f->speed;
        break;
    case 0x801d:
        f->continue_motion = 1;
        break;
    case 0x801e:
        f->start_frame = f->frame;
        f->continue_motion = 1;
        break;
    case 0x801f:
        {
            float d = math_fixed12_to_float(arg);
            f->angle += d;
            f->angle = math_wrap_half_turn(f->angle);
            f->heading += d;
            f->heading = math_wrap_half_turn(f->heading);
        }
        fighter_update_opponent_angle(f);
        break;
    case 0x8095:
        f->angle = f->lying_angle + math_wrap_half_turn((float)arg);
        f->turn_pending = 0;
        break;
    case 0x8020:
        f->down_time -= 1.0f;
        break;
    case 0x8021:
        f->down_time -= 2.0f;
        break;
    case 0x8022:
        f->down_time = 0.0f;
        break;
    case 0x8023:
        f->stun_time -= 1.0f;
        if (f->stun_time < 0.0f) {
            f->speed = f->target_speed = 1.0f;
            if (f->opponent->attack_phase == 0)
                fighter_reset_combo_count(f);
        }
        break;
    case 0x8024:
        f->stun_time -= 6.0f;
        if (f->stun_time < 0.0f)
            f->speed = f->target_speed = 1.0f;
        break;
    case 0x8025:
        f->stun_time = 0.0f;
        break;
    case 0x8036:
        fighter_set_homing_params(f, arg);
        break;
    case 0x805f:
        f->angle += f->opponent_angle + math_fixed12_to_float(arg);
        break;
    case 0x803a:
        f->track_scale = math_fixed12_to_float(arg);
        break;
    case 0x8048:
        f->trackability = math_fixed12_to_float(arg);
        break;
    case 0x8049:
        f->track_bonus = math_fixed12_to_float(arg);
        break;
    case 0x8039:
        f->hold_distance_step = (float)arg / 1000.0f;
        break;
    case 0x8028:
        pose_overlay_start_motion(f, arg);
        switch (arg) {
        case 0:
        case 1:
            f->look_mode = 1;
            break;
        }
        break;
    case 0x8034:
        pose_overlay_start_fade(f, math_fixed12_to_float(-arg));
        break;
    case 0x8035:
        pose_clear_limb_goals(f);
        break;
    case 0x80c6:
        fighter_set_push_mode_from_flags(f, arg);
        break;
    case 0x8089:
        pose_set_foot_pins(f, arg);
        break;
    case 0x808c:
        pose_set_foot_pins(f, 1);
        fighter_play_sound(f, 144);
        break;
    case 0x808d:
        pose_set_foot_pins(f, 2);
        fighter_play_sound(f, 144);
        break;
    case 0x808e:
        pose_set_foot_pins(f, 1);
        fighter_play_sound(f, 144);
        effect_start_dust(f, 0x10000);
        break;
    case 0x808f:
        pose_set_foot_pins(f, 2);
        fighter_play_sound(f, 144);
        effect_start_dust(f, 0x80000);
        break;
    case 0x808a:
    case 0x808b:
        fighter_play_sound(f, 144);
        break;
    case 0x8090:
        effect_start_dust(f, 0x10000);
        break;
    case 0x8091:
        effect_start_dust(f, 0x80000);
        break;
    case 0x80ab:
        fighter_play_sound(f, 144);
        effect_start_dust(f, 0x10000);
        break;
    case 0x80ac:
        fighter_play_sound(f, 144);
        effect_start_dust(f, 0x80000);
        break;
    case 0x80ad:
        fighter_play_sound(f, 144);
        effect_start_dust(f, 0x10000);
        effect_start_dust(f, 0x80000);
        break;
    case 0x80ae:
        fighter_play_sound(f, 148);
        effect_start_ground_burst(f, 1094);
        g_camera_shake_state.y = (float)((unsigned short)arg & ~0x8000) / 1000.0f;
        if (arg & 0x8000)
            g_camera_shake_state.on = 1;
        else
            g_camera_shake_state.on = 0;
        break;
    case 0x80af:
        fighter_play_sound(f, 148);
        effect_start_dust(f, 0x72484);
        g_camera_shake_state.y = (float)((unsigned short)arg & ~0x8000) / 1000.0f;
        if (arg & 0x8000)
            g_camera_shake_state.on = 1;
        else
            g_camera_shake_state.on = 0;
        break;
    case 0x803b:
        f->follow_header = arg;
        break;
    case 0x803c:
        f->next_move = arg;
        break;
    case 0x8044:
        if (!f->ringout_state)
            f->next_move = arg | 0x800;
        break;
    case 0x8037:
        if (!f->ringout_state) {
            fighter_load_move_header(f, f->follow_header, 0);
            f->repeat_count = arg;
        }
        break;
    case 0x8096:
        if (arg)
            f->hold_next_move = 1;
        else
            f->hold_next_move = 0;
        break;
    case 0x80b4:
        f->skip_cancel_rules = 1;
        break;
    case 0x80b6:
        charge_begin(f, arg);
        break;
    case 0x80b7:
        charge_set_frame_window(f, arg);
        break;
    case 0x80b8:
        charge_set_rate(f, arg);
        break;
    case 0x80c4:
        charge_set_state(f, arg);
        break;
    case 0x80c9:
        f->charge_state = (arg >> 13 & 7) + 6;
        f->charge_limit = math_fixed12_to_float(arg & 0x1fff);
        break;
    case 0x806b:
        f->hidden = arg;
        break;
    case 0x804a:
        fighter_clear_buffered_move(f);
        break;
    case 0x809b:
        if (f->alternate_next_move != -1) {
            f->next_move = f->alternate_next_move;
            f->next_move_frame = 0.0f;
            fighter_clear_buffered_move(f);
        }
        break;
    case 0x8047:
        o->order_count = 0;
        charge_reset(o);
        fighter_start_move(o, arg);
        break;
    case 0x809e:
        o->forced_move = arg;
        break;
    case 0x8092:
        f->script_counter = 0;
        break;
    case 0x8093:
        f->script_counter += arg;
        break;
    case 0x8094:
        f->script_counter = arg;
        break;
    case 0x8029:
        n = 8;
        goto hit;
    case 0x802a:
        n = 4;
        goto hit;
    case 0x802b:
        n = 2;
        goto hit;
    case 0x802c:
        n = 1;
    hit:
        if (!(arg & 1)) {
            float c = o->damage * (v = n) / 8.0f;
            o->pending_damage += c;
            d = o->down_power * v / 8.0f;
            o->pending_down_time += d;
        }
        vibration_start(o, o->hit_sound, d * 1.5f);
        if (!(arg & 2))
        {
            float c = o->stun_power * (float)n / 8.0f;
            o->stun_time += c;
        }
        o->life_recovery = 0.0f;
        break;
    case 0x805e:
        {
            float d = (float)arg * f->attack_scale * o->defense_scale;
            if (g_match.rule == 8 && mission_filter_hit(o))
                break;
            o->pending_damage += d;
            vibration_start(o, o->hit_sound, d * 1.5f);
        }
        break;
    case 0x802d:
        n = 8;
        goto self;
    case 0x802e:
        n = 4;
        goto self;
    case 0x802f:
        n = 2;
        goto self;
    case 0x8030:
        n = 1;
    self:
        v = n;
        if (!(arg & 1)) {
            e = f->damage * v / 8.0f;
            f->pending_damage += e;
            e = f->down_power * v / 8.0f;
            f->pending_down_time += e;
        }
        vibration_start(f, f->hit_sound, e * 2.0f);
        if (!(arg & 2))
        {
            float c = f->stun_power * v / 8.0f;
            f->stun_time = c;
        }
        f->life_recovery = 0.0f;
        break;
    case 0x80b3:
        if (g_match.scene == 1) {
            if (g_match.rule != 8 || !mission_is_hit_limit_rule()) {
                f->life_recovery = (float)arg;
                vibration_start(f, 0, (float)arg * 2.0f);
            }
        }
        break;
    case 0x8032:
        f->stun_time = o->attack->stun_time;
        vibration_start(f, 0, 10.0f);
        break;
    case 0x807b:
        g_camera_shake_state.y = (float)((unsigned short)arg & ~0x8000) / 1000.0f;
        if (arg & 0x8000)
            g_camera_shake_state.on = 1;
        else
            g_camera_shake_state.on = 0;
        vibration_start(o, 0, g_camera_shake_state.y * 100.0f);
        vibration_start(f, 0, g_camera_shake_state.y * 100.0f);
        break;
    case 0x807c:
        g_camera_shake_state.x = (float)((unsigned short)arg & ~0x8000) / 1000.0f;
        if (arg & 0x8000)
            g_camera_shake_state.on = 1;
        else
            g_camera_shake_state.on = 0;
        vibration_start(o, 0, g_camera_shake_state.x * 100.0f);
        vibration_start(f, 0, g_camera_shake_state.x * 100.0f);
        break;
    case 0x807d:
        g_camera_shake_state.z = (float)((unsigned short)arg & ~0x8000) / 1000.0f;
        if (arg & 0x8000)
            g_camera_shake_state.on = 1;
        else
            g_camera_shake_state.on = 0;
        vibration_start(o, 0, g_camera_shake_state.z * 100.0f);
        vibration_start(f, 0, g_camera_shake_state.z * 100.0f);
        break;
    case 0x8059:
        weapon_set_visible_parts(f, arg);
        break;
    case 0x809c:
        f->camera_follow_rate = math_fixed12_to_float(arg);
        break;
    case 0x809d:
        f->camera_follow_rate = math_fixed12_to_float(arg);
        break;
    case 0x8085:
        hit_shake_setup(f, &f->first_hit_shake, arg, 0);
        break;
    case 0x8086:
        hit_shake_setup(f, &f->second_hit_shake, arg, 1);
        break;
    case 0x80b5:
        cloth_push_links_along_axis(f, (float)arg / 1000.0f * 2.2f);
        break;
    case 0x807f:
        effect_start_dust(f, 0x72484);
        break;
    case 0x8080:
        effect_start_dust(f, 0x90000);
        break;
    case 0x8033:
    case 0x803d:
    case 0x8060: {
            int kind = (arg & 24) >> 3;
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
            case 0x803d:
                trail_start_styled(f, len, col, arg);
                break;
            case 0x8060:
                trail_start_color(f, len, col, arg);
                break;
            case 0x8033:
                trail_set_time(f, len, arg);
                break;
            }
        }
        break;
    case 0x8061:
        effect_kill_for_fighter(f);
        break;
    case 0x8066:
        f->trail_mask = arg;
        break;
    case 0x805a:
        effect_start_weapon_burst(f, arg);
        break;
    case 0x8062:
        trail_set_next_style(f, arg);
        break;
    case 0x8063:
        trail_set_current_style(f, arg);
        break;
    case 0x8081:
        effect_spawn_contact_flash(f, 20);
        break;
    case 0x80c7:
        effect_spawn_drift_picture(f, 0, 0x8004);
        effect_spawn_drift_picture(f, 0, 0x8182);
        break;
    case 0x80c8:
        effect_spawn_drift_picture(f, 0, 0x8004);
        effect_spawn_drift_picture(f, 0, 0x8202);
        break;
    case 0x809f:
        effect_start_body_flames(f, arg);
        break;
    case 0x8064:
        effect_start_limb_flames(f, arg);
        break;
    case 0x80a0:
        effect_start_aura_lines(f, arg);
        break;
    case 0x80a5:
        effect_start_aura_motes(f, arg);
        break;
    case 0x80a4:
        effect_start_joint_sparks(f, arg);
        break;
    case 0x80a7:
        hitbox_set_contact_from_slot(o, arg);
        replay_record_event(f, effect_spawn_hit(o, &o->contact_point, o->contact_bone, 6));
        break;
    case 0x8082:
        flash_light_start(f, arg);
        break;
    case 0x8083:
        fighter_start_screen_dim(f, arg);
        break;
    case 0x8084:
        fighter_end_screen_dim(f, arg);
        break;
    case 0x807e:
        effect_start_ground_burst(f, arg);
        break;
    case 0x8031:
        input_history_clear(f, arg);
        break;
    case 0x807a:
        fighter_play_sound(f, arg);
        break;
    case 0x8045:
        if (g_match.scene != 15)
            f->expression = arg;
        break;
    case 0x8040:
        effect_set_contact_spot(f, 0.0f, 0.0f, 0.0f, arg);
        break;
    case 0x8088:
        switch (arg) {
        case 0:
            if (f->style == 11) {
                if (f->whip_extended)
                    f->attack_sound = 4;
                else
                    f->attack_sound = 1;
            } else {
                f->attack_sound = f->hit_sound_a;
            }
            break;
        case 1:
            if (f->style == 11) {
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
        f->opponent->hit_count = 1;
        break;
    case 0x80bb:
        f->trail_power = arg > 15 ? 15 : arg;
        break;
    case 0x8069:
        f->attack_sound_variant = f->opponent->hit_sound_variant = arg;
        break;
    case 0x806a:
        f->visible_parts = arg;
        break;
    case 0x8099:
        if (mission_is_enemy_wave_rule())
            break;
        camera_select_throw_shot(f, arg);
        break;
    case 0x809a:
        if (mission_is_enemy_wave_rule())
            return;
        break;
    case 0x80b2:
        g_camera_state.mode = arg;
        break;
    case 0x8056:
        weapon_set_katar_angles(f, arg);
        break;
    case 0x8057:
        weapon_set_katar_spin(f, arg);
        break;
    case 0x8058:
        f->whip_extended = arg;
        break;
    case 0x80c0:
        f->form = arg;
        f->form_time = 0;
        break;
    case 0x80ca:
        subtitle_start_win_quote(f, arg);
        break;
    case 0x80a1:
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

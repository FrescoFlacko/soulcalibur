/* @unit 8c024e00-8c0269a0 @fill NOP -round=zero -speed */
#include "game/battle.h"

/* Scene steps of the main game loop: the boss's entrance, the ring out, the demo and the round results.
 * Dead references: the `if (0)` lines and the first of two stores to one field emit no code, they only order registers. */

/* Parts of the shared structs that only the entrance scene uses */
typedef struct {
    char pad_0000[0x5DA4];
    int unk_5DA4;
    char pad_5DA8[0x1A94];
    int unk_783C;
    char pad_7840[0x6B0];
    float position_x, position_y, position_z;
    char pad_7EFC[0x6C];
    int unk_7F68;
    char pad_7F6C[0x38];
    float shake_fade;               /* 0x7FA4 */
} Entrant;
typedef struct { char pad_000[0xFC]; float light_x, light_y, light_z; int unk_108; short light_hue, light_value; } Arena;
typedef struct {
    float x, y, z;
    float unk_0C;
    float ax, ay, az;               /* 0x10 */
    float unk_1C;
    int on;                         /* 0x20 */
    float burst_time;
    float dist, speed;              /* 0x28 */
    float fade;                     /* 0x30 */
} Gate;
typedef struct { char pad_000000[0x4AFE0]; char burst[0x130000]; char load[1]; } LoadHeap;

typedef struct { short unk_00, unk_02; char pad_04[8]; char unk_0C, unk_0D, unk_0E, unk_0F; } PadCopy;
extern Fighter g_fighters[2];
extern GameState g_match;
extern Camera g_camera_state;
typedef struct { float n; } F1;
extern F1 g_challenger_banner_top_y, g_challenger_banner_top_h, g_challenger_banner_middle_y, g_challenger_banner_middle_h, g_challenger_banner_bottom_y, g_challenger_banner_bottom_h;
extern float g_challenger_banner_top_box[5], g_challenger_banner_middle_box[5], g_challenger_banner_bottom_box[5];
extern int g_challenger_banner_top_colors[4], g_challenger_banner_middle_colors[4], g_challenger_banner_bottom_colors[4];
extern char k_fmt_new_challenger_banner[], k_fmt_round_ko_banner[], k_fmt_replay_label[];
extern int g_system_mode, g_system_pause_allowed, g_system_stage_on, g_battle_exit_request, g_system_region;
extern int g_round_winner_side, g_system_demo_kind, g_system_replay_on, g_is_final_round, g_system_game_frame;
extern unsigned short g_round_result_voice_table_alt[], g_round_result_voice_table[];
extern char *g_round_result_text_table_alt[], *g_round_result_text_table[];
extern struct { int n; } g_practice_replay_count;
extern void render_gradient_box(float *b, int *col, int n, int m);
extern void text_printf_centered(float x, float y, const char *format, ...);
extern void text_printf(const char *format, ...);
extern int rand(void);
extern float math_wrap_half_turn(float x);
extern void round_set_scene(int n);
extern int round_scene_skip_to(int n);
extern int replay_advance(void);
extern void replay_start_playback(int n);
extern void round_goto_after_replay(void);
extern void bgm_stop(void), hud_hide_info_panel(void), pause_menu_close(void), file_queue_abort(void), fighter_clear_skin_overrides(void);
extern void camera_clear_orbit_input(void), effect_kill_all(void), effect_reset_battle(void), sound_stop_effects(void), bgm_duck_volume(void);
extern void camera_setup_replay_orbit(void), camera_update_replay_orbit(void), camera_reset(void);
extern void bgm_play(int n), effect_set_pool_active(int n), select_load_data_start(int n), mode_change(int n), sound_play_announcer(int n);
extern void noop_stub_fighter_reset(int n);
extern void mode_init_battle(Fighter *f), fighter_reset_action_state(Fighter *f);
int challenger_draw_banner(void);

extern unsigned int g_palette_dirty_banks;
extern int g_system_hud_on, g_system_fighter_draw_mode[2];
extern void bgm_fade_out(int n), sound_play_se(int a, int b, int c, int d), palette_set_brightness(int a, int b, int c);
extern void fighter_set_position(Fighter *f, float x, float y, float z, float angle), fighter_force_move(Fighter *f, int move);
extern void effect_set_contact_spot(Fighter *f, float x, float y, float z, int n), effect_start_aura_motes(Fighter *f, int n);
extern void vibration_start(Fighter *f, int n, float x), stage_soul_burst_trigger(Mtx *m, int n), vibration_cancel(Fighter *f);
extern void math_mtx_rot_zyx(Mtx *m, float x, float y, float z), math_matrix_scale_axes(Mtx *m, Vec3 *scale);
extern float math_atan2_turns(float x, float z);
extern System g_system;
extern Gate g_round_saved_number;
extern int g_round_scene_phase, g_round_scene_phase_time;
extern LoadHeap *g_work_ram;
extern void fighter_reset_move_queue(Fighter *f);
extern void hit_shake_setup(Fighter *f, Shake *shake, int code, int flip);
extern void screen_set_visible(int n);
extern void fade_start(int a, int b);
extern void fade_set_level(int kind, float level);
extern void flash_light_start(Fighter *f, int n);
extern void fighter_invalidate_loaded_files(Fighter *f);
extern void fighter_invalidate_weapon_file(Fighter *f);
extern int fighter_load(int side, int who, int color, int pose);
extern void fighter_clear_style_lock(void);
extern void fighter_ringout_reset(Fighter *f);
extern void mode_set_return_mode(int n);
extern void effect_burst_init(int n, char *a, char *b);
extern void effect_burst_draw(float ax, float ay, float az, float x, float y, float z, float t);
extern void effect_burst_update_sparks(int n);
extern int archive_read_file(int a, int id, int c, char *d, int e, volatile int *done);
extern void camera_setup_pose_shot(int n, int side);

#define ENTRANT(p) ((Entrant *)(p))
#define ARENA(p) ((Arena *)(p))
#define CAM_98 (*(float *)(g_camera_state.pad_0090 + 8))
#define CAM_A0 (*(float *)(g_camera_state.pad_0090 + 16))
#define HERO_X (x + 0.0f)
#define HERO_Z (z + 0.0f)
#define DEG(a) ((a) / 360.0f)
#define STEP g_round_scene_phase
#define TIME g_round_scene_phase_time
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((b) > (a) ? (b) : (a))

void round_intro_inferno_step(void)
{
    Gate *gate;
    System *sys;
    GameState *w = &g_match;
    Fighter *f = w->player_fighter;
    Fighter *o = w->cpu_fighter;
    CamRow *row = w->start_positions;
    float x = row->x / 1000.0f;
    float z = row->z / 1000.0f;
    int big = f->character.i_5C30 == 13;
    int n; float s, c;

    if (big) fighter_invalidate_weapon_file(f);
    sys = &g_system;
    switch (gate = &g_round_saved_number, w->scene_time) {
        case 0:
            hud_hide_info_panel();
            sys->screen_visible = 0;
            effect_kill_all();
            effect_reset_battle();
            sound_stop_effects();
            file_queue_abort();
            bgm_stop();
            sound_play_se(3, 42, 0, -1);
            fighter_reset_action_state(&g_fighters[0]);
            fighter_reset_action_state(&g_fighters[1]);
            STEP = 0; TIME = 0; gate->on = 0;
            gate->fade = 0.0f;
            break;
        case 2:
            n = 0;
            sys->busy[0] = 0;
            sys->load_end = archive_read_file(6, 5, n, &g_work_ram->load[n], n, &sys->busy[0]);
            while (!*(volatile int *)&sys->busy[0])
                ;
            screen_set_visible(1);
            fade_start(5, 30);
            break;
    }
    if (w->scene_time > 30) if (f->buttons_pressed.i_7890 & 0x8000) {
        STEP = 3;
        TIME = 0;
    }
    f->input_enabled = 1;
    f->buttons_held.i_7888 = f->buttons_pressed.i_7890 = 0;
    ENTRANT(f)->position_x = HERO_X;
    ENTRANT(f)->position_y = 2.0f;
    ENTRANT(f)->position_z = HERO_Z;
    if (sys->paused) {
    } else {
        switch (STEP) {
            case 0:
                if (sys->stage_brightness > 0.5f)
                    sys->stage_brightness -= 0.0078125f;
                switch (TIME) {
                    case 0:
                        fighter_ringout_reset(o);
                        fighter_reset_move_queue(o);
                        fighter_set_position(o, x + -5.0f, 0.0f, z + 0.3f, 0.25f);
                        fighter_force_move(o, 4097);
                        fighter_ringout_reset(f);
                        fighter_reset_move_queue(f);
                        fighter_set_position(f, x + -3.0f, 0.0f, HERO_Z, 0.25f);
                        f->script_counter = 0;
                        if (!big) fighter_force_move(f, 0); else fighter_force_move(f, 4);
                        w->inferno_forced = 1;
                        w->inferno_side = 2;
                        w->inferno_fighter = o;
                        w->inferno_level = 1.0f;
                        hit_shake_setup(f, &f->first_hit_shake, 0xf021, 0);
                        hit_shake_setup(o, &o->first_hit_shake, 0xf021, 1);
                        f->first_hit_shake.time = o->first_hit_shake.time = 0x92784;
                        g_camera_state.mode = 16;
                        CAM_98 = 0.02f;
                        CAM_A0 = 1.0f;
                        gate->on = 0;
                        break;
                    case 1:
                        vibration_start(f, 0, 20.0f);
                        ENTRANT(f)->unk_7F68 = 330;
                        break;
                }
                ENTRANT(f)->shake_fade = ENTRANT(o)->shake_fade = MIN(TIME * 1.0f, 100.0f);
                if (!big) {
                    if (TIME > 210)
                        ENTRANT(f)->unk_783C = 5;
                    if (TIME > 225) {
                        f->buttons_held.i_7888 = 64;
                        f->back_turned = 0;
                    }
                    if (TIME < 180) {
                        g_camera_state.yaw = TIME / 4096.0f + DEG(40.0f);
                        g_camera_state.pitch = -DEG(20.0f) - TIME / 4096.0f;
                        g_camera_state.distance = 5.0f - TIME * 12 / 1000.0f;
                        g_camera_state.target_x = f->root_matrix->x;
                        g_camera_state.target_y = f->root_matrix->y;
                        g_camera_state.target_z = f->root_matrix->z;
                    } else {
                        g_camera_state.yaw = 1.8f;
                        g_camera_state.yaw = DEG(55.0f);
                        g_camera_state.pitch = DEG(10.0f);
                        g_camera_state.distance = -DEG(20.0f);
                        g_camera_state.distance = 1.8f;
                        g_camera_state.target_x = f->root_matrix->x;
                        g_camera_state.target_y = f->root_matrix->y + 0.5f;
                        g_camera_state.target_z = f->root_matrix->z;
                    }
                } else {
                    if (TIME == 180)
                        f->script_counter = 1;
                    if (TIME < 150) {
                        g_camera_state.yaw = TIME * 2 / 4096.0f + DEG(40.0f);
                        g_camera_state.pitch = -DEG(20.0f) - TIME * 2 / 4096.0f;
                        g_camera_state.distance = 5.0f - TIME * 12 / 1000.0f;
                        g_camera_state.target_x = f->root_matrix->x;
                        g_camera_state.target_y = f->root_matrix->y;
                        g_camera_state.target_z = f->root_matrix->z;
                    } else {
                        g_camera_state.yaw = -DEG(20.0f);
                        g_camera_state.yaw = DEG(40.0f);
                        g_camera_state.yaw = DEG(55.0f);
                        g_camera_state.pitch = DEG(10.0f) - (TIME - 150) * 3 / 4096.0f;
                        g_camera_state.distance = DEG(55.0f);
                        g_camera_state.distance = 1.8f;
                        g_camera_state.target_x = f->root_matrix->x;
                        g_camera_state.target_y = f->root_matrix->y + 0.5f;
                        g_camera_state.target_z = f->root_matrix->z;
                    }
                }
                w->inferno_forced = 1;
                ARENA(w)->light_x = HERO_X;
                ARENA(w)->light_y = 1.5f;
                ARENA(w)->light_z = HERO_Z;
                w->inferno_level = TIME * 0.007f;
                ARENA(w)->light_value = 3073;
                if (0) w->inferno_forced = 4040;
                n = TIME + 3756;
                if (0) n++;
                ARENA(w)->light_hue = MIN(n, 4040);
                if (TIME > 240)
                    gate->fade += DEG(4.0f);
                if (TIME >= 330) {
                    STEP = 1;
                    TIME = 0;
                    vibration_cancel(f);
                    sys->pause_delay = 2;
                }
                break;
            case 1:
                f->buttons_held.i_7888 = 64;
                f->back_turned = 0;
                switch (TIME) {
                    case 0:
                        screen_set_visible(0);
                        if (0) sys->screen_visible = 0;
                        o->character.i_5C30 = 19;
                        o->costume = 2;
                        o->weapon_variant = 0;
                        fighter_load(o->side, 19, 2, 17);
                        w->inferno_level = 1.0f;
                        effect_set_pool_active(1);
                        fighter_reset_action_state(&g_fighters[0]);
                        fighter_reset_action_state(&g_fighters[1]);
                        fighter_set_position(o, HERO_X, 0.0f, HERO_Z, -0.25f);
                        fighter_force_move(o, 4);
                        g_camera_state.mode = 23;
                        g_camera_state.ease_rate = 1.0f;
                        g_camera_state.yaw = -0.25f;
                        g_camera_state.pitch = 0.0f;
                        gate->dist = 2.5f;
                        gate->speed = 0.0f;
                        gate->on = 1;
                        *(int *)sys->pad_0150 = 6;
                        sys->stage_on = 0;
                        effect_burst_init(f->costume & 1, g_work_ram->burst, g_work_ram->load);
                        gate->x = x + -2.33f;
                        gate->y = 0.0f;
                        gate->z = z + -0.42f;
                        gate->ax = 0.0f;
                        gate->ay = -0.125f;
                        gate->az = 0.0f;
                        gate->burst_time = 0.0f;
                        f->script_counter = 0;
                        break;
                    case 1:
                        screen_set_visible(1);
                        break;
                    case 10:
                        sound_play_se(3, 43, 0, -1);
                        f->active = 0;
                        vibration_start(f, 0, 20.0f);
                        ENTRANT(f)->unk_7F68 = 200;
                        if (0) sys->stage_brightness = z;
                        break;
                    case 210:
                        sound_play_se(3, 44, 0, -1);
                        g_camera_state.yaw = DEG(-60.0f);
                        g_camera_state.pitch = DEG(20.0f);
                        gate->dist = 2.0f;
                        gate->speed = 0.4f;
                        f->active = 1;
                        vibration_start(f, 0, 60.0f);
                        break;
                    case 300:
                        o->frame = 90.0f;
                        sound_play_se(3, 44, 0, -1);
                        g_camera_state.yaw = DEG(70.0f);
                        g_camera_state.pitch = DEG(-30.0f);
                        gate->dist = 2.5f;
                        gate->speed = 1.0f;
                        vibration_start(f, 0, 70.0f);
                        break;
                    case 390:
                        o->frame = 90.0f;
                        sound_play_se(3, 44, 0, -1);
                        g_camera_state.yaw = DEG(-60.0f);
                        g_camera_state.pitch = -0.0f;
                        gate->dist = 6.0f;
                        gate->speed = 2.0f;
                        vibration_start(f, 0, 80.0f);
                        break;
                }
                g_camera_state.target_x = o->root_matrix->x;
                g_camera_state.target_y = 1.5f;
                g_camera_state.target_z = o->root_matrix->z;
                g_camera_state.distance = gate->dist + gate->speed;
                gate->speed = -(gate->speed * 0.75f);
                gate->fade -= 0.006f;
                ENTRANT(f)->shake_fade = ENTRANT(o)->shake_fade = 50.0f;
                if (TIME >= 600) {
                    if (big) { STEP = 2; TIME = 0; } else { STEP = 3; TIME = 0; }
                }
                break;
            case 2:
                switch (TIME) {
                    case 0:
                        camera_setup_pose_shot(20, w->player_side);
                        fighter_reset_action_state(f);
                        fighter_reset_action_state(o);
                        break;
                    case 480:
                        f->script_counter = 3;
                        break;
                    case 720:
                        TIME = 0;
                        STEP = 3;
                        break;
                }
                ENTRANT(f)->shake_fade = ENTRANT(o)->shake_fade = 50.0f;
                if (TIME > 120) {
                    gate->y += MIN((0.6f - gate->y) * 0.015625f, 0.002f);
                    gate->x += (x + -3.0f - gate->x + 1.2f) * 0.015625f;
                    gate->z += (z - gate->z + -0.4f) * 0.015625f;
                    fsca(TIME * 64, &s, &c);
                    gate->ax = s * DEG(10.0f);
                    gate->ay += 0.000732421875f;
                    gate->ay = MIN(gate->ay, 0.0f);
                    gate->az += 0.000732421875f;
                    gate->az = MIN(gate->az, 0.25f);
                    g_camera_state.yaw += 0.00018f;
                    g_camera_state.distance -= 0.001f;
                }
                if (TIME > 400) {
                    gate->burst_time += DEG(6.0f);
                    gate->burst_time = 4.0f < gate->burst_time ? 4.0f : gate->burst_time;
                    if (TIME == 520) {
                        sound_play_se(3, 45, 0, -1);
                        flash_light_start(f, 416);
                    }
                }
                gate->fade = (TIME - 680) * 1.0f / 40.0f;
                break;
            case 3:
                switch (TIME) {
                    case 0:
                        sys->pause_delay = 3;
                        break;
                    case 1:
                        screen_set_visible(0);
                        break;
                    case 2:
                        fighter_invalidate_loaded_files(o);
                        f->active = 1;
                        fighter_clear_style_lock();
                        mode_change(16);
                        mode_set_return_mode(0);
                        screen_set_visible(0);
                        sys->screen_visible = 0;
                        CAM_A0 = 0.75f;
                        g_battle_exit_request = 1;
                        gate->on = 0;
                        w->inferno_forced = 0;
                        vibration_cancel(f);
                        break;
                }
                break;
        }
    }
    if (gate->on) {
        if (big) {
            float s, c;

            fsca((sys->game_frame << 5) * 16, &s, &c);
            if (0) s++;
            s = gate->y * s * 0.01f;
            effect_burst_draw(gate->ax, gate->ay, gate->az, gate->x, gate->y + s, gate->z, gate->burst_time);
            sys->fighter_draw_flags[f->side] = 74;
            ENTRANT(f)->unk_5DA4 = -1;
        }
        effect_burst_update_sparks(64);
    }
    gate->fade = MAX(gate->fade, 0.0f);
    gate->fade = MIN(gate->fade, 1.0f);
    if (gate->fade > 0.0f)
        fade_set_level(8, gate->fade);
}

void round_inferno_defeat_step(void)
{
    Fighter *w = g_match.player_fighter;
    Fighter *f = g_match.cpu_fighter;
    float s, t, u = 1.0f;    Vec4 v;
    int n, m;

    f->speed = f->target_speed = 0.625f;
    f->pose_blend_delay = 99999;
    switch (g_match.scene_time) {
        case 0:
            bgm_fade_out(0x780);
            hud_hide_info_panel();
            g_system_hud_on = 0;
            effect_kill_all();
            effect_reset_battle();
            sound_stop_effects();
            w->throw_role = 0;
            fighter_reset_action_state(w);
            fighter_set_position(w, -1.8f, 0.0f, 0.0f, 0.25f);
            fighter_force_move(w, 0);
            fighter_reset_action_state(f);
            fighter_set_position(f, 1.8f, 0.5f, 0.0f, -0.25f);
            fighter_force_move(f, 0x104d);
            f->defeat_kind = w->defeat_kind = 0;
            g_camera_state.distance = 6.0f;
            g_camera_state.target_y = 1.0f;
            g_camera_state.pitch = 0.0f;
            break;
        case 180:
            sound_play_se(3, 46, 0, -1);
            effect_set_contact_spot(f, 0.0f, 0.0f, 0.0f, 0x800d);
            effect_start_aura_motes(f, 0xd9a0);
            vibration_start(w, 0, 40.0f);
            break;
        case 240:
            effect_start_aura_motes(f, 0xe1a0);
            vibration_start(w, 0, 40.0f);
            break;
        case 300:
            effect_start_aura_motes(f, 0xd9a0);
            vibration_start(w, 0, 60.0f);
            break;
        case 330:
            stage_soul_burst_trigger(f->root_matrix, 64);
            vibration_start(w, 0, 80.0f);
            break;
        case 360:
            break;
    }
    m = g_match.scene_time;
    if (m >= 300) {
        if (m == 370) {
            effect_kill_all();
        } else {
            n = 256 - (m - 300) * 4;
            if (n < 0) {
                n = 0;
            }
            g_palette_dirty_banks |= 0x80000000;
            palette_set_brightness(0x3f0, 16, n);
            g_palette_dirty_banks |= 0x100000;
            palette_set_brightness(0x290, 16, n);
        }
    }
    f->pos.y = f->ground_height = g_match.scene_time * 0.008f + 0.5f;
    g_system_fighter_draw_mode[f->side] = 2;
    if (g_match.scene_time > 180) {
        s = ((420 - g_match.scene_time) * 1.0f) / 240.0f;
        v.x = v.y = v.z = s;
        f->tumble_matrix = (int)&f->mtx_394;
        math_mtx_rot_zyx(&f->mtx_394, 0.0f, -0.25f, 0.0f);
        math_matrix_scale_axes(&f->mtx_394, (Vec3 *)&v);
        g_match.inferno_level = s;
    }
    g_camera_state.mode = 16;
    g_camera_state.target_x = f->pos.x;
    g_camera_state.target_y += (f->root_matrix->y - g_camera_state.target_y + 0.5f) * 0.04f;
    g_camera_state.target_z = f->pos.z;
    g_camera_state.pitch += (math_atan2_turns(g_camera_state.target_y, 8.0f) - g_camera_state.pitch) * 0.04f;
    g_camera_state.yaw = f->angle;
    t = g_match.scene_time / 8192.0f + 0.015625f;
    if (w->side) {
        g_camera_state.yaw -= t;
    } else {
        g_camera_state.yaw += t;
    }
    round_scene_skip_to(390);
    if (g_match.scene_time > 390) {
        round_set_scene(13);
        bgm_stop();
        file_queue_abort();
        vibration_cancel(w);
    }
}

void round_goto_fight(void)
{
    round_set_scene(1);
}

int challenger_draw_banner(void)
{
    GameState *gs = &g_match;
    float t, a, b, x, c, y;
    int n, w, color;

    switch (gs->scene) {
        case 6:
        case 25:
        case 21:
            break;
        default:
            return 0;
    }
    n = gs->scene_time;
    t = (n > 64 ? 64 : n) / 64.0f;
    c = 349.0909f;
    a = t * 50.0f;
    b = t * 18.0f;
    g_challenger_banner_top_y.n = c - a;
    g_challenger_banner_top_h.n = a - b;
    g_challenger_banner_middle_y.n = c - b;
    g_challenger_banner_middle_h.n = b * 2.0f;
    y = c;
    y += b;
    g_challenger_banner_bottom_y.n = y;
    g_challenger_banner_bottom_h.n = a - b;
    render_gradient_box(g_challenger_banner_top_box, g_challenger_banner_top_colors, 2, 0);
    render_gradient_box(g_challenger_banner_middle_box, g_challenger_banner_middle_colors, 2, 0);
    render_gradient_box(g_challenger_banner_bottom_box, g_challenger_banner_bottom_colors, 2, 0);
    if (gs->scene_time > 32) {
        n = gs->scene_time;
        if (0) n = w;
        w = n - 32;
        while (0) ;
        x = +(-((w > 16 ? 16 : w) * 16 * 1.25f)) + 640.0f;
        if (n & 8) {
            color = 0xffe80000;
        } else {
            color = 0xffe8e800;
        }
        text_printf_centered((int)x, 331.0f, k_fmt_new_challenger_banner, color, 1.0f, 2000.0002f);
    }
    if (g_system_mode == 15) {
        gs->scene_time++;
    }
    return 1;
}

void challenger_step(void)
{

    switch (g_match.scene_time) {
        case 0:
            bgm_stop();
            g_fighters[0].input_enabled = g_fighters[1].input_enabled = 0;
            g_fighters[0].pose_blend_delay = g_fighters[1].pose_blend_delay = 0;
            g_camera_state.mode = 14;
            g_system_pause_allowed = 0;
            hud_hide_info_panel();
            break;
        case 2:
            if (g_match.streak_side == 0) { bgm_play(41); } else { bgm_play(42); }
            break;
    }
    pause_menu_close();
    challenger_draw_banner();
    switch (g_match.scene_time) {
        case 85:
            effect_set_pool_active(-1);
            g_match.replay_recording = 0;
            break;
        case 171:
            effect_set_pool_active(0);
            break;
        case 205:
            bgm_stop();
            file_queue_abort();
            break;
        case 225:
            select_load_data_start((int)g_work_ram);
            break;
        case 264:
            g_system_stage_on = 0;
            break;
    }
    if (g_match.scene_time > 265) {
        *(IntVec *)&g_match.total_time = *(IntVec *)&g_match.saved_total_time;
        mode_init_battle(g_fighters[g_match.streak_side].opponent);
        fighter_clear_skin_overrides();
        mode_change(14);
        g_battle_exit_request = 1;
    }
}

void round_ko_step(void)
{
    GameState *gs;
    Fighter *f;
    unsigned short *tbl;
    char **str;
    int n;

    if (g_system_region > 0) {
        str = g_round_result_text_table_alt;
        tbl = g_round_result_voice_table_alt;
    } else {
        str = g_round_result_text_table;
        tbl = g_round_result_voice_table;

    }
    pause_menu_close();
    gs = &g_match;
    if (gs->scene_time == 2) {
        sound_play_announcer(tbl[gs->round_result]);
        camera_clear_orbit_input();
    }
    text_printf_centered(320.0f, 220.0f, k_fmt_round_ko_banner, 1.0f, 0xffe8e800, 2000.0002f, str[gs->round_result]);
    if (gs->scene_time >= 120) {
        gs->replay_recording = 0;
    }
    f = g_fighters;
    if (f[0].defeat_kind == 3 || f[1].defeat_kind == 3 || g_round_winner_side == -1) {
        n = 120;
    } else {
        n = 180;
    }
    if (gs->scene_time > n && f[0].throw_role == 0 && f[1].throw_role == 0) {
        f[1].input_enabled = 0; f[0].input_enabled = 0;
        gs->replay_recording = 0;
        if (gs->rule == 6) {
            round_set_scene(0);
        } else if (gs->round_result < 4 && g_system_demo_kind == 0 && g_system_replay_on) {
            replay_start_playback(0);
        } else {
            round_goto_after_replay();
        }
    }
}

void replay_step(void)
{
    GameState *gs;
    Fighter *f, *w, *a, *b;
    int n;
    PadCopy *pad;
    int r, s, i;
    Fighter *p;

     a = &g_fighters[g_match.winner_side]; w = g_fighters; b = a->opponent;
    if (g_match.scene_time == 0) {

        fighter_reset_action_state(w);
        fighter_reset_action_state(&g_fighters[1]);
            noop_stub_fighter_reset(0);
        noop_stub_fighter_reset(1);
        effect_kill_all();
        effect_reset_battle();
        sound_stop_effects();
        bgm_duck_volume();
        if (g_match.rule != 6) {
            if (g_match.round_was_versus) {
                if (g_is_final_round) {
                    sound_play_announcer(26);
                    if (0) sound_play_announcer(26);
                } else if (a->life - b->life >= 150.0f) {
                    sound_play_announcer(26);
                } else {
                    sound_play_announcer(27);
                }
            } else {
                sound_play_announcer(g_match.winner_side == g_match.player_side ? 26 : 27);
            }
        }
        if (g_match.rule != 6 || g_practice_replay_count.n == 0) {
            camera_setup_replay_orbit();
        }
        hud_hide_info_panel();
        g_match.body_push_on = 0;
        g_fighters[0].pose_blend_delay = g_fighters[1].pose_blend_delay = 59940;
    }
    g_fighters[0].look_mode = g_fighters[1].look_mode = 0;
    if (g_match.is_versus == 0) {
        pad = (PadCopy *)&g_match.cpu_fighter->gamepad_held;
        pad->unk_00 = pad->unk_02 = 0;
        pad->unk_0C = pad->unk_0D = 0;
        pad->unk_0E = 0;
        pad->unk_0F = 0;
    }
    camera_update_replay_orbit();
    if (g_system_game_frame & 8) {
        text_printf(k_fmt_replay_label, 475.0f, 87.0f, 7, 0, 2000.0002f);
    }
    r = replay_advance();
    s = round_scene_skip_to(59940);
    if (r == 0 || s) {
        if (g_match.replay_mode == 1) {
            if (r == 0) {
                g_camera_state.yaw = math_wrap_half_turn((rand() & 0x7fff) * 3.0517578125e-05f);
                g_camera_state.pitch = (rand() & 0x7fff) * 3.3908419255e-06f + 0.09722222f;
                g_practice_replay_count.n++;
                replay_start_playback(1);
            } else {
                round_set_scene(0);
            }
        } else {
            camera_reset();
            round_goto_after_replay();
             g_fighters[0].event_count = g_fighters[1].event_count = 0;
        }
    }
}

/* @unit 8c024e00-8c0269a0 @fill NOP -round=zero -speed */
/* The scenes with a show of their own: Inferno's entry and defeat, a new challenger, the KO and the replay. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

/* Scene steps of the main game loop: the boss's entrance, the ring out, the demo and the round results.
 * Dead references: the `if (0)` lines and the first of two stores to one field emit no code, they only order registers. */

/* Parts of the shared structs that only the entrance scene uses */
typedef struct {
    char pad_0000[0x5DA4];
    int unk_5DA4;
    char pad_5DA8[0x1A94];
    int expression;
    char pad_7840[0x6B0];
    float look_x, look_y, look_z;
    char pad_7EFC[0x6C];
    int unk_7F68;
    char pad_7F6C[0x38];
    float shake_fade; /* 0x7FA4 */
} Entrant;
typedef struct {
    char pad_000[0xFC];
    float light_x, light_y, light_z;
    int unk_108;
    short light_hue, light_value;
} Arena;
typedef struct {
    float x, y, z;
    float unk_0C;
    float ax, ay, az; /* 0x10 */
    float unk_1C;
    int on; /* 0x20 */
    float burst_time;
    float dist, speed; /* 0x28 */
    float fade; /* 0x30 */
} Gate;
typedef struct {
    char pad_000000[0x4AFE0];
    char burst[0x130000];
    char load[1];
} LoadHeap;

typedef struct {
    short unk_00, unk_02;
    char pad_04[8];
    char unk_0C, unk_0D, unk_0E, unk_0F;
} PadCopy;
extern Fighter g_fighters[2];
extern GameState g_match;
extern Camera g_camera_state;
typedef struct {
    float n;
} F1;
extern F1 g_challenger_banner_top_y, g_challenger_banner_top_h, g_challenger_banner_middle_y,
    g_challenger_banner_middle_h, g_challenger_banner_bottom_y, g_challenger_banner_bottom_h;
extern float g_challenger_banner_top_box[5], g_challenger_banner_middle_box[5],
    g_challenger_banner_bottom_box[5];
extern int g_challenger_banner_top_colors[4], g_challenger_banner_middle_colors[4],
    g_challenger_banner_bottom_colors[4];
extern char k_fmt_new_challenger_banner[], k_fmt_round_ko_banner[], k_fmt_replay_label[];
extern int g_system_mode, g_system_pause_allowed, g_system_stage_on, g_battle_exit_request,
    g_system_region;
extern int g_round_winner_side, g_system_demo_kind, g_system_replay_on, g_is_final_round,
    g_system_game_frame;
extern unsigned short g_round_result_voice_table_alt[], g_round_result_voice_table[];
extern char *g_round_result_text_table_alt[], *g_round_result_text_table[];
extern struct {
    int n;
} g_practice_replay_count;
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
extern void bgm_stop(void), hud_hide_info_panel(void), pause_menu_close(void),
    file_queue_abort(void), fighter_clear_skin_overrides(void);
extern void camera_clear_orbit_input(void), effect_kill_all(void), effect_reset_battle(void),
    sound_stop_effects(void), bgm_duck_volume(void);
extern void camera_setup_replay_orbit(void), camera_update_replay_orbit(void), camera_reset(void);
extern void bgm_play(int n), effect_set_pool_active(int n), select_load_data_start(int n),
    mode_change(int n), sound_play_announcer(int n);
extern void noop_stub_fighter_reset(int n);
extern void mode_init_battle(Fighter *f), fighter_reset_action_state(Fighter *f);
int challenger_draw_banner(void);

extern unsigned int g_palette_dirty_banks;
extern int g_system_hud_on, g_system_fighter_draw_mode[2];
extern void bgm_fade_out(int n), sound_play_se(int a, int b, int c, int d),
    palette_set_brightness(int a, int b, int c);
extern void fighter_set_position(Fighter *f, float x, float y, float z, float angle),
    fighter_force_move(Fighter *f, int move);
extern void effect_set_contact_spot(Fighter *f, float x, float y, float z, int n),
    effect_start_aura_motes(Fighter *f, int n);
extern void vibration_start(Fighter *f, int n, float x), stage_soul_burst_trigger(Mtx *m, int n),
    vibration_cancel(Fighter *f);
extern void math_mtx_rot_zyx(Mtx *m, float x, float y, float z),
    math_matrix_scale_axes(Mtx *m, Vec3 *scale);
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

/* Inferno's entrance. The steps, by g_round_scene_phase. */
#define SE_FLAMES_START 42
#define SE_INFERNO_APPEARS 43
#define SE_GATE_BURST 44
#define SE_GATE_RISES 45
#define ENTRANCE_FADE_FRAMES 30
#define ENTRANCE_SKIP_DELAY 30
#define ENTRANCE_STEP_LAST 3
#define STAGE_DIM_STEP 0.0078125f
#define OLD_FIGHTER_X (-5.0f)
#define OLD_FIGHTER_Z 0.3f
#define OLD_FIGHTER_MOVE 4097
#define PLAYER_X (-3.0f)
#define MOVE_STAND 4
#define ENDLESS_SHAKE 0xf021
#define ENDLESS_SHAKE_TIME 0x92784
#define SHAKE_MAX_FADE 100.0f
#define EXPRESSION_START_TIME 210
#define ENTRANCE_EXPRESSION 5
#define EXPRESSION_END_TIME 225

/* Cuts of the first step, one set for each order of the fighters. */
#define CUT_TIME_A 180
#define CUT_TIME_B 150
#define CUT_DISTANCE 5.0f
#define CUT_DISTANCE_STEP 12
#define CLOSE_UP_DISTANCE 1.8f
#define CLOSE_UP_YAW 1.8f
#define FLAME_LIGHT_HEIGHT 1.5f
#define FLAME_LEVEL_STEP 0.007f
#define FLAME_LIGHT_VALUE 3073
#define FLAME_START_HUE 3756
#define FLAME_LAST_HUE 4040
#define FLAME_FADE_TIME 240
#define FLAMES_END_TIME 330

/* Inferno steps out of the gate. */
#define GATE_NEAR_DISTANCE 2.5f
#define GATE_X (-2.33f)
#define GATE_Z (-0.42f)
#define GATE_ANGLE_Y (-0.125f)
#define APPEAR_TIME 10
#define APPEAR_VIBRATION 20.0f
#define BURST_TIME_1 210
#define BURST_TIME_2 300
#define BURST_TIME_3 390
#define BURST_SPEED 0.4f
#define BURST_VIBRATION_1 60.0f
#define BURST_VIBRATION_2 70.0f
#define BURST_VIBRATION_3 80.0f
#define BURST_BOSS_FRAME 90.0f
#define GATE_FAR_DISTANCE 6.0f
#define ENTRANCE_TARGET_HEIGHT 1.5f
#define BURST_SPEED_DECAY 0.75f
#define GATE_FADE_STEP 0.006f
#define STEADY_SHAKE 50.0f
#define BURSTS_END_TIME 600

/* The gate rises and turns until it breaks. */
#define GATE_POSE_SHOT 20
#define PLAYER_REACTS_TIME 480
#define PLAYER_REACTS_COUNTER 3
#define GATE_STEP_END_TIME 720
#define GATE_RISE_DELAY 120
#define GATE_RISE_HEIGHT 0.6f
#define GATE_RISE_RATE 0.015625f
#define GATE_RISE_MAX_STEP 0.002f
#define GATE_RISE_X 1.2f
#define GATE_PLAYER_X (-3.0f)
#define GATE_RISE_Z (-0.4f)
#define GATE_SWAY_SPEED 64
#define GATE_TURN_STEP 0.000732421875f
#define RISE_YAW_STEP 0.00018f
#define RISE_DISTANCE_STEP 0.001f
#define GATE_BURST_START 400
#define GATE_BURST_LIMIT 4.0f
#define GATE_FLASH_TIME 520
#define FLASH_LIGHT_GATE 416
#define WHITE_OUT_TIME 680
#define WHITE_OUT_FRAMES 40.0f
#define ENTRANCE_PAUSE_DELAY 3
#define GATE_BOB 0.01f
#define GATE_SPARKS 64

/* Inferno's entry before the last fight, in four steps. 0: the player faces the changed Nightmare while the light
 * flickers; 1: Inferno appears in close shots; 2: only for Xianghua, her sword shows its true form; 3: load the
 * fight. Start skips to step 3. "big" is set for Xianghua, who has the longer version. */
void round_intro_inferno_step(void)
{
    Gate *gate;
    System *sys;
    GameState *w = &g_match;
    Fighter *player = w->player_fighter;
    Fighter *boss = w->cpu_fighter;
    CamRow *row = w->start_positions;
    float x = row->x / SC_MILLI;
    float z = row->z / SC_MILLI;
    int big = player->character.i_5C30 == SC_CHAR_XIANGHUA;
    int value;
    float sine, cosine;

    if (big)
        fighter_invalidate_weapon_file(player);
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
        sound_play_se(SC_SE_BANK_MENU, SE_FLAMES_START, 0, -1);
        fighter_reset_action_state(&g_fighters[0]);
        fighter_reset_action_state(&g_fighters[1]);
        STEP = 0;
        TIME = 0;
        gate->on = 0;
        gate->fade = 0.0f;
        break;
    case 2:
        value = 0;
        sys->busy[0] = 0;
        sys->load_end =
            archive_read_file(6, 5, value, &g_work_ram->load[value], value, &sys->busy[0]);
        while (!*(volatile int *)&sys->busy[0])
            ;
        screen_set_visible(1);
        fade_start(SC_FADE_FROM_BLACK, ENTRANCE_FADE_FRAMES);
        break;
    }
    /* Start skips the show. */
    if (w->scene_time > ENTRANCE_SKIP_DELAY)
        if (player->buttons_pressed.i_7890 & SC_PAD_START) {
            STEP = ENTRANCE_STEP_LAST;
            TIME = 0;
        }
    player->input_enabled = 1;
    player->buttons_held.i_7888 = player->buttons_pressed.i_7890 = 0;
    ENTRANT(player)->look_x = HERO_X;
    ENTRANT(player)->look_y = 2.0f;
    ENTRANT(player)->look_z = HERO_Z;
    if (sys->paused) {
    } else {
        switch (STEP) {
        case 0:
            if (sys->stage_brightness > 0.5f)
                sys->stage_brightness -= STAGE_DIM_STEP;
            switch (TIME) {
            case 0:
                fighter_ringout_reset(boss);
                fighter_reset_move_queue(boss);
                fighter_set_position(boss, x + OLD_FIGHTER_X, 0.0f, z + OLD_FIGHTER_Z, 0.25f);
                fighter_force_move(boss, OLD_FIGHTER_MOVE);
                fighter_ringout_reset(player);
                fighter_reset_move_queue(player);
                fighter_set_position(player, x + PLAYER_X, 0.0f, HERO_Z, 0.25f);
                player->script_counter = 0;
                if (!big)
                    fighter_force_move(player, 0);
                else
                    fighter_force_move(player, MOVE_STAND);
                w->inferno_forced = 1;
                w->inferno_side = 2;
                w->inferno_fighter = boss;
                w->inferno_level = 1.0f;
                hit_shake_setup(player, &player->first_hit_shake, ENDLESS_SHAKE, 0);
                hit_shake_setup(boss, &boss->first_hit_shake, ENDLESS_SHAKE, 1);
                player->first_hit_shake.time = boss->first_hit_shake.time = ENDLESS_SHAKE_TIME;
                g_camera_state.mode = SC_CAM_FREE_LOOK;
                CAM_98 = 0.02f;
                CAM_A0 = 1.0f;
                gate->on = 0;
                break;
            case 1:
                vibration_start(player, 0, APPEAR_VIBRATION);
                ENTRANT(player)->unk_7F68 = 330;
                break;
            }
            ENTRANT(player)->shake_fade = ENTRANT(boss)->shake_fade =
                MIN(TIME * 1.0f, SHAKE_MAX_FADE);
            if (!big) {
                if (TIME > EXPRESSION_START_TIME)
                    ENTRANT(player)->expression = ENTRANCE_EXPRESSION;
                if (TIME > EXPRESSION_END_TIME) {
                    player->buttons_held.i_7888 = SC_BTN_GUARD;
                    player->back_turned = 0;
                }
                if (TIME < CUT_TIME_A) {
                    g_camera_state.yaw = TIME / SC_FIXED_ONE + DEG(40.0f);
                    g_camera_state.pitch = -DEG(20.0f) - TIME / SC_FIXED_ONE;
                    g_camera_state.distance = CUT_DISTANCE - TIME * CUT_DISTANCE_STEP / SC_MILLI;
                    g_camera_state.target_x = player->root_matrix->x;
                    g_camera_state.target_y = player->root_matrix->y;
                    g_camera_state.target_z = player->root_matrix->z;
                } else {
                    g_camera_state.yaw = CLOSE_UP_YAW;
                    g_camera_state.yaw = DEG(55.0f);
                    g_camera_state.pitch = DEG(10.0f);
                    g_camera_state.distance = -DEG(20.0f);
                    g_camera_state.distance = CLOSE_UP_DISTANCE;
                    g_camera_state.target_x = player->root_matrix->x;
                    g_camera_state.target_y = player->root_matrix->y + 0.5f;
                    g_camera_state.target_z = player->root_matrix->z;
                }
            } else {
                if (TIME == CUT_TIME_A)
                    player->script_counter = 1;
                if (TIME < CUT_TIME_B) {
                    g_camera_state.yaw = TIME * 2 / SC_FIXED_ONE + DEG(40.0f);
                    g_camera_state.pitch = -DEG(20.0f) - TIME * 2 / SC_FIXED_ONE;
                    g_camera_state.distance = CUT_DISTANCE - TIME * CUT_DISTANCE_STEP / SC_MILLI;
                    g_camera_state.target_x = player->root_matrix->x;
                    g_camera_state.target_y = player->root_matrix->y;
                    g_camera_state.target_z = player->root_matrix->z;
                } else {
                    g_camera_state.yaw = -DEG(20.0f);
                    g_camera_state.yaw = DEG(40.0f);
                    g_camera_state.yaw = DEG(55.0f);
                    g_camera_state.pitch = DEG(10.0f) - (TIME - CUT_TIME_B) * 3 / SC_FIXED_ONE;
                    g_camera_state.distance = DEG(55.0f);
                    g_camera_state.distance = CLOSE_UP_DISTANCE;
                    g_camera_state.target_x = player->root_matrix->x;
                    g_camera_state.target_y = player->root_matrix->y + 0.5f;
                    g_camera_state.target_z = player->root_matrix->z;
                }
            }
            w->inferno_forced = 1;
            ARENA(w)->light_x = HERO_X;
            ARENA(w)->light_y = FLAME_LIGHT_HEIGHT;
            ARENA(w)->light_z = HERO_Z;
            w->inferno_level = TIME * FLAME_LEVEL_STEP;
            ARENA(w)->light_value = FLAME_LIGHT_VALUE;
            if (0)
                w->inferno_forced = 4040; /* SHC regalloc barrier */
            value = TIME + FLAME_START_HUE;
            if (0)
                value++; /* SHC regalloc barrier */
            ARENA(w)->light_hue = MIN(value, FLAME_LAST_HUE);
            if (TIME > FLAME_FADE_TIME)
                gate->fade += DEG(4.0f);
            if (TIME >= FLAMES_END_TIME) {
                STEP = 1;
                TIME = 0;
                vibration_cancel(player);
                sys->pause_delay = 2;
            }
            break;
        case 1:
            player->buttons_held.i_7888 = SC_BTN_GUARD;
            player->back_turned = 0;
            switch (TIME) {
            case 0:
                screen_set_visible(0);
                if (0)
                    sys->screen_visible = 0; /* SHC regalloc barrier */
                boss->character.i_5C30 = SC_CHAR_INFERNO;
                boss->costume = 2;
                boss->weapon_variant = 0;
                fighter_load(boss->side, SC_CHAR_INFERNO, 2, SC_CHAR_NIGHTMARE);
                w->inferno_level = 1.0f;
                effect_set_pool_active(1);
                fighter_reset_action_state(&g_fighters[0]);
                fighter_reset_action_state(&g_fighters[1]);
                fighter_set_position(boss, HERO_X, 0.0f, HERO_Z, -0.25f);
                fighter_force_move(boss, MOVE_STAND);
                g_camera_state.mode = SC_CAM_MANUAL;
                g_camera_state.ease_rate = 1.0f;
                g_camera_state.yaw = -SC_QUARTER_TURN;
                g_camera_state.pitch = 0.0f;
                gate->dist = GATE_NEAR_DISTANCE;
                gate->speed = 0.0f;
                gate->on = 1;
                *(int *)sys->pad_0150 = 6;
                sys->stage_on = 0;
                effect_burst_init(player->costume & 1, g_work_ram->burst, g_work_ram->load);
                gate->x = x + GATE_X;
                gate->y = 0.0f;
                gate->z = z + GATE_Z;
                gate->ax = 0.0f;
                gate->ay = GATE_ANGLE_Y;
                gate->az = 0.0f;
                gate->burst_time = 0.0f;
                player->script_counter = 0;
                break;
            case 1:
                screen_set_visible(1);
                break;
            case APPEAR_TIME:
                sound_play_se(SC_SE_BANK_MENU, SE_INFERNO_APPEARS, 0, -1);
                player->active = 0;
                vibration_start(player, 0, APPEAR_VIBRATION);
                ENTRANT(player)->unk_7F68 = 200;
                if (0)
                    sys->stage_brightness = z; /* SHC regalloc barrier */
                break;
            case BURST_TIME_1:
                sound_play_se(SC_SE_BANK_MENU, SE_GATE_BURST, 0, -1);
                g_camera_state.yaw = DEG(-60.0f);
                g_camera_state.pitch = DEG(20.0f);
                gate->dist = 2.0f;
                gate->speed = BURST_SPEED;
                player->active = 1;
                vibration_start(player, 0, BURST_VIBRATION_1);
                break;
            case BURST_TIME_2:
                boss->frame = BURST_BOSS_FRAME;
                sound_play_se(SC_SE_BANK_MENU, SE_GATE_BURST, 0, -1);
                g_camera_state.yaw = DEG(70.0f);
                g_camera_state.pitch = DEG(-30.0f);
                gate->dist = GATE_NEAR_DISTANCE;
                gate->speed = 1.0f;
                vibration_start(player, 0, BURST_VIBRATION_2);
                break;
            case BURST_TIME_3:
                boss->frame = BURST_BOSS_FRAME;
                sound_play_se(SC_SE_BANK_MENU, SE_GATE_BURST, 0, -1);
                g_camera_state.yaw = DEG(-60.0f);
                g_camera_state.pitch = -0.0f;
                gate->dist = GATE_FAR_DISTANCE;
                gate->speed = 2.0f;
                vibration_start(player, 0, BURST_VIBRATION_3);
                break;
            }
            g_camera_state.target_x = boss->root_matrix->x;
            g_camera_state.target_y = ENTRANCE_TARGET_HEIGHT;
            g_camera_state.target_z = boss->root_matrix->z;
            g_camera_state.distance = gate->dist + gate->speed;
            gate->speed = -(gate->speed * BURST_SPEED_DECAY);
            gate->fade -= GATE_FADE_STEP;
            ENTRANT(player)->shake_fade = ENTRANT(boss)->shake_fade = STEADY_SHAKE;
            if (TIME >= BURSTS_END_TIME) {
                if (big) {
                    STEP = 2;
                    TIME = 0;
                } else {
                    STEP = ENTRANCE_STEP_LAST;
                    TIME = 0;
                }
            }
            break;
        case 2:
            switch (TIME) {
            case 0:
                camera_setup_pose_shot(GATE_POSE_SHOT, w->player_side);
                fighter_reset_action_state(player);
                fighter_reset_action_state(boss);
                break;
            case PLAYER_REACTS_TIME:
                player->script_counter = PLAYER_REACTS_COUNTER;
                break;
            case GATE_STEP_END_TIME:
                TIME = 0;
                STEP = ENTRANCE_STEP_LAST;
                break;
            }
            ENTRANT(player)->shake_fade = ENTRANT(boss)->shake_fade = STEADY_SHAKE;
            if (TIME > GATE_RISE_DELAY) {
                gate->y += MIN((GATE_RISE_HEIGHT - gate->y) * GATE_RISE_RATE, GATE_RISE_MAX_STEP);
                gate->x += (x + GATE_PLAYER_X - gate->x + GATE_RISE_X) * GATE_RISE_RATE;
                gate->z += (z - gate->z + GATE_RISE_Z) * GATE_RISE_RATE;
                fsca(TIME * GATE_SWAY_SPEED, &sine, &cosine);
                gate->ax = sine * DEG(10.0f);
                gate->ay += GATE_TURN_STEP;
                gate->ay = MIN(gate->ay, 0.0f);
                gate->az += GATE_TURN_STEP;
                gate->az = MIN(gate->az, SC_QUARTER_TURN);
                g_camera_state.yaw += RISE_YAW_STEP;
                g_camera_state.distance -= RISE_DISTANCE_STEP;
            }
            if (TIME > GATE_BURST_START) {
                gate->burst_time += DEG(6.0f);
                gate->burst_time =
                    GATE_BURST_LIMIT < gate->burst_time ? GATE_BURST_LIMIT : gate->burst_time;
                if (TIME == GATE_FLASH_TIME) {
                    sound_play_se(SC_SE_BANK_MENU, SE_GATE_RISES, 0, -1);
                    flash_light_start(player, FLASH_LIGHT_GATE);
                }
            }
            gate->fade = (TIME - WHITE_OUT_TIME) * 1.0f / WHITE_OUT_FRAMES;
            break;
        case ENTRANCE_STEP_LAST:
            switch (TIME) {
            case 0:
                sys->pause_delay = ENTRANCE_PAUSE_DELAY;
                break;
            case 1:
                screen_set_visible(0);
                break;
            case 2:
                fighter_invalidate_loaded_files(boss);
                player->active = 1;
                fighter_clear_style_lock();
                mode_change(SC_MODE_DATA_READ_INIT);
                mode_set_return_mode(SC_MODE_GAME_INIT);
                screen_set_visible(0);
                sys->screen_visible = 0;
                CAM_A0 = 0.75f;
                g_battle_exit_request = 1;
                gate->on = 0;
                w->inferno_forced = 0;
                vibration_cancel(player);
                break;
            }
            break;
        }
    }
    /* Draw the burst around the sword. */
    if (gate->on) {
        if (big) {
            float sine, cosine;

            fsca((sys->game_frame << 5) * 16, &sine, &cosine);
            if (0)
                sine++; /* SHC regalloc barrier */
            sine = gate->y * sine * GATE_BOB;
            effect_burst_draw(gate->ax, gate->ay, gate->az, gate->x, gate->y + sine, gate->z,
                              gate->burst_time);
            sys->fighter_draw_flags[player->side] = 74;
            ENTRANT(player)->unk_5DA4 = -1;
        }
        effect_burst_update_sparks(GATE_SPARKS);
    }
    /* Fade the screen out at the end of a step. */
    gate->fade = MAX(gate->fade, 0.0f);
    gate->fade = MIN(gate->fade, 1.0f);
    if (gate->fade > 0.0f)
        fade_set_level(SC_FADE_TO_WHITE, gate->fade);
}

/* Inferno's defeat: it floats up in the middle, bursts into flames and the stage goes dark. */
#define DEFEAT_SPEED 0.625f
#define NO_BLEND_DELAY 99999
#define DEFEAT_MUSIC_FADE 0x780
#define DEFEAT_FIGHTER_X 1.8f
#define DEFEAT_START_HEIGHT 0.5f
#define DEFEAT_MOVE 0x104d
#define DEFEAT_DISTANCE 6.0f
#define DEFEAT_BURST_TIME_1 180
#define DEFEAT_BURST_TIME_2 240
#define DEFEAT_BURST_TIME_3 300
#define DEFEAT_SOUL_BURST_TIME 330
#define SE_INFERNO_DEFEAT 46
#define DEFEAT_MOTES_A 0xd9a0
#define DEFEAT_MOTES_B 0xe1a0
#define DEFEAT_VIBRATION 40.0f
#define DEFEAT_VIBRATION_3 60.0f
#define SOUL_BURST_COUNT 64
#define SOUL_BURST_VIBRATION 80.0f
#define DEFEAT_DARK_TIME 370
#define FULL_BRIGHTNESS 256
#define PALETTE_BANK_31 0x80000000
#define PALETTE_BANK_20 0x100000
#define STAGE_PALETTE_1 0x3f0
#define STAGE_PALETTE_2 0x290
#define COLORS_16 16
#define DEFEAT_RISE_STEP 0.008f
#define DEFEAT_SHRINK_END 420
#define DEFEAT_SHRINK_FRAMES 240.0f
#define DEFEAT_EASE_RATE 0.04f
#define DEFEAT_PITCH_DISTANCE 8.0f
#define DEFEAT_YAW_SCALE 8192.0f
#define DEFEAT_START_YAW 0.015625f
#define DEFEAT_FRAMES 390

/* Inferno's defeat: he rises, sheds sparks, shrinks and burns out while the camera circles, and then the mode-clear
 * scene follows. */
void round_inferno_defeat_step(void)
{
    Fighter *player = g_match.player_fighter;
    Fighter *boss = g_match.cpu_fighter;
    float scale, turn, unused_one = 1.0f;
    Vec4 scales;
    int brightness, time;

    boss->speed = boss->target_speed = DEFEAT_SPEED;
    boss->pose_blend_delay = NO_BLEND_DELAY;
    switch (g_match.scene_time) {
    case 0:
        bgm_fade_out(DEFEAT_MUSIC_FADE);
        hud_hide_info_panel();
        g_system_hud_on = 0;
        effect_kill_all();
        effect_reset_battle();
        sound_stop_effects();
        player->throw_role = SC_THROW_NONE;
        fighter_reset_action_state(player);
        fighter_set_position(player, -DEFEAT_FIGHTER_X, 0.0f, 0.0f, 0.25f);
        fighter_force_move(player, 0);
        fighter_reset_action_state(boss);
        fighter_set_position(boss, DEFEAT_FIGHTER_X, DEFEAT_START_HEIGHT, 0.0f, -0.25f);
        fighter_force_move(boss, DEFEAT_MOVE);
        boss->defeat_kind = player->defeat_kind = SC_DEFEAT_NONE;
        g_camera_state.distance = DEFEAT_DISTANCE;
        g_camera_state.target_y = 1.0f;
        g_camera_state.pitch = 0.0f;
        break;
    case DEFEAT_BURST_TIME_1:
        sound_play_se(SC_SE_BANK_MENU, SE_INFERNO_DEFEAT, 0, -1);
        effect_set_contact_spot(boss, 0.0f, 0.0f, 0.0f, 0x800d);
        effect_start_aura_motes(boss, DEFEAT_MOTES_A);
        vibration_start(player, 0, DEFEAT_VIBRATION);
        break;
    case DEFEAT_BURST_TIME_2:
        effect_start_aura_motes(boss, DEFEAT_MOTES_B);
        vibration_start(player, 0, DEFEAT_VIBRATION);
        break;
    case DEFEAT_BURST_TIME_3:
        effect_start_aura_motes(boss, DEFEAT_MOTES_A);
        vibration_start(player, 0, DEFEAT_VIBRATION_3);
        break;
    case DEFEAT_SOUL_BURST_TIME:
        stage_soul_burst_trigger(boss->root_matrix, SOUL_BURST_COUNT);
        vibration_start(player, 0, SOUL_BURST_VIBRATION);
        break;
    case 360:
        break;
    }
    time = g_match.scene_time;
    if (time >= DEFEAT_BURST_TIME_3) {
        if (time == DEFEAT_DARK_TIME) {
            effect_kill_all();
        } else {
            brightness = FULL_BRIGHTNESS - (time - DEFEAT_BURST_TIME_3) * 4;
            if (brightness < 0) {
                brightness = 0;
            }
            g_palette_dirty_banks |= PALETTE_BANK_31;
            palette_set_brightness(STAGE_PALETTE_1, COLORS_16, brightness);
            g_palette_dirty_banks |= PALETTE_BANK_20;
            palette_set_brightness(STAGE_PALETTE_2, COLORS_16, brightness);
        }
    }
    boss->pos.y = boss->ground_height = g_match.scene_time * DEFEAT_RISE_STEP + DEFEAT_START_HEIGHT;
    g_system_fighter_draw_mode[boss->side] = 2;
    if (g_match.scene_time > DEFEAT_BURST_TIME_1) {
        scale = ((DEFEAT_SHRINK_END - g_match.scene_time) * 1.0f) / DEFEAT_SHRINK_FRAMES;
        scales.x = scales.y = scales.z = scale;
        boss->tumble_matrix = (int)&boss->mtx_394;
        math_mtx_rot_zyx(&boss->mtx_394, 0.0f, -0.25f, 0.0f);
        math_matrix_scale_axes(&boss->mtx_394, (Vec3 *)&scales);
        g_match.inferno_level = scale;
    }
    g_camera_state.mode = SC_CAM_FREE_LOOK;
    g_camera_state.target_x = boss->pos.x;
    g_camera_state.target_y +=
        (boss->root_matrix->y - g_camera_state.target_y + 0.5f) * DEFEAT_EASE_RATE;
    g_camera_state.target_z = boss->pos.z;
    g_camera_state.pitch +=
        (math_atan2_turns(g_camera_state.target_y, DEFEAT_PITCH_DISTANCE) - g_camera_state.pitch) *
        DEFEAT_EASE_RATE;
    g_camera_state.yaw = boss->angle;
    turn = g_match.scene_time / DEFEAT_YAW_SCALE + DEFEAT_START_YAW;
    if (player->side) {
        g_camera_state.yaw -= turn;
    } else {
        g_camera_state.yaw += turn;
    }
    round_scene_skip_to(DEFEAT_FRAMES);
    if (g_match.scene_time > DEFEAT_FRAMES) {
        round_set_scene(SC_SCENE_MODE_CLEAR);
        bgm_stop();
        file_queue_abort();
        vibration_cancel(player);
    }
}

void round_goto_fight(void)
{
    round_set_scene(SC_SCENE_FIGHT);
}

/* The banner slides in and then runs across the screen. */
#define BANNER_SLIDE_FRAMES 64
#define BANNER_SLIDE_FRAMES_F 64.0f
#define BANNER_Y 349.0909f
#define BANNER_TOP 50.0f
#define BANNER_HALF_HEIGHT 18.0f
#define BANNER_TEXT_DELAY 32
#define BANNER_TEXT_FRAMES 16
#define BANNER_TEXT_STEP 16
#define BANNER_TEXT_STEP_SCALE 1.25f
#define BANNER_TEXT_START_X 640.0f
#define BANNER_BLINK_BIT 8
#define BANNER_RED 0xffe80000
#define BANNER_TEXT_Y 331.0f
#define TEXT_DEPTH 2000.0002f

int challenger_draw_banner(void)
{
    GameState *game = &g_match;
    float share, top, half_height, x, banner_y, y;
    int time, w, color;

    switch (game->scene) {
    case SC_SCENE_CHALLENGER:
    case SC_SCENE_CHALLENGER_AFTER_KO:
    case SC_SCENE_CHALLENGER_IN_REPLAY:
        break;
    default:
        return 0;
    }
    time = game->scene_time;
    share = (time > BANNER_SLIDE_FRAMES ? BANNER_SLIDE_FRAMES : time) / BANNER_SLIDE_FRAMES_F;
    banner_y = BANNER_Y;
    top = share * BANNER_TOP;
    half_height = share * BANNER_HALF_HEIGHT;
    g_challenger_banner_top_y.n = banner_y - top;
    g_challenger_banner_top_h.n = top - half_height;
    g_challenger_banner_middle_y.n = banner_y - half_height;
    g_challenger_banner_middle_h.n = half_height * 2.0f;
    y = banner_y;
    y += half_height;
    g_challenger_banner_bottom_y.n = y;
    g_challenger_banner_bottom_h.n = top - half_height;
    render_gradient_box(g_challenger_banner_top_box, g_challenger_banner_top_colors, 2, 0);
    render_gradient_box(g_challenger_banner_middle_box, g_challenger_banner_middle_colors, 2, 0);
    render_gradient_box(g_challenger_banner_bottom_box, g_challenger_banner_bottom_colors, 2, 0);
    if (game->scene_time > BANNER_TEXT_DELAY) {
        time = game->scene_time;
        if (0)
            time = w; /* SHC regalloc barrier */
        w = time - BANNER_TEXT_DELAY;
        while (0)
            ; /* SHC regalloc barrier */
        x = +(-((w > BANNER_TEXT_FRAMES ? BANNER_TEXT_FRAMES : w) * BANNER_TEXT_STEP *
                BANNER_TEXT_STEP_SCALE)) +
            BANNER_TEXT_START_X;
        if (time & BANNER_BLINK_BIT) {
            color = BANNER_RED;
        } else {
            color = SC_COLOR_YELLOW;
        }
        text_printf_centered((int)x, BANNER_TEXT_Y, k_fmt_new_challenger_banner, color, 1.0f,
                             TEXT_DEPTH);
    }
    if (g_system_mode == SC_MODE_CHARACTER_SELECT) {
        game->scene_time++;
    }
    return 1;
}

/* The scene of a new challenger: music, and the times of the announcer's lines and of the end. */
#define CHALLENGER_MUSIC_1P 41
#define CHALLENGER_MUSIC_2P 42
#define CHALLENGER_RECORDING_END_TIME 85
#define CHALLENGER_EFFECTS_OFF_TIME 171
#define CHALLENGER_MUSIC_OFF_TIME 205
#define CHALLENGER_LOAD_TIME 225
#define CHALLENGER_STAGE_OFF_TIME 264
#define CHALLENGER_FRAMES 265

void challenger_step(void)
{

    switch (g_match.scene_time) {
    case 0:
        bgm_stop();
        g_fighters[0].input_enabled = g_fighters[1].input_enabled = 0;
        g_fighters[0].pose_blend_delay = g_fighters[1].pose_blend_delay = 0;
        g_camera_state.mode = SC_CAM_JOIN;
        g_system_pause_allowed = 0;
        hud_hide_info_panel();
        break;
    case 2:
        if (g_match.streak_side == 0) {
            bgm_play(CHALLENGER_MUSIC_1P);
        } else {
            bgm_play(CHALLENGER_MUSIC_2P);
        }
        break;
    }
    pause_menu_close();
    challenger_draw_banner();
    switch (g_match.scene_time) {
    case CHALLENGER_RECORDING_END_TIME:
        effect_set_pool_active(-1);
        g_match.replay_recording = 0;
        break;
    case CHALLENGER_EFFECTS_OFF_TIME:
        effect_set_pool_active(0);
        break;
    case CHALLENGER_MUSIC_OFF_TIME:
        bgm_stop();
        file_queue_abort();
        break;
    case CHALLENGER_LOAD_TIME:
        select_load_data_start((int)g_work_ram);
        break;
    case CHALLENGER_STAGE_OFF_TIME:
        g_system_stage_on = 0;
        break;
    }
    if (g_match.scene_time > CHALLENGER_FRAMES) {
        *(IntVec *)&g_match.total_time = *(IntVec *)&g_match.saved_total_time;
        mode_init_battle(g_fighters[g_match.streak_side].opponent);
        fighter_clear_skin_overrides();
        mode_change(SC_MODE_CHARACTER_SELECT_INIT);
        g_battle_exit_request = 1;
    }
}

/* The end of a round, and the replay after it. */
#define KO_BANNER_Y 220.0f
#define KO_RECORDING_FRAMES 120
#define KO_SHORT_FRAMES 120 /* after a ring out or a draw there is less to see */
#define KO_FRAMES 180
#define REPLAYED_RESULTS 4 /* K.O., perfect and ring out are replayed */
#define BIG_WIN_LIFE_LEAD 150.0f
#define REPLAY_NO_TIME_LIMIT 59940
#define REPLAY_BLINK_BIT 8
#define REPLAY_LABEL_X 475.0f
#define REPLAY_LABEL_Y 87.0f
#define RAND_TO_TURNS 3.0517578125e-05f
#define RAND_TO_REPLAY_PITCH 3.3908419255e-06f
#define REPLAY_MIN_PITCH 0.09722222f /* 35 degrees */

void round_ko_step(void)
{
    GameState *game;
    Fighter *f;
    unsigned short *voices;
    char **texts;
    int end_time;

    if (g_system_region > 0) {
        texts = g_round_result_text_table_alt;
        voices = g_round_result_voice_table_alt;
    } else {
        texts = g_round_result_text_table;
        voices = g_round_result_voice_table;
    }
    pause_menu_close();
    game = &g_match;
    if (game->scene_time == 2) {
        sound_play_announcer(voices[game->round_result]);
        camera_clear_orbit_input();
    }
    text_printf_centered(SC_VIEW_CENTER_X, KO_BANNER_Y, k_fmt_round_ko_banner, 1.0f,
                         SC_COLOR_YELLOW, TEXT_DEPTH, texts[game->round_result]);
    if (game->scene_time >= KO_RECORDING_FRAMES) {
        game->replay_recording = 0;
    }
    f = g_fighters;
    if (f[0].defeat_kind == SC_DEFEAT_RING_OUT || f[1].defeat_kind == SC_DEFEAT_RING_OUT ||
        g_round_winner_side == -1) {
        end_time = KO_SHORT_FRAMES;
    } else {
        end_time = KO_FRAMES;
    }
    if (game->scene_time > end_time && f[0].throw_role == SC_THROW_NONE &&
        f[1].throw_role == SC_THROW_NONE) {
        f[1].input_enabled = 0;
        f[0].input_enabled = 0;
        game->replay_recording = 0;
        if (game->rule == SC_RULE_PRACTICE) {
            round_set_scene(SC_SCENE_READY);
        } else if (game->round_result < REPLAYED_RESULTS && g_system_demo_kind == SC_DEMO_NONE &&
                   g_system_replay_on) {
            replay_start_playback(0);
        } else {
            round_goto_after_replay();
        }
    }
}

/* Shows the replay after a round. The announcer comments on it on the first frame, the camera circles the fighters,
 * and at the end of the tape the match goes on. In practice the tape starts over from a new angle until the player
 * presses a button. */
void replay_step(void)
{
    GameState *game;
    Fighter *unused_f, *fighters, *winner, *loser;
    int unused_n;
    PadCopy *pad;
    int playing, skipped, i;
    Fighter *unused_p;

    winner = &g_fighters[g_match.winner_side];
    fighters = g_fighters;
    loser = winner->opponent;
    if (g_match.scene_time == 0) {

        fighter_reset_action_state(fighters);
        fighter_reset_action_state(&g_fighters[1]);
        noop_stub_fighter_reset(0);
        noop_stub_fighter_reset(1);
        effect_kill_all();
        effect_reset_battle();
        sound_stop_effects();
        bgm_duck_volume();
        if (g_match.rule != SC_RULE_PRACTICE) {
            if (g_match.round_was_versus) {
                if (g_is_final_round) {
                    sound_play_announcer(SC_ANNOUNCE_REPLAY_WIN);
                    if (0)
                        sound_play_announcer(26); /* SHC regalloc barrier */
                } else if (winner->life - loser->life >= BIG_WIN_LIFE_LEAD) {
                    sound_play_announcer(SC_ANNOUNCE_REPLAY_WIN);
                } else {
                    sound_play_announcer(SC_ANNOUNCE_REPLAY_OTHER);
                }
            } else {
                sound_play_announcer(g_match.winner_side == g_match.player_side
                                         ? SC_ANNOUNCE_REPLAY_WIN
                                         : SC_ANNOUNCE_REPLAY_OTHER);
            }
        }
        if (g_match.rule != SC_RULE_PRACTICE || g_practice_replay_count.n == 0) {
            camera_setup_replay_orbit();
        }
        hud_hide_info_panel();
        g_match.body_push_on = 0;
        g_fighters[0].pose_blend_delay = g_fighters[1].pose_blend_delay = REPLAY_NO_TIME_LIMIT;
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
    if (g_system_game_frame & REPLAY_BLINK_BIT) {
        text_printf(k_fmt_replay_label, REPLAY_LABEL_X, REPLAY_LABEL_Y, 7, 0, TEXT_DEPTH);
    }
    playing = replay_advance();
    skipped = round_scene_skip_to(REPLAY_NO_TIME_LIMIT);
    if (playing == 0 || skipped) {
        if (g_match.replay_mode == 1) {
            if (playing == 0) {
                g_camera_state.yaw = math_wrap_half_turn((rand() & SC_RAND_MAX) * RAND_TO_TURNS);
                g_camera_state.pitch =
                    (rand() & SC_RAND_MAX) * RAND_TO_REPLAY_PITCH + REPLAY_MIN_PITCH;
                g_practice_replay_count.n++;
                replay_start_playback(1);
            } else {
                round_set_scene(SC_SCENE_READY);
            }
        } else {
            camera_reset();
            round_goto_after_replay();
            g_fighters[0].event_count = g_fighters[1].event_count = 0;
        }
    }
}

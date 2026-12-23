/* @unit 8c037380-8c038380 @fill 00 -round=zero -speed */
/* The attract mode: demonstrations picked from a table, with their camera. */
#include "game/game_state.h"

typedef struct {
    signed char unk_00[19];
    signed char rival;
} Record;
typedef struct {
    unsigned char who;
    unsigned char rival;
    unsigned char stage;
    unsigned char pose;
    int frames;
    short x;
    short z;
    int dir;
} Demo;

typedef struct {
    char unk_000[0x804];
    int time;
    int unk_808;
    int fade_started;
    int play_count;
    float camera_distance;
    float camera_pitch;
    float camera_yaw;
} DemoWork;

typedef struct {
    char unk_00[0x12];
    short kind;
    char unk_14[0x14];
} CharaInfo;

typedef struct {
    unsigned short year;
    unsigned char month;
    unsigned char day;
    unsigned char hour;
    unsigned char minute;
    unsigned char second;
    unsigned char unk_07;
} Date;

extern Fighter g_fighters[2];
extern System g_system;
extern GameState g_match;
extern Camera g_camera_state;
extern DemoWork g_mode_work;
extern Demo g_enbu_performances[];
extern unsigned char g_enbu_order_list[];
extern Demo *g_enbu_current_demo;
extern Demo *g_enbu_current_performance;
extern CharaInfo g_character_info_tail[];
extern int g_enbu_performance_index;
extern int g_work_ram;
extern int g_enbu_order_index;
extern unsigned int g_enbu_costume;
extern int g_enbu_character;

extern int rand(void);
extern void syRtcGetDate(Date *date);
extern void kmSetPixelClipping(int a, int b, int c, int d);
extern void camera_reset(void);
extern float math_fixed12_to_float(int angle);
extern float math_wrap_half_turn(float angle);
extern void fighter_set_position(Fighter *f, float x, float y, float z, float turn);
extern void fighter_start_move(Fighter *f, int n);
extern void camera_reset_demo_origin(Fighter *f);
extern void camera_update_demo_track(void);
extern void battle_exit_clear(void);
extern void file_queue_abort(void);
extern void bgm_stop(void);
extern void effect_set_pool_active(int n);
extern void round_set_scene(int n);
extern float math_atan2_turns(float x, float z);
extern void fighter_invalidate_loaded_files(Fighter *f);
extern int costume_get_weapon_variant(Fighter *f);
extern int character_is_unlocked(int n);
extern void scroll_load_numbered_picture(int a, int b);
extern void fade_start(int a, int b);
extern void fighter_reset_file_sources(int n);
extern int costume_get_count(int who);
extern int fighter_load(int side, int who, int color, int pose);
extern void inferno_light_detect(void);
extern int stage_load(int stage);
extern void bgm_apply_fx_program(int n);
extern void battle_start(void);
extern void screen_wipe_start_preset(int n);
extern void stage_start_fade_in(void);
extern void scroll_draw(void);
extern float mode_time_get_ramp(int time, int fade);
extern void battle_update(void);
extern void title_draw_namco_urls(void);
extern void fade_set_level(int n, float rate);
extern void battle_exit_to_select(int n);
extern void pause_menu_close(void);
extern void battle_exit_cancel(void);
extern int theater_is_demo_unlocked(int who);
extern int character_pick_random(Fighter *f, int n);
extern int costume_pick_random(Fighter *f);
extern void mode_change(int n);

#define ABS(x) ((x) < 0.0f ? -(x) : (x))

void enbu_random_camera(void);
void enbu_next(void);
void enbu_set_character(int who);
static int find_order(int who);
int enbu_find_character(int who);
void enbu_set_costume(int n);
void enbu_step_character(int step);

void enbu_reset_view(void)
{
    g_mode_work.play_count = 0;
    g_mode_work.camera_distance = 2.0f;
    g_mode_work.camera_pitch = 0.0f;
    g_mode_work.camera_yaw = 0.0f;
}

void enbu_restart(Demo *demo)
{
    Fighter *last = g_fighters;
    Fighter *f = last;

    camera_reset();
    g_camera_state.ease_rate = 1.0f;
    for (; f <= last; f++) {
        fighter_set_position(f, demo->x / 1000.0f, 0.0f, demo->z / 1000.0f, math_fixed12_to_float(demo->dir));
        f->expression = 0;
        fighter_start_move(f, 0);
    }
    camera_reset_demo_origin(&g_fighters[0]);
    g_mode_work.time = 0;
    g_mode_work.fade_started = 0;
    g_mode_work.unk_808 = 0;
    g_system.exit_timer = 65;
    battle_exit_clear();
    file_queue_abort();
    bgm_stop();
    g_system.demo_kind = -1;
    effect_set_pool_active(1);
    round_set_scene(14);
}

void enbu_random_camera(void)
{
    Camera *cam = &g_camera_state;

    cam->mode = 16;
    cam->distance = 3.5f;
    cam->yaw = (rand() & 0x7fff) * 0.000030517578125f;
    cam->pitch = -((rand() & 0x7fff) * 2.1192762e-06f) + 0.00555555556f;
    cam->target_x = g_fighters[0].root_matrix->x;
    cam->target_z = g_fighters[0].root_matrix->z;
    cam->target_y = 1.2f;
}

int enbu_apply_camera_option(void)
{
        int phase = g_match.demo_camera;
    DemoWork *work = &g_mode_work;
    float dist = work->camera_distance;    Camera *cam = &g_camera_state;

    if (g_match.scene == 14) {
        switch (phase) {
        case 1:
            cam->distance = dist;
            cam->pitch = work->camera_pitch;
            cam->yaw = work->camera_yaw;
            break;
        case 0:
            if (g_system.unk_0198 > 0)
                camera_update_demo_track();
            break;
        case 2:
            enbu_random_camera();
            break;
        }
    } else {
        switch (phase) {
        case 1:
            cam->distance = dist;
            cam->pitch = work->camera_pitch;
            cam->yaw = work->camera_yaw;
            break;
        case 0:
            cam->mode = 2;
            break;
        case 2:
            enbu_random_camera();
            break;
        }
    }
    return 0;
}

void enbu_update_camera(void) {
    float d;
    unsigned int mode = g_match.scene;
    Fighter *f = (mode == 14) ? (g_match.player_fighter) : (g_match.menu_fighter);
    Camera *cam = &g_camera_state;
    switch (g_match.demo_camera) {
        case 0:
            if (mode == 14) {
            if (g_system.unk_0198 > 0) {
                cam->mode = 20;
            }
            else
            {
                cam->mode = 6;
                cam->distance = 3.0f;
                cam->yaw = 0.0f;
                cam->pitch = 0.0f;
 if (0) cam = (Camera *)mode; /* SHC regalloc barrier */
            }
        }
        else
        {
            cam->mode = 2;
        }
            break;
        case 1:
            g_mode_work.camera_distance = cam->distance;
            g_mode_work.camera_pitch = cam->pitch;
            g_mode_work.camera_yaw = cam->yaw;
            cam->input_locked = 0;
            cam->stay_above_floor = 1;
            cam->max_pitch = 0.111111111f;
            cam->input_side = f->side;
            if (g_match.scene == 14) {
            cam->mode = 6;
            cam->min_distance = 1.3f;
            cam->max_distance = 5.5f;
        }
        else
        {
            cam->mode = 5;
            cam->min_distance = 2.0f;
            cam->max_distance = 7.0f;
        }
            break;
        case 2:
        {
            register Fighter *p = g_fighters;
            float dx;
            float z;
            float x;
            x = (p = g_fighters)->root_matrix->x;
            z = p->root_matrix->z;
            dx = cam->eye_x - x;
            d = cam->eye_z - z;
            d = (math_wrap_half_turn(math_atan2_turns(dx, d) - cam->yaw) < 0.0f) ? (-math_wrap_half_turn(math_atan2_turns(dx, d) - g_camera_state.yaw)) : (math_wrap_half_turn(math_atan2_turns(dx, d) - g_camera_state.yaw));
            if (0.0555555556f < d)
                enbu_random_camera();
            dx = cam->eye_x - x;
            d = cam->eye_z - z;
            d = _builtin_sqrtf((dx * dx) + (d * d));
            if ((2.0f > d) || (10.0f < d))
                enbu_random_camera();
            if ((*(g_match.pad[f->side] + 1)) & 0x40)
                enbu_random_camera();
            break;
        }
    }
    if (!g_system.paused)
        return;
    cam->input_locked = 1;
}

int enbu_load(void) {
    int done = 0;
    Demo *demo = &g_enbu_performances[g_enbu_performance_index];
    int replay;
    int n;
    if (g_match.rule == 13) {
        replay = 1;
        round_set_scene(15);
    }
    else
    {
        replay = 0;
        g_system.demo_kind = -1;
    }
    if (g_system.mode_time == 0)
        g_enbu_current_performance = demo;
    else
        demo = g_enbu_current_performance;
    fighter_invalidate_loaded_files(&g_fighters[0]);
    fighter_invalidate_loaded_files(&g_fighters[1]);
    if ((!replay) && (g_system.mode_time < 9)) {
        g_fighters[0].character = demo->who;
        if (g_system.mode == 22) {
            g_fighters[0].weapon_variant = costume_get_weapon_variant(&g_fighters[0]);
        }
    }
    switch (g_system.mode_time) {
        case 0:
            g_match.inferno_side = -1;
            camera_reset();
            g_system.face_detail = 1;
            g_system.unk_0188 = 1;
            switch (g_character_info_tail[g_fighters[0].character].kind) {
            case 0:
            case 1:
                n = 4;
                break;
            case 2:
                n = 5;
                break;
            case 3:
                n = (character_is_unlocked(2)) ? (7) : (6);
                break;
        }
            scroll_load_numbered_picture(g_work_ram, n);
            if ((g_system.mode == 44) && (g_mode_work.play_count > 0))
            fade_start(7, 8);
        else
            fade_start(5, 8);
            break;
        case 9:
        {
            int color;
            int who;
            int pose;
            int rival;
            int stage;
            int first;
            kmSetPixelClipping(0, 0, 0, 0);
            fighter_reset_file_sources(0);
            if (replay) {
                Fighter *f = g_fighters;
                color = g_fighters->costume;
                who = f->character;
                pose = 0;
            }
            else
            {
                Fighter *f = g_fighters;
                unsigned int flag;
                flag = g_enbu_costume & 0x80000000;
                who = (f->style = demo->who);
                color = ((int) (g_enbu_costume & 15)) % costume_get_count(who);
                pose = demo->pose;
                if (16 == who) {
                    Fighter *f;
                    demo = &g_enbu_performances[(int) ((rand() & 0x7fff) * 0.00054931640625f)];
                    *(&g_enbu_current_performance) = demo;
                    color = ((int) (g_enbu_costume & 15)) % costume_get_count(who);
                    pose = demo->pose;
                    f = g_fighters;
                    f->style = demo->who;
                    f->locked_style = -1;
                    if (g_system.mode == 22)
                        g_fighters[0].weapon_variant = 3;
                }
                if (g_system.mode == 44)
                    color = color | flag;
                g_enbu_current_demo = demo;
            }
            if (!fighter_load(0, who, color, pose))
                return 0;
            {
                Fighter *f = &g_fighters[1];

                f->active = 0;
                f->character = g_fighters[0].character;
                inferno_light_detect();
            }
            first = demo->rival;
            stage = demo->stage;
            rival = first;
            if (replay) {
                rival = ((Record *) g_fighters[0].setup_row)->rival;
            }
            else
                if (g_system.mode == 44) {
                if (g_match.unk_0188)
                    rival = stage;
            }
            else
            {
                int spare[1];
                Date date;
                int month;
                int hour;
                syRtcGetDate(&date);
                month = date.month;
                hour = date.hour;
                if (0) { /* SHC regalloc barrier */
                    battle_start();
                    month = hour;
                }
                switch (who) {
                    case 1:
                        switch (month) {
                        case 12:
                        case 1:
                        case 2:
                            rival = stage;
                            break;
                    }
                        break;
                    case 12:
                    case 13:
                        switch (month) {
                        case 9:
                        case 10:
                        case 11:
                            rival = stage;
                            break;
                    }
                        break;
                    case 9:
                        if ((hour <= 4) || (19 <= hour))
                        rival = stage;
                        break;
                    case 18:
                        if ((hour == 15) && (date.minute <= 15))
                        rival = stage;
                        break;
                }
            }
            if (!stage_load(rival))
                return 0;
            bgm_apply_fx_program(g_match.stage_base_index);
            battle_start();
            if (!replay) {
                enbu_restart(demo);
                g_system.demo_kind = -1;
            }
            else
            {
                g_system.demo_kind = 0;
            }
            break;
        }
        case 10:
            screen_wipe_start_preset(0);
            if (!replay)
            enbu_next();
            stage_start_fade_in();
            done = 1;
            break;
    }
    if (g_system.mode_time <= 9)
        scroll_draw();
    return done;
}

int enbu_update(void) {
    Demo *demo = g_enbu_current_performance;
    register System *sys = &g_system;
    unsigned int save = sys->mode_time;
    float rate;
    sys->mode_time = g_mode_work.time;
    rate = mode_time_get_ramp(demo->frames, 90);
    sys->mode_time = save;
    if (!sys->paused)
        g_mode_work.time++;
    {
        Fighter *f = &g_fighters[0];
        if ((g_fighters[0].character == 16) && (f->style == 14))
            f->ground_height = -10.0f;
    }
    battle_update();
    if (((*(g_fighters + 0)).character == 11) && (g_system.mode_time > 0x244)) {
        Fighter *f = g_fighters;
        f->swing_kind = 0;
        f->attack_sound = 4;
        f->attack_sound_variant = 0;
    }
    if (sys->mode == 23) {
        title_draw_namco_urls();
        if (sys->mode == 23) {
            if (sys->mode_time > 300)
                fade_set_level(8, rate);
            if (rate >= 1.0f) {
                sys->demo_kind = 0;
                return 1;
            }
        }
    }
    return 0;
}

void enbu_watch_update(void) {
    Demo *demo = g_enbu_current_performance;
    DemoWork *work = &g_mode_work;
    int left;
    register System *sys;
    left = demo->frames - work->time;
    enbu_update_camera();
    if ((work->time == 1) && work->play_count)
        fade_start(7, 60);
    sys = &g_system;
    if ((!sys->exit_changes_mode) && (left < 120)) {
        sys->exit_timer = left;
        battle_exit_to_select(0);
        sys->exit_changes_mode = -1;
    }
    if ((work->time < 60) || (70 > left)) {
        sys->pause_allowed = 0;
        pause_menu_close();
    }
    else
        if (sys->exit_timer >= 64) {
        sys->pause_allowed = 1;
    }
    else
    {
        sys->pause_allowed = 0;
    }
    if (!((g_match.unk_0184 == 0) || (g_system.exit_changes_mode == 1))) {
        if ((left < 70) && g_system.exit_state) {
            battle_exit_cancel();
            sys->exit_changes_mode = -1;
        }
        if ((60 > left) && (!g_mode_work.fade_started)) {
            fade_start(8, 60);
            work->fade_started = 1;
        }
        switch (left) {
            case 0:
                work->play_count++;
                if (g_match.unk_0184 == 1) {
                enbu_restart(demo);
                sys->mode_time = 0;
            }
            else
            {
                Fighter *f = g_fighters;
                int old;
                old = g_fighters[0].character;
                while (old == f->character) {
                    left = character_pick_random(f, 2);
                    if (theater_is_demo_unlocked(left))
                        f->character = left;
                }
                f = g_fighters;
                enbu_set_character(f->character);
                g_fighters[1].character = 10;
                f->costume = costume_pick_random(f);
                enbu_set_costume(f->costume);
                mode_change(44);
            }
        }
    }
}

void enbu_begin(void)
{
    Demo *demo = g_enbu_current_performance;
    Fighter *f = g_fighters;

    g_fighters[1].active = 0;
    if (!g_match.scene_time) {
        Camera *cam = &g_camera_state;

        if (g_system.unk_0198 > 0) {
            cam->mode = 20;
        } else {
            cam->mode = 6;
            cam->distance = 3.0f;
            cam->yaw = 0.0f;
            cam->pitch = 0.0f;
        }
        f = g_fighters;
        f->pos.x = demo->x / 1000.0f;
        f->pos.z = demo->z / 1000.0f;
        f->rounds_since_entry++;
    }
    g_fighters[1].input_enabled = 0;
    g_fighters->input_enabled = 0;
}

void enbu_init_order(void)
{
    g_match.demo_index = 0;
    g_match.demo_character = 0;
    g_enbu_costume = 0;
    g_enbu_order_index = -1;
    enbu_next();
}

unsigned char *enbu_get_order_list(void)
{
    return g_enbu_order_list;
}

void enbu_next(void)
{
    unsigned char *list = g_enbu_order_list;

    if (0) g_enbu_order_index = 1; /* SHC regalloc barrier */
    g_enbu_order_index = g_enbu_order_index + 1;
    switch (list[g_enbu_order_index]) {
    case 126:
        g_enbu_costume++;
        enbu_next();
        break;
    case 127:
        g_enbu_order_index = 0;
        g_match.demo_index++;
        break;
    }
    g_match.demo_character = list[g_enbu_order_index];
    g_enbu_character = g_enbu_performances[g_match.demo_character].who;
    if (!theater_is_demo_unlocked(g_enbu_character))
        enbu_next();
}

static int find_order(int who)
{
    unsigned char *list = g_enbu_order_list;
    unsigned char *p = list;
    int i;

    (void)&list;
    for (i = 0; *p != 127; i++, p++) {
        if (g_enbu_performances[*p].who == who) {
            g_enbu_order_index = i;
            g_match.demo_character = *p;
            return 1;
        }
    }
    return 0;
}

int enbu_find_character(int who)
{
    Demo *demo;

    for (demo = g_enbu_performances; demo->who != 255; demo++) {
        if (demo->who == who)
            return find_order(who);
    }
    return 0;
}

void enbu_set_costume(int n)
{
    g_enbu_costume = n;
}

void enbu_step_character(int step)
{
    g_enbu_character += step;
    if (g_enbu_character > 21)
        g_enbu_character = 1;
    if (g_enbu_character < 1)
        g_enbu_character = 21;
    if (!enbu_find_character(g_enbu_character))
        enbu_step_character(step);
}

void enbu_set_character(int who)
{
    g_enbu_character = who;
    while (!enbu_find_character(who)) {
        enbu_step_character(1);
        return;
    }
}

/* @unit 8c037380-8c038380 @fill 00 -round=zero -speed */
/* The attract mode: demonstrations picked from a table, with their camera. */
#include "game/game_state.h"
#include "game/sc_gameplay_defs.h"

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

#define POSITION_SCALE 1000.0f
#define EXIT_FRAMES 65

void enbu_restart(Demo *demo)
{
    Fighter *last = g_fighters;
    Fighter *f = last;

    camera_reset();
    g_camera_state.ease_rate = 1.0f;
    for (; f <= last; f++) {
        fighter_set_position(f, demo->x / POSITION_SCALE, 0.0f, demo->z / POSITION_SCALE,
                             math_fixed12_to_float(demo->dir));
        f->expression = 0;
        fighter_start_move(f, 0);
    }
    camera_reset_demo_origin(&g_fighters[0]);
    g_mode_work.time = 0;
    g_mode_work.fade_started = 0;
    g_mode_work.unk_808 = 0;
    g_system.exit_timer = EXIT_FRAMES;
    battle_exit_clear();
    file_queue_abort();
    bgm_stop();
    g_system.demo_kind = SC_DEMO_ENBU;
    effect_set_pool_active(1);
    round_set_scene(SC_SCENE_ENBU);
}

/* A random camera for a performance. */
#define RANDOM_BITS 0x7fff
#define RANDOM_TO_UNIT 0.000030517578125f
#define START_DISTANCE 3.5f
#define START_PITCH_SCALE 2.1192762e-06f /* 25/360/32768 */
#define START_PITCH_OFFSET 0.00555555556f /* 2 degrees */
#define TARGET_HEIGHT 1.2f

void enbu_random_camera(void)
{
    Camera *cam = &g_camera_state;

    cam->mode = SC_CAM_FREE_LOOK;
    cam->distance = START_DISTANCE;
    cam->yaw = (rand() & RANDOM_BITS) * RANDOM_TO_UNIT;
    cam->pitch = -((rand() & RANDOM_BITS) * START_PITCH_SCALE) + START_PITCH_OFFSET;
    cam->target_x = g_fighters[0].root_matrix->x;
    cam->target_z = g_fighters[0].root_matrix->z;
    cam->target_y = TARGET_HEIGHT;
}

int enbu_apply_camera_option(void)
{
    int phase = g_match.demo_camera;
    DemoWork *work = &g_mode_work;
    float dist = work->camera_distance;
    Camera *cam = &g_camera_state;

    if (g_match.scene == SC_SCENE_ENBU) {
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
            cam->mode = SC_CAM_BATTLE;
            break;
        case 2:
            enbu_random_camera();
            break;
        }
    }
    return 0;
}

/* Limits while a performance runs. */
#define CAMERA_DISTANCE 3.0f
#define CAMERA_MOST_PITCH 0.111111111f /* 40 degrees */
#define CAMERA_LEAST_DISTANCE 1.3f
#define CAMERA_MOST_DISTANCE 5.5f
#define CAMERA_MOST_DISTANCE_WIDE 7.0f
#define CAMERA_HEADING_MARGIN 0.0555555556f /* 20 degrees */
#define CAMERA_NEAR 2.0f
#define CAMERA_FAR 10.0f

/* The camera of an exhibition. Kind 0 follows the recorded track, 1 lets the player turn it, and 2 picks a new random
 * view whenever the fighter gets too near, too far or out of the picture, or the player asks for one. */
void enbu_update_camera(void)
{
    float dist;
    unsigned int mode = g_match.scene;
    Fighter *viewer = (mode == SC_SCENE_ENBU) ? (g_match.player_fighter) : (g_match.menu_fighter);
    Camera *cam = &g_camera_state;
    switch (g_match.demo_camera) {
    case 0:
        if (mode == SC_SCENE_ENBU) {
            if (g_system.unk_0198 > 0) {
                cam->mode = SC_CAM_DEMO_TRACK;
            } else {
                cam->mode = SC_CAM_FOLLOW_1P;
                cam->distance = CAMERA_DISTANCE;
                cam->yaw = 0.0f;
                cam->pitch = 0.0f;
                if (0)
                    cam = (Camera *)mode; /* SHC regalloc barrier */
            }
        } else {
            cam->mode = SC_CAM_BATTLE;
        }
        break;
    case 1:
        g_mode_work.camera_distance = cam->distance;
        g_mode_work.camera_pitch = cam->pitch;
        g_mode_work.camera_yaw = cam->yaw;
        cam->input_locked = 0;
        cam->stay_above_floor = 1;
        cam->max_pitch = CAMERA_MOST_PITCH;
        cam->input_side = viewer->side;
        if (g_match.scene == SC_SCENE_ENBU) {
            cam->mode = SC_CAM_FOLLOW_1P;
            cam->min_distance = CAMERA_LEAST_DISTANCE;
            cam->max_distance = CAMERA_MOST_DISTANCE;
        } else {
            cam->mode = SC_CAM_FOLLOW_BOTH;
            cam->min_distance = 2.0f;
            cam->max_distance = CAMERA_MOST_DISTANCE_WIDE;
        }
        break;
    case 2: {
        register Fighter *fighter = g_fighters;
        float dx;
        float fighter_z;
        float fighter_x;
        fighter_x = (fighter = g_fighters)->root_matrix->x;
        fighter_z = fighter->root_matrix->z;
        dx = cam->eye_x - fighter_x;
        dist = cam->eye_z - fighter_z;
        dist = (math_wrap_half_turn(math_atan2_turns(dx, dist) - cam->yaw) < 0.0f)
                   ? (-math_wrap_half_turn(math_atan2_turns(dx, dist) - g_camera_state.yaw))
                   : (math_wrap_half_turn(math_atan2_turns(dx, dist) - g_camera_state.yaw));
        if (CAMERA_HEADING_MARGIN < dist)
            enbu_random_camera();
        dx = cam->eye_x - fighter_x;
        dist = cam->eye_z - fighter_z;
        dist = _builtin_sqrtf((dx * dx) + (dist * dist));
        if ((CAMERA_NEAR > dist) || (CAMERA_FAR < dist))
            enbu_random_camera();
        if ((*(g_match.pad[viewer->side] + 1)) & 0x40)
            enbu_random_camera();
        break;
    }
    }
    if (!g_system.paused)
        return;
    cam->input_locked = 1;
}

/* enbu_load: the step is the time of the mode. The picture depends on the kind of the character. */
#define LOAD_FILES_STEP 9
#define LOAD_DONE_STEP 10
#define PICTURE_KIND_0_1 4
#define PICTURE_KIND_2 5
#define PICTURE_KIND_3_LOCKED 6
#define PICTURE_KIND_3 7
#define LOAD_FADE_FRAMES 8
#define COSTUME_METAL 0x80000000
#define COSTUME_NUMBER_BITS 15
#define RANDOM_PERFORMANCE_SCALE 0.00054931640625f /* 18/32768 */
#define DEMO_WEAPON 3

/* Some performances take place somewhere else at the right time of the year or the day. */
#define DECEMBER 12
#define SEPTEMBER 9
#define OCTOBER 10
#define NOVEMBER 11
#define NIGHT_LAST_HOUR 4
#define NIGHT_FIRST_HOUR 19
#define ASTAROTH_HOUR 15
#define ASTAROTH_LAST_MINUTE 15

/* Loads an exhibition, or the scene of a character profile. Frame 0 chooses the performance and the loading picture,
 * frame 9 loads the fighter and the stage, frame 10 starts the show. Some characters get another stage in certain
 * months or hours of the console's clock. Returns 1 when it starts. */
int enbu_load(void)
{
    int done = 0;
    Demo *demo = &g_enbu_performances[g_enbu_performance_index];
    int replay;
    int n;
    if (g_match.rule == SC_RULE_CHARACTER_PROFILES) {
        replay = 1;
        round_set_scene(SC_SCENE_PROFILE);
    } else {
        replay = 0;
        g_system.demo_kind = SC_DEMO_ENBU;
    }
    if (g_system.mode_time == 0)
        g_enbu_current_performance = demo;
    else
        demo = g_enbu_current_performance;
    fighter_invalidate_loaded_files(&g_fighters[0]);
    fighter_invalidate_loaded_files(&g_fighters[1]);
    if ((!replay) && (g_system.mode_time < LOAD_FILES_STEP)) {
        g_fighters[0].character = demo->who;
        if (g_system.mode == SC_MODE_ENBU_INIT) {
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
            n = PICTURE_KIND_0_1;
            break;
        case 2:
            n = PICTURE_KIND_2;
            break;
        case 3:
            n = (character_is_unlocked(2)) ? (PICTURE_KIND_3) : (PICTURE_KIND_3_LOCKED);
            break;
        }
        scroll_load_numbered_picture(g_work_ram, n);
        if ((g_system.mode == SC_MODE_ENBU_THEATER_INIT) && (g_mode_work.play_count > 0))
            fade_start(SC_FADE_FROM_WHITE, LOAD_FADE_FRAMES);
        else
            fade_start(SC_FADE_FROM_BLACK, LOAD_FADE_FRAMES);
        break;
    case LOAD_FILES_STEP: {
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
        } else {
            Fighter *f = g_fighters;
            unsigned int flag;
            flag = g_enbu_costume & COSTUME_METAL;
            who = (f->style = demo->who);
            color = ((int)(g_enbu_costume & COSTUME_NUMBER_BITS)) % costume_get_count(who);
            pose = demo->pose;
            if (SC_CHAR_EDGE_MASTER == who) {
                Fighter *f;
                demo =
                    &g_enbu_performances[(int)((rand() & RANDOM_BITS) * RANDOM_PERFORMANCE_SCALE)];
                *(&g_enbu_current_performance) = demo;
                color = ((int)(g_enbu_costume & COSTUME_NUMBER_BITS)) % costume_get_count(who);
                pose = demo->pose;
                f = g_fighters;
                f->style = demo->who;
                f->locked_style = -1;
                if (g_system.mode == SC_MODE_ENBU_INIT)
                    g_fighters[0].weapon_variant = DEMO_WEAPON;
            }
            if (g_system.mode == SC_MODE_ENBU_THEATER_INIT)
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
            rival = ((Record *)g_fighters[0].setup_row)->rival;
        } else if (g_system.mode == SC_MODE_ENBU_THEATER_INIT) {
            if (g_match.unk_0188)
                rival = stage;
        } else {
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
            case SC_CHAR_MITSURUGI:
                switch (month) {
                case DECEMBER:
                case 1:
                case 2:
                    rival = stage;
                    break;
                }
                break;
            case SC_CHAR_KILIK:
            case SC_CHAR_XIANGHUA:
                switch (month) {
                case SEPTEMBER:
                case OCTOBER:
                case NOVEMBER:
                    rival = stage;
                    break;
                }
                break;
            case SC_CHAR_HWANG:
                if ((hour <= NIGHT_LAST_HOUR) || (NIGHT_FIRST_HOUR <= hour))
                    rival = stage;
                break;
            case SC_CHAR_ASTAROTH:
                if ((hour == ASTAROTH_HOUR) && (date.minute <= ASTAROTH_LAST_MINUTE))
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
            g_system.demo_kind = SC_DEMO_ENBU;
        } else {
            g_system.demo_kind = SC_DEMO_NONE;
        }
        break;
    }
    case LOAD_DONE_STEP:
        screen_wipe_start_preset(0);
        if (!replay)
            enbu_next();
        stage_start_fade_in();
        done = 1;
        break;
    }
    if (g_system.mode_time <= LOAD_FILES_STEP)
        scroll_draw();
    return done;
}

/* End of a performance. */
#define END_FADE_FRAMES 90
#define FLOOR_BELOW_STAGE (-10.0f)
#define IVY_SWING_END 0x244
#define IVY_SWING_SOUND 4
#define FADE_NOT_BEFORE 300
#define WATCH_FADE_FRAMES 60
#define WATCH_EXIT_LEFT 120
#define WATCH_FADE_LEFT 60
#define WATCH_LEAVE_LEFT 70
#define WATCH_START_FRAMES 60
#define WATCH_LAST_EXIT_TIME 64

int enbu_update(void)
{
    Demo *demo = g_enbu_current_performance;
    register System *sys = &g_system;
    unsigned int save = sys->mode_time;
    float rate;
    sys->mode_time = g_mode_work.time;
    rate = mode_time_get_ramp(demo->frames, END_FADE_FRAMES);
    sys->mode_time = save;
    if (!sys->paused)
        g_mode_work.time++;
    {
        Fighter *f = &g_fighters[0];
        if ((g_fighters[0].character == SC_CHAR_EDGE_MASTER) && (f->style == SC_CHAR_LIZARDMAN))
            f->ground_height = FLOOR_BELOW_STAGE;
    }
    battle_update();
    if (((*(g_fighters + 0)).character == SC_CHAR_IVY) && (g_system.mode_time > IVY_SWING_END)) {
        Fighter *f = g_fighters;
        f->swing_kind = 0;
        f->attack_sound = IVY_SWING_SOUND;
        f->attack_sound_variant = 0;
    }
    if (sys->mode == SC_MODE_ENBU) {
        title_draw_namco_urls();
        if (sys->mode == SC_MODE_ENBU) {
            if (sys->mode_time > FADE_NOT_BEFORE)
                fade_set_level(SC_FADE_TO_WHITE, rate);
            if (rate >= 1.0f) {
                sys->demo_kind = SC_DEMO_NONE;
                return 1;
            }
        }
    }
    return 0;
}

/* Runs an exhibition while it is watched: fades and pause menu, and at the end either repeats it or goes on to a
 * random unlocked character. */
void enbu_watch_update(void)
{
    Demo *demo = g_enbu_current_performance;
    DemoWork *work = &g_mode_work;
    int left;
    register System *sys;
    left = demo->frames - work->time;
    enbu_update_camera();
    if ((work->time == 1) && work->play_count)
        fade_start(SC_FADE_FROM_WHITE, WATCH_FADE_FRAMES);
    sys = &g_system;
    if ((!sys->exit_changes_mode) && (left < WATCH_EXIT_LEFT)) {
        sys->exit_timer = left;
        battle_exit_to_select(0);
        sys->exit_changes_mode = -1;
    }
    if ((work->time < WATCH_START_FRAMES) || (WATCH_LEAVE_LEFT > left)) {
        sys->pause_allowed = 0;
        pause_menu_close();
    } else if (sys->exit_timer >= WATCH_LAST_EXIT_TIME) {
        sys->pause_allowed = 1;
    } else {
        sys->pause_allowed = 0;
    }
    if (!((g_match.unk_0184 == 0) || (g_system.exit_changes_mode == 1))) {
        if ((left < WATCH_LEAVE_LEFT) && g_system.exit_state) {
            battle_exit_cancel();
            sys->exit_changes_mode = -1;
        }
        if ((WATCH_FADE_LEFT > left) && (!g_mode_work.fade_started)) {
            fade_start(SC_FADE_TO_WHITE, WATCH_FADE_FRAMES);
            work->fade_started = 1;
        }
        switch (left) {
        case 0:
            work->play_count++;
            if (g_match.unk_0184 == 1) {
                enbu_restart(demo);
                sys->mode_time = 0;
            } else {
                Fighter *fighter = g_fighters;
                int old;
                old = g_fighters[0].character;
                while (old == fighter->character) {
                    left = character_pick_random(fighter, 2);
                    if (theater_is_demo_unlocked(left))
                        fighter->character = left;
                }
                fighter = g_fighters;
                enbu_set_character(fighter->character);
                g_fighters[1].character = SC_CHAR_ARTHUR;
                fighter->costume = costume_pick_random(fighter);
                enbu_set_costume(fighter->costume);
                mode_change(SC_MODE_ENBU_THEATER_INIT);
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
            cam->mode = SC_CAM_DEMO_TRACK;
        } else {
            cam->mode = SC_CAM_FOLLOW_1P;
            cam->distance = CAMERA_DISTANCE;
            cam->yaw = 0.0f;
            cam->pitch = 0.0f;
        }
        f = g_fighters;
        f->pos.x = demo->x / POSITION_SCALE;
        f->pos.z = demo->z / POSITION_SCALE;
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

/* Commands between the characters of the order list, and the end of the performances. */
#define ORDER_NEXT_COSTUME 126
#define ORDER_RESTART 127
#define PERFORMANCES_END 255

void enbu_next(void)
{
    unsigned char *list = g_enbu_order_list;

    if (0)
        g_enbu_order_index = 1; /* SHC regalloc barrier */
    g_enbu_order_index = g_enbu_order_index + 1;
    switch (list[g_enbu_order_index]) {
    case ORDER_NEXT_COSTUME:
        g_enbu_costume++;
        enbu_next();
        break;
    case ORDER_RESTART:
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
    for (i = 0; *p != ORDER_RESTART; i++, p++) {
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

    for (demo = g_enbu_performances; demo->who != PERFORMANCES_END; demo++) {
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
    if (g_enbu_character > SC_CHAR_MAXI_TWO_NUNCHAKU)
        g_enbu_character = SC_CHAR_MITSURUGI;
    if (g_enbu_character < 1)
        g_enbu_character = SC_CHAR_MAXI_TWO_NUNCHAKU;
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

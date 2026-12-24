/* @unit 8c036da0-8c037380 @fill 00 -round=zero -speed */
/* Showcase scenes: the demo fight and the character profiles. */
#include "game/game_state.h"
#include "game/sc_gameplay_defs.h"

extern Fighter g_fighters[2];
extern GameState g_match;
extern System g_system;
typedef struct {
    int done;
    int timer;
} ShowWork;
extern ShowWork g_battle_mode_work;
extern int rand(void);
extern void effect_reset_battle(void);
extern int fade_start(int n0, int n1);
extern void round_set_scene(int n);
extern void sound_stop_effects(void);
extern void effect_kill_all(void);
typedef struct {
    char *name;
    int pad_4;
    char *weapon;
    char *origin;
    unsigned char how_old;
} CharText;
extern Camera g_camera_state;
extern int g_match_scene_time;
extern int g_system_region;
extern char k_fmt_showcase_text_setup[], k_fmt_showcase_name[], k_str_age_unknown[], k_fmt_age[],
    k_fmt_showcase_profile_line[], k_str_three_sectional_staff[], k_fmt_weapon[], k_fmt_origin[],
    k_fmt_showcase_text_reset[];
extern void fighter_reset_action_state(Fighter *f);
extern void fighter_set_position(Fighter *f, float x, float y, float z, float angle);
extern void fighter_ringout_reset(Fighter *f);
extern void fighter_force_move(Fighter *f, int n);
extern void text_printf(char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern int sprintf(char *buf, char *fmt, ...);
void demo_showcase_draw_profile(void);

/* The camera behind the winner, and random shots that last 180 frames. */
#define YAW_PER_FRAME 0.00024414f
#define YAW_START 0.0625f
#define PROFILE_DISTANCE 2.5f
#define SHOT_FRAMES 180
#define RANDOM_BITS 0x7fff
#define SHOT_KIND_SCALE 0.000091552734375f /* 3/32768 */
#define SHOT_KIND_FIRST 5
#define SHOT_PITCH_SCALE 0.000003814697265625f /* 0.125/32768 */
#define SHOT_PITCH_MOST 0.03125f
#define RANDOM_TO_UNIT 0.000030517578125f
#define SHOT_DISTANCE_SCALE 0.0001220703125f /* 4/32768 */
#define SHOT_DISTANCE_LEAST 2.0f

void demo_showcase_update_camera(int on)
{
    float k = 0.0625f;
    register Camera *cam = &g_camera_state;
    register Fighter *f;
    if (on) {
        f = g_fighters;
        cam->mode = SC_CAM_MANUAL;
        cam->yaw = f->heading + ((YAW_PER_FRAME * ((float)g_match.scene_time)) + (-YAW_START));
        cam->pitch = k;
        cam->target_x = f->root_matrix->x;
        cam->target_y = 1.0f;
        cam->target_z = f->root_matrix->z;
        cam->distance = PROFILE_DISTANCE;
        cam->ease_rate = 1.0f;
    } else if ((g_system.mode_time % SHOT_FRAMES) == 0) {
        cam->mode = (cam->last_mode = ((int)(((float)(rand() & RANDOM_BITS)) * SHOT_KIND_SCALE)) +
                                      SHOT_KIND_FIRST);
        cam->pitch = (-(((float)(rand() & RANDOM_BITS)) * SHOT_PITCH_SCALE)) + SHOT_PITCH_MOST;
        cam->pitch = (SHOT_PITCH_MOST > cam->pitch) ? (SHOT_PITCH_MOST) : (cam->pitch);
        cam->yaw = ((float)(rand() & RANDOM_BITS)) * RANDOM_TO_UNIT;
        cam->distance =
            (((float)(rand() & RANDOM_BITS)) * SHOT_DISTANCE_SCALE) + SHOT_DISTANCE_LEAST;
        cam->ease_rate = k;
    }
    cam->stay_above_floor = 1;
}

/* Leaving the demos: with both fire buttons, or when the time is over. */
#define SKIP_BUTTONS 12
#define SKIP_START 0x2000
#define FIGHT_FRAMES 900
#define FIGHT_MOST_FRAMES 1500
#define RESULT_FRAMES 40
#define RESULT_END 60
#define SHOWCASE_FRAMES 360
#define SHOWCASE_END 390
#define FADE_FRAMES 30
#define SECOND_FIGHTER_X 20.0f /* out of sight */
#define FLOOR_BELOW_STAGE (-10.0f)

void demo_fight_update(void)
{
    ShowWork *w = &g_battle_mode_work;
    GameState *game = &g_match;
    if (game->scene_time == 0) {
        game->body_push_on = 1;
        w->timer = 0;
    }
    {
        System *sys = &g_system;
        if (sys->unk_0108 == 0) {
            Key *key = sys->pad;
            if (0)
                sys->mode_time = sys->unk_0108; /* SHC regalloc barrier */
            if (0)
                sys->mode_time = key->unk_0004; /* SHC regalloc barrier */
            if ((((unsigned short)key->unk_0000 & SKIP_BUTTONS) == SKIP_BUTTONS) &&
                ((unsigned short)key->unk_0002 & SKIP_START)) {
                game->scene_time = FIGHT_FRAMES;
                sys->mode_time = FIGHT_FRAMES;
            }
        }
    }
    {
        Fighter *p = &g_fighters[1];
        if (game->scene_time == FIGHT_FRAMES && p->defeat_kind == SC_DEFEAT_NONE) {
            float one = 1.0f;
            g_fighters[1].life = p->damage_scale = one;
        }
    }
    if (g_fighters[1].defeat_kind)
        g_fighters[1].input_enabled = 0;
    if ((g_fighters[0].ringout_phase >= SC_RINGOUT_FALLING) ||
        (g_match_scene_time >= FIGHT_MOST_FRAMES)) {
        g_fighters[1].defeat_kind = SC_DEFEAT_KO;
        round_set_scene(SC_SCENE_DEMO_SHOWCASE);
    }
    if (g_fighters[1].defeat_kind) {
        w->timer++;
        if (w->timer >= RESULT_FRAMES)
            g_fighters[0].input_enabled = 0;
        if (w->timer >= RESULT_END)
            round_set_scene(SC_SCENE_DEMO_SHOWCASE);
    }
    demo_showcase_update_camera(0);
}

void demo_showcase_update(void)
{
    Fighter *fighter, *second;
    GameState *game;
    System *sys;
    second = &g_fighters[1];
    sys = &g_system;
    fighter = &g_fighters[0];
    game = &g_match;
    fighter->input_enabled = second->input_enabled = 0;
    {
        if (sys->unk_0108 == 0) {
            Key *key = sys->pad;
            if ((((unsigned short)key->unk_0000 & SKIP_BUTTONS) == SKIP_BUTTONS) &&
                ((unsigned short)key->unk_0002 & SKIP_START)) {
                game->scene_time = SHOWCASE_FRAMES;
                sys->mode_time = SHOWCASE_FRAMES;
            }
        }
    }
    if (game->scene_time < SHOWCASE_FRAMES && g_fighters[0].ringout_phase >= SC_RINGOUT_FALLING)
        game->scene_time = SHOWCASE_FRAMES;
    switch (game->scene_time) {
    case 0:
        fighter_reset_action_state(fighter);
        fighter_reset_action_state(second);
        effect_kill_all();
        effect_reset_battle();
        sound_stop_effects();
        if (fighter->ringout_phase >= SC_RINGOUT_FALLING) {
            fighter_set_position(fighter, 0.0f, 0.0f, 0.0f, 0.0f);
            second->ground_height = FLOOR_BELOW_STAGE;
            fighter_set_position(second, SECOND_FIGHTER_X, FLOOR_BELOW_STAGE, 2.0f, 0.0f);
        }
        fighter_ringout_reset(fighter);
        fighter_force_move(fighter, 4);
        break;
    case SHOWCASE_FRAMES:
        fade_start(SC_FADE_TO_BLACK, FADE_FRAMES);
        break;
    case SHOWCASE_END:
        g_battle_mode_work.done = 1;
        break;
    }
    demo_showcase_draw_profile();
    demo_showcase_update_camera(1);
}

/* The text of the profile. */
#define FADE_IN_LAST 127
#define ALPHA_SHIFT 25
#define TEXT_GREY 0xe8e8e8
#define TEXT_DEPTH 2000.00013f
#define NAME_Y 262.0f
#define LINE_1_Y 292.0f
#define OLDEST_KNOWN_AGE 100
#define LINE_2_Y 312.0f
#define LINE_3_Y 332.0f

void demo_showcase_draw_profile(void)
{
    char buf[256];
    int alpha;
    Fighter *f;
    float y;
    CharText *char_text;
    int color;
    (void)(&f);
    char_text = (CharText *)(f = g_fighters)->profile;
    alpha = g_match_scene_time;
    if (alpha > FADE_IN_LAST)
        alpha = FADE_IN_LAST;
    color = (alpha << ALPHA_SHIFT) | TEXT_GREY;
    y = NAME_Y;
    text_printf(k_fmt_showcase_text_setup, 1, 1, TEXT_DEPTH);
    if (f->unk_805C == 0) {
        char *weapon;
        text_printf_centered(SC_VIEW_CENTER_X, y, k_fmt_showcase_name, color, 1.0f,
                             char_text->name);
        y = LINE_1_Y;
        y = LINE_1_Y;
        if (char_text->how_old > OLDEST_KNOWN_AGE)
            sprintf(buf, k_str_age_unknown);
        else
            sprintf(buf, k_fmt_age, char_text->how_old);
        text_printf_centered(SC_VIEW_CENTER_X, y, k_fmt_showcase_profile_line, color, 1.0f, buf);
        y = LINE_2_Y;
        weapon = char_text->weapon;
        if (((*(g_fighters + 0)).character == SC_CHAR_MAXI) && (g_system_region == 2))
            weapon = k_str_three_sectional_staff;
        sprintf(buf, k_fmt_weapon, weapon);
        text_printf_centered(SC_VIEW_CENTER_X, y, k_fmt_showcase_profile_line, color, 1.0f, buf);
        y = LINE_3_Y;
        sprintf(buf, k_fmt_origin, char_text->origin);
        text_printf_centered(SC_VIEW_CENTER_X, y, k_fmt_showcase_profile_line, color, 1.0f, buf);
        if (0)
            text_printf_centered(SC_VIEW_CENTER_X, y, k_fmt_showcase_profile_line, color, 1.0f,
                                 buf); /* SHC regalloc barrier */
    }
    while (0)
        ; /* SHC regalloc barrier */
    text_printf(k_fmt_showcase_text_reset, 0, 0);
}

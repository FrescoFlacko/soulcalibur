/* @unit 8c036da0-8c037380 @fill 00 -round=zero -speed */
#include "game/game_state.h"

extern Fighter g_fighters[2];
extern GameState g_match;
extern System g_system;
typedef struct { int done; int timer; } ShowWork;
extern ShowWork g_battle_mode_work;
extern int rand(void);
extern void effect_reset_battle(void);
extern int fade_start(int n0, int n1);
extern void round_set_scene(int n);
extern void sound_stop_effects(void);
extern void effect_kill_all(void);
typedef struct { char *name; int pad_4; char *weapon; char *origin; unsigned char how_old; } CharText;
extern Camera g_camera_state;
extern int g_match_scene_time;
extern int g_system_region;
extern char k_fmt_showcase_text_setup[], k_fmt_showcase_name[], k_str_age_unknown[], k_fmt_age[], k_fmt_showcase_profile_line[], k_str_three_sectional_staff[], k_fmt_weapon[], k_fmt_origin[], k_fmt_showcase_text_reset[];
extern void fighter_reset_action_state(Fighter *f);
extern void fighter_set_position(Fighter *f, float x, float y, float z, float angle);
extern void fighter_ringout_reset(Fighter *f);
extern void fighter_force_move(Fighter *f, int n);
extern void text_printf(char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern int sprintf(char *buf, char *fmt, ...);
void demo_showcase_draw_profile(void);

void demo_showcase_update_camera(int on)
{
    float k = 0.0625f;
    register Camera *cam = &g_camera_state;
    register Fighter *f;
    if (on) {
        f = g_fighters;
        cam->mode = 23;
        cam->yaw = f->heading + ((0.00024414f * ((float) g_match.scene_time)) + (-0.0625f));
        cam->pitch = k;
        cam->target_x = f->root_matrix->x;
        cam->target_y = 1.0f;
        cam->target_z = f->root_matrix->z;
        cam->distance = 2.5f;
        cam->ease_rate = 1.0f;
    }
    else
    if ((g_system.mode_time % 180) == 0) {
        cam->mode = (cam->last_mode = ((int) (((float) (rand() & 0x7fff)) * 0.000091552734375f)) + 5);
        cam->pitch = (-(((float) (rand() & 0x7fff)) * 0.000003814697265625f)) + 0.03125f;
        cam->pitch = (0.03125f > cam->pitch) ? (0.03125f) : (cam->pitch);
        cam->yaw = ((float) (rand() & 0x7fff)) * 0.000030517578125f;
        cam->distance = (((float) (rand() & 0x7fff)) * 0.0001220703125f) + 2.0f;
        cam->ease_rate = k;
    }
    cam->stay_above_floor = 1;
}

void demo_fight_update(void) {
    ShowWork *w = &g_battle_mode_work;
    GameState *gs = &g_match;
    if (gs->scene_time == 0) {
        gs->body_push_on = 1;
        w->timer = 0;
    }
    {
        System *sys = &g_system;
        if (sys->unk_0108 == 0) {
            Key *key = sys->pad;
            if (0) sys->mode_time = sys->unk_0108; /* SHC regalloc barrier */
            if (0) sys->mode_time = key->unk_0004;
            if ((((unsigned short) key->unk_0000 & 12) == 12) && ((unsigned short) key->unk_0002 & 0x2000)) {
                gs->scene_time = 900;
                sys->mode_time = 900;
            }
        }
    }
    { Fighter *p = &g_fighters[1];
        if (gs->scene_time == 900 && p->defeat_kind == 0)
        { float one = 1.0f; g_fighters[1].life = p->damage_scale = one; }
    }
    if (g_fighters[1].defeat_kind)
        g_fighters[1].input_enabled = 0;
    if ((g_fighters[0].ringout_phase >= 2) || (g_match_scene_time >= 1500)) {
        g_fighters[1].defeat_kind = 1;
        round_set_scene(18);
    }
    if (g_fighters[1].defeat_kind) {
        w->timer++;
        if (w->timer >= 40)
            g_fighters[0].input_enabled = 0;
        if (w->timer >= 60)
            round_set_scene(18);
    }
    demo_showcase_update_camera(0);
}

void demo_showcase_update(void)
{
    Fighter *p0, *p1;
    GameState *gs;
    System *sys;
    p1 = &g_fighters[1];
    sys = &g_system;
    p0 = &g_fighters[0];
    gs = &g_match;
    p0->input_enabled = p1->input_enabled = 0;
    {
        if (sys->unk_0108 == 0) {
            Key *key = sys->pad;
            if ((((unsigned short) key->unk_0000 & 12) == 12) && ((unsigned short) key->unk_0002 & 0x2000)) {
                gs->scene_time = 360;
                sys->mode_time = 360;
            }
        }
    }
    if (gs->scene_time < 360 && g_fighters[0].ringout_phase >= 2)
        gs->scene_time = 360;
    switch (gs->scene_time) {
        case 0:
        fighter_reset_action_state(p0);
        fighter_reset_action_state(p1);
        effect_kill_all();
        effect_reset_battle();
        sound_stop_effects();
        if (p0->ringout_phase >= 2) {
            fighter_set_position(p0, 0.0f, 0.0f, 0.0f, 0.0f);
            p1->ground_height = -10.0f;
            fighter_set_position(p1, 20.0f, -10.0f, 2.0f, 0.0f);
        }
        fighter_ringout_reset(p0);
        fighter_force_move(p0, 4);
        break;
        case 360:
        fade_start(6, 30);
        break;
        case 390:
        g_battle_mode_work.done = 1;
        break;
    }
    demo_showcase_draw_profile();
    demo_showcase_update_camera(1);
}

void demo_showcase_draw_profile(void) {
    char buf[256];
    int n;
    Fighter *f;
    float y;
    CharText *t;
    int color;
    (void) (&f);
    t = (CharText *) (f = g_fighters)->profile;
    n = g_match_scene_time;
    if (n > 127)
        n = 127;
    color = (n << 25) | 0xe8e8e8;
    y = 262.0f;
    text_printf(k_fmt_showcase_text_setup, 1, 1, 2000.00013f);
    if (f->unk_805C == 0) {
        char *weapon;
        text_printf_centered(320.0f, y, k_fmt_showcase_name, color, 1.0f, t->name);
        y = 292.0f;
        y = 292.0f;
        if (t->how_old > 100)
            sprintf(buf, k_str_age_unknown);
        else
        sprintf(buf, k_fmt_age, t->how_old);
        text_printf_centered(320.0f, y, k_fmt_showcase_profile_line, color, 1.0f, buf);
        y = 312.0f;
        weapon = t->weapon;
        if (((*(g_fighters + 0)).character == 4) && (g_system_region == 2))
            weapon = k_str_three_sectional_staff;
        sprintf(buf, k_fmt_weapon, weapon);
        text_printf_centered(320.0f, y, k_fmt_showcase_profile_line, color, 1.0f, buf);
        y = 332.0f;
        sprintf(buf, k_fmt_origin, t->origin);
        text_printf_centered(320.0f, y, k_fmt_showcase_profile_line, color, 1.0f, buf);
        if (0) text_printf_centered(320.0f, y, k_fmt_showcase_profile_line, color, 1.0f, buf); /* SHC regalloc barrier */
    }
    while (0) ; /* SHC regalloc barrier */
    text_printf(k_fmt_showcase_text_reset, 0, 0);
}

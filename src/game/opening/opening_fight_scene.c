/* @unit 8c0cf120-8c0cfd00 -round=zero -speed */
#include "game/opening_scene.h"

typedef struct { short hue, saturation, value, level; } LightKey;
typedef struct {
    short unk_00, key0_saturation;
    short unk_04, unk_06;
    short unk_08, key1_saturation;
    char pad_0C[0x28 - 0x0C];
    LightKey key[3];
    char pad_40[0x58 - 0x40];
} StageLightKeys;
typedef struct {
    char pad_000[0x29C];
    StageLightKeys light;
} FightSceneDef;
extern FightSceneDef g_opening_scene_fight[];
extern char g_stage_light_sets[];
extern void stage_light_set(StageLightKeys *p);
extern void stage_light_update(void *p);
extern char g_opening_fight_scene_task_name[];
extern void opening_update_fight_scene();
extern int opening_fight_camera_init(void);
extern Vec4 g_wind_vector;
extern int g_opening_fight_camera_tracks_a[], g_opening_fight_motions_a[], g_opening_fight_motions_b[], g_opening_fight_camera_tracks_b[], g_opening_fight_motions_c[];
extern char g_opening_smoke_1p_task_name[], g_opening_smoke_2p_task_name[];
extern void wind_init_diagonal_reverse(void);
extern void wind_update_steady(void);
extern void opening_draw_fight_stance_background(unsigned int n);
extern void opening_draw_fight_first_face_background(unsigned int n);
extern void opening_draw_fight_faceoff_background(unsigned int n);
extern void opening_draw_fight_charge_background(unsigned int n);
extern void opening_draw_fight_attack_background_1p(unsigned int n);
extern void opening_draw_fight_attack_background_2p(unsigned int n);
extern void opening_start_vibration(int a, int b, int c);
extern void opening_spawn_smoke_1p_task();
extern void opening_spawn_smoke_2p_task();

void opening_set_fight_light_side(int side)
{
    StageLightKeys p;

    p = g_opening_scene_fight->light;
    if (side == 1) {
        p.key0_saturation += 2048;
        p.key1_saturation += 2048;
        p.key[0].hue = p.key[0].saturation = p.key[0].value = p.key[0].level = 1;
        p.key[1].hue = p.key[1].saturation = p.key[1].value = p.key[1].level = 1;
        p.key[2].hue = p.key[2].saturation = p.key[2].value = p.key[2].level = 1;
    }
    stage_light_set(&p);
    stage_light_update(g_stage_light_sets);
}

void opening_init_fight_scene(void)
{
    Task *t;
    SceneWork *w;
    Fighter *p;
    SceneState *s = &g_opening_state;

    opening_fight_camera_init();
    p = &g_fighters[SEL.fighter];
    p->px = p->py = p->pz = 0.0f;
    p->rx = p->ry = p->rz = 0.0f;
    t = task_create(0, 1, opening_update_fight_scene, g_opening_fight_scene_task_name);
    w = (SceneWork *)(t + 1);
    t->wait = 724;
    t->state = 2;
    t->param = s->cur;
    t->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    fade_start(0, 0);
    wind_clear();
}

void opening_update_fight_scene(void)
{
    Task *t;
    SceneWork *w;
    int mode;
    SceneState *s;
    int frame;
    int sel;
    Fighter *p;
    Fighter *o;
    float roll;
    Mtx *m;
    float f;
    int kind;
    float zoom;
    int k;

    s = &g_opening_state;
    t = g_task_current;
    w = g_task_current_work;
    mode = w->mode;
    frame = s->slot[w->sel].frame;
    sel = w->sel;
    p = &g_fighters[w->fighter];
    o = p->opponent;
    if (!frame) {
        p->px = p->py = p->pz = 0.0f;
        o->px = o->py = o->pz = 0.0f;
        p->rx = p->ry = p->rz = 0.0f;
        o->rx = o->ry = o->rz = 0.0f;
        wind_init_diagonal_reverse();
    }
    wind_update_steady();
    p->wind = o->wind = g_wind_vector;
    if (frame == 0) {
        camera_start_track(19);
        camera_play_track(o, TASK_FRAMES(t) + 1.0f);
        TASK_FRAMES(t) = 0;
    }
    zoom = 0.85f;
    roll = 16.0f;
    if (frame > 0 && frame < 272) {
        o->active = 1;
        S32(s, 0x9B0) = 1;
        opening_pose_fighter(o, 34, 6, TASK_FRAMES(t) + 1, 1);
        s->motion_1p_stopped = 0;
        p->active = 1;
        S32(s, 0x9B0) = 1;
        opening_pose_fighter(p, 35, 6, TASK_FRAMES(t) + 1, 1);
        s->motion_2p_stopped = 0;
        f = TASK_FRAMES(t) + 1;
        if (f > 268.5f)
            f = 290.0f;
        if (TASK_FRAMES(t) < 183) {
            camera_play_track(o, f);
        } else if (TASK_FRAMES(t) == 183) {
            m = (Mtx *)(p->pose_matrices + 0x100);
            kind = p->character;
            g_camera_state.target_x = m->m30;
            g_camera_state.target_y = m->m31 + 0.05f;
            g_camera_state.target_z = m->m32;
            if (kind != 17 && kind != 14 && kind != 8)
                g_camera_state.distance = zoom;
            else
                g_camera_state.distance = 0.9f;
            g_camera_state.roll = 0.0f;
            g_camera_state.yaw = 0.0f;
            g_camera_state.pitch = 0.0f;
        }
        if (0) /* SHC regalloc barrier */
            debug_print_stub(0, f);
        opening_draw_fight_stance_background(TASK_FRAMES(t));
    }
    if (frame == 271 || frame == 272) {
        camera_start_track(g_opening_fight_camera_tracks_a[o->character]);
        TASK_FRAMES(t) = 0;
        camera_play_track(o, TASK_FRAMES(t) + 1.0f);
        p->active = 0;
    }
    if (frame >= 272 && frame < 327) {
        {
            int u, v, n;
            if (0) /* SHC regalloc barrier */
                debug_print_stub(0, v);
            o->active = v = 1;
            p->active = 0;
            opening_pose_fighter(o, g_opening_fight_motions_a[o->character], 6, TASK_FRAMES(t) + 1, 1);
        }
        s->motion_1p_stopped = 0;
        camera_play_track(o, TASK_FRAMES(t) + 1.0f);
        opening_draw_fight_first_face_background(TASK_FRAMES(t));
    }
    if (frame == 327) {
        o->pz = -1000.0f;
        TASK_FRAMES(t) = 0;
        o->active = 0;
    }
    if (frame >= 328 && frame < 544) {
        {
            int u;
            unsigned int v, n;
            if (0) /* SHC regalloc barrier */
                debug_print_stub(0, u, v);
            p->active = 1;
            {
                o->active = 1;
            }
            opening_pose_fighter(p, g_opening_fight_motions_b[p->character], 6, 1 + TASK_FRAMES(t), 1);
        }
        s->motion_1p_stopped = 0;
        opening_pose_fighter(o, g_opening_fight_motions_b[o->character], 6, TASK_FRAMES(t) + 1, 1);
        s->motion_2p_stopped = 0;
        if (TASK_FRAMES(t) < 2) {
            m = (Mtx *)(o->pose_matrices + 0x4C0);
            g_camera_state.target_x = m->m30 + -0.0f;
            g_camera_state.target_y = m->m31 + 0.0f;
            g_camera_state.target_z = m->m32;
            g_camera_state.distance = 0.4f;
            g_camera_state.pitch = 0.0f;
            g_camera_state.yaw = 0.0f;
            g_camera_state.roll = 0.0f;
        }
        if (TASK_FRAMES(t) >= 18 && TASK_FRAMES(t) < 20) {
            m = (Mtx *)(o->pose_matrices + 0x80);
            g_camera_state.target_x = m->m30;
            g_camera_state.target_y = m->m31;
            g_camera_state.target_z = m->m32;
            g_camera_state.distance = zoom;
            g_camera_state.pitch = 0.0f;
            g_camera_state.yaw = 0.0f;
            g_camera_state.roll = 0.0f;
        }
        if (TASK_FRAMES(t) >= 34 && TASK_FRAMES(t) < 36) {
            m = (Mtx *)(o->pose_matrices + 0x100);
            kind = o->character;
            g_camera_state.target_x = m->m30 + 0.08f;
            g_camera_state.target_y = m->m31 + 0.1f;
            g_camera_state.target_z = m->m32;
            if (kind != 17 && kind != 14 && kind != 8)
                g_camera_state.distance = 0.72f;
            else
                g_camera_state.distance = 0.82f;
            switch (kind) {
            case 11:
            case 3:
            case 6:
            case 2:
            case 13:
                g_camera_state.pitch = -0.005f;
                break;
            default:
                g_camera_state.pitch = 0.02f;
                break;
            }
            g_camera_state.yaw = 0.0f;
            g_camera_state.roll = 0.0f;
        }
        if (TASK_FRAMES(t) >= 116 && TASK_FRAMES(t) < 220) {
            g_camera_state.target_x = 0.0f;
            g_camera_state.target_y = 1.55f;
            g_camera_state.target_z = 0.0f;
            g_camera_state.distance = 10.5f;
            g_camera_state.pitch = -0.01f;
            g_camera_state.yaw = 0.0f;
            g_camera_state.roll = 0.0f;
        }
        if (TASK_FRAMES(t) == 114)
            opening_set_fight_light_side(1);
        if (TASK_FRAMES(t) >= 114 && TASK_FRAMES(t) < 220) {
            o->px = -5.0f;
            o->py = 0.0f;
            o->pz = 0.0f;
            o->ry = 0.25f;
            p->px = 5.0f;
            p->py = 0.0f;
            p->pz = 0.0f;
            p->ry = -0.25f;
        }
        opening_draw_fight_faceoff_background(TASK_FRAMES(t));
    }
    if (frame == 544)
        opening_set_fight_light_side(0);
    if (frame == 543)
        camera_play_track(p, TASK_FRAMES(t) + 1.0f);
    if (frame == 544) {
        p->px = p->py = p->pz = 0.0f;
        o->px = o->py = o->pz = 0.0f;
        p->rx = p->ry = p->rz = 0.0f;
        o->rx = o->ry = o->rz = 0.0f;
        camera_start_track(21);
        TASK_FRAMES(t) = 0;
    }
    if (frame >= 544 && frame < 678) {
        if (TASK_FRAMES(t) <= 59)
            k = 2;
        else
            k = 6;
        if (0) /* SHC regalloc barrier */
            debug_print_stub(0, 1, 2, 3, 4, 5, 6);
        opening_pose_fighter(o, 40, k, TASK_FRAMES(t) + 1, 1);
        s->motion_1p_stopped = 0;
        if (TASK_FRAMES(t) < 100)
            opening_pose_fighter(p, 39, k, TASK_FRAMES(t) + 1, 1);
        s->motion_2p_stopped = 0;
        if (TASK_FRAMES(t) <= 29)
            camera_play_track(p, TASK_FRAMES(t) + 1.0f);
        if (TASK_FRAMES(t) >= 30 && TASK_FRAMES(t) <= 59)
            camera_play_track(o, TASK_FRAMES(t) + 1.0f);
        if (TASK_FRAMES(t) >= 60 && TASK_FRAMES(t) <= 99)
            camera_play_track(p, TASK_FRAMES(t) + 1.0f);
        if (TASK_FRAMES(t) >= 100)
            camera_play_track(o, TASK_FRAMES(t) + 1.0f);
        opening_draw_fight_charge_background(TASK_FRAMES(t));
    }
    if (frame == 544)
        task_create(0, 1, opening_spawn_smoke_1p_task, g_opening_smoke_1p_task_name);
    if (frame == 574)
        task_create(0, 1, opening_spawn_smoke_2p_task, g_opening_smoke_2p_task_name);
    if (frame == 678) {
        camera_start_track(g_opening_fight_camera_tracks_b[p->character]);
        camera_play_track(p, TASK_FRAMES(t) + 1.0f);
        TASK_FRAMES(t) = 0;
    }
    if (frame >= 679 && frame < 698) {
        if (0) /* SHC regalloc barrier */
            debug_print_stub(0);
        opening_pose_fighter(p, g_opening_fight_motions_c[p->character], 6, TASK_FRAMES(t) + 1, 1);
        s->motion_1p_stopped = 0;
        camera_play_track(p, TASK_FRAMES(t) + 1.0f);
        opening_draw_fight_attack_background_1p(TASK_FRAMES(t));
    }
    if (frame == 679)
        opening_start_vibration(12, -7, 50);
    if (frame == 697)
        camera_play_track(o, TASK_FRAMES(t) + 1.0f);
    if (frame == 698) {
        camera_start_track(g_opening_fight_camera_tracks_b[o->character]);
        TASK_FRAMES(t) = 0;
        camera_play_track(o, TASK_FRAMES(t) + 1.0f);
    }
    if (frame >= 698 && frame < 723) {
        opening_pose_fighter(o, g_opening_fight_motions_c[o->character], 6, TASK_FRAMES(t) + 1, 1);
        s->motion_1p_stopped = 0;
        camera_play_track(o, TASK_FRAMES(t) + 1.0f);
        opening_draw_fight_attack_background_2p(TASK_FRAMES(t));
    }
    if (frame == 698)
        opening_start_vibration(15, 7, 50);
    if (0) /* SHC regalloc barrier */
        debug_print_stub(0, roll);
    if (0) /* SHC regalloc barrier */
        t = 0;
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    t->frames++;
    s->slot[sel].frame++;
}

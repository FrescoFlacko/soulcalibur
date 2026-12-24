/* @unit 8c0cf120-8c0cfd00 -round=zero -speed */
/* Opening: the scene in which two fighters face each other and strike. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

/* The scene is cut by its own clock: each shot starts at one of these frames. */
#define SECOND_PART 272
#define THIRD_PART 327
#define FOURTH_PART 544
#define FIRST_STRIKE 678
#define SECOND_STRIKE 698
#define SCENE_END 723
#define SCENE_WAIT 724
#define BLEND_MODE 6
#define LIGHT_HALF 2048

typedef struct {
    short hue, saturation, value, level;
} LightKey;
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
extern int g_opening_fight_camera_tracks_a[], g_opening_fight_motions_a[],
    g_opening_fight_motions_b[], g_opening_fight_camera_tracks_b[], g_opening_fight_motions_c[];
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
    StageLightKeys keys;

    keys = g_opening_scene_fight->light;
    if (side == 1) {
        keys.key0_saturation += LIGHT_HALF;
        keys.key1_saturation += LIGHT_HALF;
        keys.key[0].hue = keys.key[0].saturation = keys.key[0].value = keys.key[0].level = 1;
        keys.key[1].hue = keys.key[1].saturation = keys.key[1].value = keys.key[1].level = 1;
        keys.key[2].hue = keys.key[2].saturation = keys.key[2].value = keys.key[2].level = 1;
    }
    stage_light_set(&keys);
    stage_light_update(g_stage_light_sets);
}

void opening_init_fight_scene(void)
{
    Task *task;
    SceneWork *w;
    Fighter *fighter;
    SceneState *s = &g_opening_state;

    opening_fight_camera_init();
    fighter = &g_fighters[SEL.fighter];
    fighter->px = fighter->py = fighter->pz = 0.0f;
    fighter->rx = fighter->ry = fighter->rz = 0.0f;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_fight_scene,
                       g_opening_fight_scene_task_name);
    w = (SceneWork *)(task + 1);
    task->wait = SCENE_WAIT;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    fade_start(SC_FADE_NONE, 0);
    wind_clear();
}

/* Runs the scene in which two fighters meet. frame counts from the start of the scene; TASK_FRAMES(t) is set back
 * to 0 for every shot, and the cameras and backgrounds follow it.
 *
 * 0 to 271 both stand ready, 272 to 326 the face of player 2, 328 to 543 the face-off with close-ups of hand,
 * chest and head and then the wide view, 544 to 677 they charge, 679 to 722 each strikes. */
void opening_update_fight_scene(void)
{
    Task *task;
    SceneWork *work;
    int mode;
    SceneState *state;
    int frame;
    int sel;
    Fighter *player;
    Fighter *rival;
    float roll;
    Mtx *bone;
    float track_frame;
    int kind;
    float zoom;
    int blend_mode;

    state = &g_opening_state;
    task = g_task_current;
    work = g_task_current_work;
    mode = work->mode;
    frame = state->slot[work->sel].frame;
    sel = work->sel;
    player = &g_fighters[work->fighter];
    rival = player->opponent;
    if (!frame) {
        player->px = player->py = player->pz = 0.0f;
        rival->px = rival->py = rival->pz = 0.0f;
        player->rx = player->ry = player->rz = 0.0f;
        rival->rx = rival->ry = rival->rz = 0.0f;
        wind_init_diagonal_reverse();
    }
    wind_update_steady();
    player->wind = rival->wind = g_wind_vector;
    if (frame == 0) {
        camera_start_track(19);
        camera_play_track(rival, TASK_FRAMES(task) + 1.0f);
        TASK_FRAMES(task) = 0;
    }
    zoom = 0.85f;
    roll = 16.0f;
    /* The stances. */
    if (frame > 0 && frame < SECOND_PART) {
        rival->active = 1;
        S32(state, 0x9B0) = 1;
        opening_pose_fighter(rival, 34, BLEND_MODE, TASK_FRAMES(task) + 1, 1);
        state->motion_1p_stopped = 0;
        player->active = 1;
        S32(state, 0x9B0) = 1;
        opening_pose_fighter(player, 35, BLEND_MODE, TASK_FRAMES(task) + 1, 1);
        state->motion_2p_stopped = 0;
        track_frame = TASK_FRAMES(task) + 1;
        if (track_frame > 268.5f)
            track_frame = 290.0f;
        if (TASK_FRAMES(task) < 183) {
            camera_play_track(rival, track_frame);
        } else if (TASK_FRAMES(task) == 183) {
            bone = (Mtx *)(player->pose_matrices + 0x100);
            kind = player->character;
            g_camera_state.target_x = bone->m30;
            g_camera_state.target_y = bone->m31 + 0.05f;
            g_camera_state.target_z = bone->m32;
            if (kind != SC_CHAR_NIGHTMARE && kind != SC_CHAR_LIZARDMAN && kind != SC_CHAR_ROCK)
                g_camera_state.distance = zoom;
            else
                g_camera_state.distance = 0.9f;
            g_camera_state.roll = 0.0f;
            g_camera_state.yaw = 0.0f;
            g_camera_state.pitch = 0.0f;
        }
        if (0) /* SHC regalloc barrier */
            debug_print_stub(0, track_frame);
        opening_draw_fight_stance_background(TASK_FRAMES(task));
    }
    /* The face of player 2. */
    if (frame == SECOND_PART - 1 || frame == SECOND_PART) {
        camera_start_track(g_opening_fight_camera_tracks_a[rival->character]);
        TASK_FRAMES(task) = 0;
        camera_play_track(rival, TASK_FRAMES(task) + 1.0f);
        player->active = 0;
    }
    if (frame >= SECOND_PART && frame < THIRD_PART) {
        {
            int u, v, unused_frame;
            if (0) /* SHC regalloc barrier */
                debug_print_stub(0, v);
            rival->active = v = 1;
            player->active = 0;
            opening_pose_fighter(rival, g_opening_fight_motions_a[rival->character], BLEND_MODE,
                                 TASK_FRAMES(task) + 1, 1);
        }
        state->motion_1p_stopped = 0;
        camera_play_track(rival, TASK_FRAMES(task) + 1.0f);
        opening_draw_fight_first_face_background(TASK_FRAMES(task));
    }
    if (frame == THIRD_PART) {
        rival->pz = -1000.0f;
        TASK_FRAMES(task) = 0;
        rival->active = 0;
    }
    /* The face-off. */
    if (frame >= THIRD_PART + 1 && frame < FOURTH_PART) {
        {
            int u;
            unsigned int v, unused_frame;
            if (0) /* SHC regalloc barrier */
                debug_print_stub(0, u, v);
            player->active = 1;
            {
                rival->active = 1;
            }
            opening_pose_fighter(player, g_opening_fight_motions_b[player->character], BLEND_MODE,
                                 1 + TASK_FRAMES(task), 1);
        }
        state->motion_1p_stopped = 0;
        opening_pose_fighter(rival, g_opening_fight_motions_b[rival->character], BLEND_MODE,
                             TASK_FRAMES(task) + 1, 1);
        state->motion_2p_stopped = 0;
        if (TASK_FRAMES(task) < 2) {
            bone = (Mtx *)(rival->pose_matrices + 0x4C0);
            g_camera_state.target_x = bone->m30 + -0.0f;
            g_camera_state.target_y = bone->m31 + 0.0f;
            g_camera_state.target_z = bone->m32;
            g_camera_state.distance = 0.4f;
            g_camera_state.pitch = 0.0f;
            g_camera_state.yaw = 0.0f;
            g_camera_state.roll = 0.0f;
        }
        if (TASK_FRAMES(task) >= 18 && TASK_FRAMES(task) < 20) {
            bone = (Mtx *)(rival->pose_matrices + 0x80);
            g_camera_state.target_x = bone->m30;
            g_camera_state.target_y = bone->m31;
            g_camera_state.target_z = bone->m32;
            g_camera_state.distance = zoom;
            g_camera_state.pitch = 0.0f;
            g_camera_state.yaw = 0.0f;
            g_camera_state.roll = 0.0f;
        }
        if (TASK_FRAMES(task) >= 34 && TASK_FRAMES(task) < 36) {
            bone = (Mtx *)(rival->pose_matrices + 0x100);
            kind = rival->character;
            g_camera_state.target_x = bone->m30 + 0.08f;
            g_camera_state.target_y = bone->m31 + 0.1f;
            g_camera_state.target_z = bone->m32;
            if (kind != SC_CHAR_NIGHTMARE && kind != SC_CHAR_LIZARDMAN && kind != SC_CHAR_ROCK)
                g_camera_state.distance = 0.72f;
            else
                g_camera_state.distance = 0.82f;
            switch (kind) {
            case SC_CHAR_IVY:
            case SC_CHAR_TAKI:
            case SC_CHAR_SOPHITIA:
            case SC_CHAR_SEUNG_MINA:
            case SC_CHAR_XIANGHUA:
                g_camera_state.pitch = -0.005f;
                break;
            default:
                g_camera_state.pitch = 0.02f;
                break;
            }
            g_camera_state.yaw = 0.0f;
            g_camera_state.roll = 0.0f;
        }
        if (TASK_FRAMES(task) >= 116 && TASK_FRAMES(task) < 220) {
            g_camera_state.target_x = 0.0f;
            g_camera_state.target_y = 1.55f;
            g_camera_state.target_z = 0.0f;
            g_camera_state.distance = 10.5f;
            g_camera_state.pitch = -0.01f;
            g_camera_state.yaw = 0.0f;
            g_camera_state.roll = 0.0f;
        }
        if (TASK_FRAMES(task) == 114)
            opening_set_fight_light_side(1);
        /* The wide view: they stand ten metres apart. */
        if (TASK_FRAMES(task) >= 114 && TASK_FRAMES(task) < 220) {
            rival->px = -5.0f;
            rival->py = 0.0f;
            rival->pz = 0.0f;
            rival->ry = 0.25f;
            player->px = 5.0f;
            player->py = 0.0f;
            player->pz = 0.0f;
            player->ry = -0.25f;
        }
        opening_draw_fight_faceoff_background(TASK_FRAMES(task));
    }
    if (frame == FOURTH_PART)
        opening_set_fight_light_side(0);
    if (frame == FOURTH_PART - 1)
        camera_play_track(player, TASK_FRAMES(task) + 1.0f);
    if (frame == FOURTH_PART) {
        player->px = player->py = player->pz = 0.0f;
        rival->px = rival->py = rival->pz = 0.0f;
        player->rx = player->ry = player->rz = 0.0f;
        rival->rx = rival->ry = rival->rz = 0.0f;
        camera_start_track(21);
        TASK_FRAMES(task) = 0;
    }
    /* The charge, with a camera change every 30 to 40 frames. */
    if (frame >= FOURTH_PART && frame < FIRST_STRIKE) {
        if (TASK_FRAMES(task) <= 59)
            blend_mode = 2;
        else
            blend_mode = BLEND_MODE;
        if (0) /* SHC regalloc barrier */
            debug_print_stub(0, 1, 2, 3, 4, 5, 6);
        opening_pose_fighter(rival, 40, blend_mode, TASK_FRAMES(task) + 1, 1);
        state->motion_1p_stopped = 0;
        if (TASK_FRAMES(task) < 100)
            opening_pose_fighter(player, 39, blend_mode, TASK_FRAMES(task) + 1, 1);
        state->motion_2p_stopped = 0;
        if (TASK_FRAMES(task) <= 29)
            camera_play_track(player, TASK_FRAMES(task) + 1.0f);
        if (TASK_FRAMES(task) >= 30 && TASK_FRAMES(task) <= 59)
            camera_play_track(rival, TASK_FRAMES(task) + 1.0f);
        if (TASK_FRAMES(task) >= 60 && TASK_FRAMES(task) <= 99)
            camera_play_track(player, TASK_FRAMES(task) + 1.0f);
        if (TASK_FRAMES(task) >= 100)
            camera_play_track(rival, TASK_FRAMES(task) + 1.0f);
        opening_draw_fight_charge_background(TASK_FRAMES(task));
    }
    if (frame == FOURTH_PART)
        task_create(SC_TASK_KIND_NO_DRAW, 1, opening_spawn_smoke_1p_task,
                    g_opening_smoke_1p_task_name);
    if (frame == 574)
        task_create(SC_TASK_KIND_NO_DRAW, 1, opening_spawn_smoke_2p_task,
                    g_opening_smoke_2p_task_name);
    if (frame == FIRST_STRIKE) {
        camera_start_track(g_opening_fight_camera_tracks_b[player->character]);
        camera_play_track(player, TASK_FRAMES(task) + 1.0f);
        TASK_FRAMES(task) = 0;
    }
    /* The attack of player 1. */
    if (frame >= FIRST_STRIKE + 1 && frame < SECOND_STRIKE) {
        if (0) /* SHC regalloc barrier */
            debug_print_stub(0);
        opening_pose_fighter(player, g_opening_fight_motions_c[player->character], BLEND_MODE,
                             TASK_FRAMES(task) + 1, 1);
        state->motion_1p_stopped = 0;
        camera_play_track(player, TASK_FRAMES(task) + 1.0f);
        opening_draw_fight_attack_background_1p(TASK_FRAMES(task));
    }
    if (frame == FIRST_STRIKE + 1)
        opening_start_vibration(12, -7, 50);
    if (frame == SECOND_STRIKE - 1)
        camera_play_track(rival, TASK_FRAMES(task) + 1.0f);
    if (frame == SECOND_STRIKE) {
        camera_start_track(g_opening_fight_camera_tracks_b[rival->character]);
        TASK_FRAMES(task) = 0;
        camera_play_track(rival, TASK_FRAMES(task) + 1.0f);
    }
    /* The attack of player 2. */
    if (frame >= SECOND_STRIKE && frame < SCENE_END) {
        opening_pose_fighter(rival, g_opening_fight_motions_c[rival->character], BLEND_MODE,
                             TASK_FRAMES(task) + 1, 1);
        state->motion_1p_stopped = 0;
        camera_play_track(rival, TASK_FRAMES(task) + 1.0f);
        opening_draw_fight_attack_background_2p(TASK_FRAMES(task));
    }
    if (frame == SECOND_STRIKE)
        opening_start_vibration(15, 7, 50);
    if (0) /* SHC regalloc barrier */
        debug_print_stub(0, roll);
    if (0) /* SHC regalloc barrier */
        task = 0;
    if (task->param != state->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (state->stop_requested) {
        state->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    task->frames++;
    state->slot[sel].frame++;
}

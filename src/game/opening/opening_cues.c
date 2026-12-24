/* @unit 8c0d81c0-8c0d9420 -round=zero -speed */
/* Opening: the cues that start scenes, motions, backgrounds and models at set frames. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

/* The name logo zooms in, stands and fades out. */
#define LOGO_ZOOM_START 200
#define LOGO_FADE_START 330
#define LOGO_HIDDEN 460
#define LOGO_END 476
#define LOGO_ALPHA_MAX 254
#define GROUND_WAIT 200
#define RECT_ALPHA_MAX 128

#define SETUP_BODY 0 /* g_opening_state.setup_phase: one part of a fighter per call */
#define SETUP_BODY_TEXTURES 1
#define SETUP_WEAPON 2

extern int motion_relocate_pack(char *p);
extern int input_stop_all_vibration(void);
extern char g_opening_init_motion_msg[];
extern char g_opening_motion_1p_task_name[];
extern char g_opening_motion_2p_task_name[];
extern char g_opening_scene_start_debug_fmt[];
extern void opening_cue_init_motion(void);
extern void opening_reset_scene_fighter(Fighter *p);
extern void opening_cue_start_motion_1p(void);
extern void opening_cue_start_motion_2p(void);
extern void opening_update_motion_1p_task(void);
extern void opening_update_motion_2p_task(void);
typedef struct {
    char pad_00[0x40];
} TexSurface;
typedef struct {
    char pad_0000[0x22C];
    int unk_022C;
    char pad_0230[4];
    float unk_0234;
    char pad_0238[0x45DC - 0x238];
} FighterFace;
typedef struct {
    float x, y;
    float w, h;
    float z;
} PanelBox;
typedef struct {
    unsigned char b, g, r, a;
} Argb;
extern void demo_backdrop_update(void);
extern void demo_ripple_sheet_update(void);
extern char g_opening_cue_ground_backdrop_task_name[];
extern char g_opening_cue_ground_task_name[];
extern char g_opening_auto_sort_task_name[];
extern void opening_enable_auto_sort_task(void);
extern void opening_cue_finish(void);
extern void opening_cue_start_ground_background(void);
extern void opening_cue_start_ground(void);
extern void opening_start_sort_on_task(void);
extern void midi_play_event(int n);
extern void title_draw_logo_sprite(float x, float y, float w, int color, int mode, float h);
extern void kmSetAutoSortMode(int n);
extern void opening_update_name_logo_task(void);
extern void opening_draw_black_background(float x, float y);
extern int g_system_face_detail;
extern char *archive_get_entry(char *p, int n);
extern char *model_unpack_weapon(int a, int b, char *c, char *d, int e);
extern char *model_unpack_body(int a, char *b, char *c, int d);
extern void cloth_setup_weapon_links(Fighter *p, char *a);
extern void noop_stub_weapon_loaded(Fighter *p);
extern void cloth_setup_body_links(Fighter *p, char *a);
extern void pose_init_bone_offsets(Fighter *p);
extern int fighter_get_profile(Fighter *p);
extern void fighter_setup_look_limits(Fighter *p, int a);
extern void model_set_look_target(int a, int b, int c);
extern int sprintf(char *buf, char *fmt, ...);
extern void model_unpack_shadow(int side, char *a, char *b);
extern void face_load(Fighter *p, char *a);
extern void model_set_tint_yuv(int side, float r, float g, float b);
extern void kmLoadTexture(TexSurface *s, char *p, int a, int b);
extern int g_opening_scene_costumes[];
extern TexSurface g_fighter_body_textures[];
extern FighterFace g_fighter_models[];
extern char g_opening_scene_number_debug_fmt[];
extern char g_opening_init_human_debug_fmt[];
extern char g_opening_human_file_check_fmt[];
extern char g_opening_human_load_error_msg[];
extern char g_opening_check_name_debug_fmt[];
extern char g_opening_load_name_debug_fmt[];
extern char g_opening_human_work_debug_fmt[];
extern void opening_setup_human_task(void);
extern int opening_setup_human_step(int side);
extern char g_opening_weapon_1p_free_msg[];
extern char g_opening_weapon_2p_free_msg[];
extern char g_opening_weapon_no_free_area_msg[];
extern void opening_setup_weapon_task(void);
extern void opening_create_weapon_model(int side);
extern char g_opening_select_1p_side_debug_fmt[];
extern char g_opening_select_2p_side_debug_fmt[];
extern void opening_cue_start_motion(void);
extern int motion_get_frame_count(char *p, char *a);
extern void pose_evaluate_blend(char *a, char *b, char *c, char *d, float e, float f, float g,
                                float h, Fighter *p, int n);
extern void weapon_update_form(Fighter *p);
extern void weapon_set_visible_parts(Fighter *p, int n);
extern void face_update(Fighter *p);
extern int g_system_active_fighters;
extern PanelBox g_opening_gradient_box;
extern unsigned int g_opening_gradient_colors[4];
extern void render_gradient_box();
extern void debug_print_stub(char *fmt, ...);
extern void opening_draw_tinted_rect(float x, float y, float z, float w, float h,
                                     unsigned int alpha);

void opening_cue_init_motion(void)
{
    SceneState *scene = &g_opening_state;
    int log_enabled = 0;

    motion_relocate_pack(scene->motion_pack);
    if (log_enabled)
        debug_log_stub(g_opening_init_motion_msg);
}

void opening_reset_scene_fighter(Fighter *fighter)
{
    fighter->tumble_matrix = 0;
    fighter->limb_goal_weight_a = 0.0f;
    fighter->limb_goal_weight_b = 0.0f;
    fighter->foot_pin_weight_a = 0.0f;
    fighter->foot_pin_weight_b = 0.0f;
    fighter->control_type = SC_CONTROL_CPU;
    fighter->moveset = fighter->character;
    fighter->file_character = fighter->character;
    fighter->on_right_side = 0;
    if (fighter->character == SC_CHAR_EDGE_MASTER)
        fighter->style = 1;
    else
        fighter->style = fighter->character;
    fighter->body_parts_character = fighter->character;
    fighter->unk_5DA0 = 0;
    fighter->unk_5DA4 = 1;
    fighter->opponent_side = 1 - fighter->side;
    fighter->active = 0;
    fighter->body_parts_kind = g_character_body_parts_kind[fighter->body_parts_character];
    fighter->opponent = &g_fighters[fighter->opponent_side];
    if (fighter->side == 0)
        fighter->hud_text_x = 140.0f;
    else
        fighter->hud_text_x = 500.0f;
    fighter->frame = 0.0f;
}

void opening_cue_start_motion_1p(void)
{
    SceneState *scene = &g_opening_state;

    task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_motion_1p_task,
                g_opening_motion_1p_task_name);
    scene->motion_1p_stopped = 0;
    scene->slot[scene->cur].frame = scene->frame;
}

void opening_cue_start_motion_2p(void)
{
    SceneState *scene = &g_opening_state;

    task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_motion_2p_task,
                g_opening_motion_2p_task_name);
    scene->motion_2p_stopped = 0;
    scene->slot[scene->cur].frame_2p = scene->frame;
}

void opening_cue_start_scene(void)
{
    SceneState *scene = &g_opening_state;
    Task *task;
    int log_enabled = 0;

    scene->unk_032C = 0;
    scene->cue_index[g_opening_scene_order[scene->cur]] = 0;
    task = scene->scene_task;
    task->param = 0;
    scene->frame = 0;
    scene->scene_side = scene->setup_side;
    scene->slot[scene->next_slot].fighter_count = 0;
    if (log_enabled)
        debug_log_stub(g_opening_scene_start_debug_fmt, scene->cur);
}

void opening_cue_next_scene(void)
{
    SceneState *scene = &g_opening_state;
    int *texture_count;
    int result;

    scene->unk_032C = 0;
    scene->frame = 0;
    scene->cue_index[g_opening_scene_order[scene->cur]] = 0;
    scene->cur++;
    scene->next_slot++;
    scene->setup_current_slot = 0;
    scene->motion_1p_stopped = 1;
    scene->motion_2p_stopped = 1;
    scene->side_in_use[0].in_use = 0;
    scene->side_in_use[1].in_use = 0;
    scene->weapon_in_use[0].in_use = 0;
    scene->weapon_in_use[1].in_use = 0;
    scene->unk_0770 = 0;
    scene->work_top = scene->work_base;
    for (texture_count = scene->texture_counts; texture_count < scene->texture_counts + 16;) {
        *texture_count = 0;
        texture_count++;
        *texture_count = 0;
        texture_count++;
    }
    scene->texture_total = 0;
    result = input_stop_all_vibration();
}

void opening_cue_finish(void)
{
    Task *task;
    SceneState *scene;

    /* debug print, compiled out */
    /* debug print, compiled out */
    if (0)
        debug_print_stub(0, 1, 2); /* SHC regalloc barrier */
    task = g_task_current;
    scene = &g_opening_state;
    scene->motion_1p_stopped = 1;
    scene->motion_2p_stopped = 1;
    scene->side_in_use[0].in_use = 0;
    scene->side_in_use[1].in_use = 0;
    scene->weapon_in_use[0].in_use = 0;
    scene->weapon_in_use[1].in_use = 0;
    scene->unk_0778 = 1;
    task_destroy(task, SC_TASK_END);
}

void opening_cue_start_ground_background(void)
{
    Task *task = task_create(SC_TASK_KIND_NO_DRAW, 1, demo_backdrop_update,
                             g_opening_cue_ground_backdrop_task_name);

    task->wait = GROUND_WAIT;
    task->state = SC_TASK_WAITS;
}

void opening_cue_start_ground(void)
{
    Task *task = task_create(SC_TASK_KIND_NO_DRAW, 1, demo_ripple_sheet_update,
                             g_opening_cue_ground_task_name);

    task->frames = 0;
    task->wait = GROUND_WAIT;
    task->state = SC_TASK_WAITS;
}

void opening_start_sort_on_task(void)
{
    Task *task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_enable_auto_sort_task,
                             g_opening_auto_sort_task_name);

    task->wait = 3;
    task->state = SC_TASK_WAITS;
}

void opening_enable_auto_sort_task(void)
{
    Task *task;

    if (0)
        debug_print_stub(0, 1); /* SHC regalloc barrier */
    task = g_task_current;
    kmSetAutoSortMode(1);
    task_destroy(task, SC_TASK_END);
}

/* Draws the logo with the name of the game. It stands still, then grows faster and faster until it has gone past
 * the viewer; a white copy behind it fades meanwhile. The scene ends at frame 476. */
void opening_update_name_logo_task(void)
{
    SceneState *state;
    Task *task;
    int frame;
    Vec4 v;
    Argb gray;
    Argb white;
    Argb *logo_color;
    Argb *shade_color;
    unsigned int fade;
    int k;
    int unused_color1, unused_color2;

    task = g_task_current;
    state = &g_opening_state;
    frame = task->frames;
    if (frame == LOGO_END) {
        g_task_current = task->parent;
        opening_start_sort_on_task();
        if (0)
            debug_print_stub(0, state); /* SHC regalloc barrier */
        g_task_current = task;
        task_destroy(task, SC_TASK_END);
    } else {
        if (0)
            debug_print_stub(0, frame); /* SHC regalloc barrier */
        fade = 254.0f + (LOGO_FADE_START - frame) * 1.9f;
        if (fade <= 1)
            fade = 1;
        if (fade >= 253)
            fade = 253;
        shade_color = &gray;
        shade_color->a = fade;
        shade_color->r = shade_color->g = shade_color->b = 232;
        logo_color = &white;
        k = logo_color->a = LOGO_ALPHA_MAX;
        k -= fade;
        logo_color->r = logo_color->g = logo_color->b = k;
        if (frame == 0)
            midi_play_event(0);
        if (frame > LOGO_ZOOM_START && frame < LOGO_FADE_START) {
            state->logo_zoom_step = 0.002f;
            state->logo_zoom += state->logo_zoom_step;
        }
        if (frame >= LOGO_FADE_START) {
            state->logo_zoom_step += 0.0002f;
            state->logo_zoom_speed += state->logo_zoom_step;
            state->logo_zoom += state->logo_zoom_speed;
        }
        if (frame < LOGO_ZOOM_START)
            state->logo_zoom = 1.0f;
        if (state->logo_zoom < 1.0f)
            state->logo_zoom = 1.0f;
        if (frame < LOGO_HIDDEN) {
            title_draw_logo_sprite(320.0f + 3.2f * state->logo_zoom, SC_SCREEN_CENTER_Y, 1000.0f,
                                   *(int *)logo_color, 0x8000007, state->logo_zoom);
            title_draw_logo_sprite(320.0f + 3.2f * state->logo_zoom, SC_SCREEN_CENTER_Y, 1010.0f,
                                   *(int *)shade_color, 0, state->logo_zoom);
            if (0)
                debug_log_stub(0, 1, 2); /* SHC regalloc barrier */
            opening_draw_black_background(0.0f, 0.0f);
        }
        task->frames++;
    }

    if (0)
        debug_log_stub(0, 1); /* SHC regalloc barrier */
}

void opening_update_motion_1p_task(void)
{
    SceneState *scene;
    SceneDef *scene_def;
    Task *task;
    char *motion;
    int draw_mode;
    int frame;
    Fighter *fighter;

    task = g_task_current;
    scene_def =
        &g_opening_scene_table[g_opening_scene_def_ids[g_opening_scene_order[g_opening_state.cur]]];
    motion = scene_def->motion_id;
    draw_mode = scene_def->draw_mode;
    frame = g_opening_state.slot[g_opening_state.cur].frame;
    if (draw_mode & 8)
        g_system_face_detail = 1;
    fighter = &g_fighters[0];
    if (g_opening_state.motion_1p_stopped == 1)
        task_destroy(task, SC_TASK_END);
    opening_pose_fighter(fighter, motion, draw_mode, frame, 0);
    g_opening_state.slot[g_opening_state.cur].frame++;
}

void opening_update_motion_2p_task(void)
{
    SceneState *scene;
    SceneDef *scene_def;
    Task *task;
    char *motion;
    int draw_mode;
    int frame;
    Fighter *fighter;

    task = g_task_current;
    scene_def =
        &g_opening_scene_table[g_opening_scene_def_ids[g_opening_scene_order[g_opening_state.cur]]];
    motion = scene_def->motion_id;
    draw_mode = scene_def->draw_mode;
    frame = g_opening_state.slot[g_opening_state.cur].frame_2p;
    if (draw_mode & 8)
        g_system_face_detail = 1;
    fighter = &g_fighters[1];
    if (g_opening_state.motion_2p_stopped == 1)
        task_destroy(task, SC_TASK_END);
    opening_pose_fighter(fighter, motion, draw_mode, frame, 0);
    g_opening_state.slot[g_opening_state.cur].frame_2p++;
}

void opening_setup_human_task(void)
{
    register SceneState *scene;
    register int sel;
    Task *task;
    int log_enabled;

    scene = &g_opening_state;
    task = g_task_current;
    log_enabled = 0;
    if (scene->setup_current_slot)
        sel = scene->cur;
    else
        sel = scene->next_slot;
    if (log_enabled)
        debug_log_stub(g_opening_init_human_debug_fmt, sel, scene->setup_side, scene->setup_step);
    if (scene->side_in_use[0].in_use == 0) {
        if (opening_setup_human_step(0) == 0) {
            scene->side_in_use[0].in_use = 1;
            task_destroy(task, SC_TASK_END);
            scene->setup_current_slot = 0;
        }
    } else if (scene->side_in_use[1].in_use == 0) {
        scene->unk_090C = 1;
        opening_setup_human_step(1);
        if (opening_setup_human_step(1) == 0) {
            scene->side_in_use[1].in_use = 1;
            task_destroy(task, SC_TASK_END);
            scene->setup_current_slot = 0;
        }
    }
}

/* Sets up one fighter of the current or the next scene, a step per frame so that the movie goes on: the texture
 * and model of the body, then the weapon, then everything else. Returns 0 when it is done, 1 while there is more
 * to do. */
int opening_setup_human_step(int side)
{
    int step;
    int sel;
    SceneDef *scene;
    SceneArc *files;
    char *result;
    char *img;
    char *body_file;
    int current;
    char *face_buffer;
    int log_enabled;
    char buffer[4];
    Vec3 v;
    Fighter *fighter;

    step = g_opening_state.setup_step;
    if (g_opening_state.setup_current_slot)
        sel = g_opening_state.cur;
    else
        sel = g_opening_state.next_slot;
    log_enabled = 0;
    scene = &g_opening_scene_table[g_opening_scene_def_ids[g_opening_scene_order[sel]]];
    g_opening_state.setup_side = side;
    fighter = &g_fighters[side];
    {
        SceneState *state = &g_opening_state;
        files = &state->human_files;
    }
    /* Find the files of the character in the archive. */
    if (0) {
        step = scene->character;
    } /* SHC regalloc barrier */
    files->body_data = archive_get_entry(files->archive, 0);
    if (0)
        debug_log_stub(0, 1, 2); /* SHC regalloc barrier */
    files->face_data = archive_get_entry(files->archive, 2);
    files->weapon_data = archive_get_entry(files->archive, 4);
    files->shadow_data = archive_get_entry(files->archive, 1);
    /* Check that the right character was loaded: the archive holds its name. */
    if (sel > 1) {
        int bad = 0;
        SceneArc *arc = &g_opening_state.human_files;
        char *name;
        char *loaded;
        char *wanted;
        int count;
        int i;

        sprintf(buffer, g_opening_human_file_check_fmt, g_opening_scene_costumes[sel],
                scene->character);
        name = archive_get_entry(arc->archive, scene->character != SC_CHAR_INFERNO ? 5 : 6);
        count = 3;
        i = 0;
        wanted = buffer;
        loaded = name;
        for (; i < count; i++, wanted++, loaded++) {
            if (*loaded != *wanted)
                bad = 1;
        }
        if (0) {
            *wanted = *loaded;
            *loaded = i;
        } /* SHC regalloc barrier */
        archive_get_entry(arc->archive, 5);
        if (0) {
            name = archive_get_entry(arc->archive, 5);
            *name = 1;
        } /* SHC regalloc barrier */
        if (bad) {

            debug_print_stub(g_opening_human_load_error_msg);
            debug_print_stub(g_opening_scene_number_debug_fmt, sel);
            debug_print_stub(g_opening_check_name_debug_fmt, buffer);
            debug_print_stub(g_opening_load_name_debug_fmt, name);
            g_opening_state.load_error = 1;
            return;
        }
    }
    body_file = g_opening_state.human_files.body_data;
    img = g_opening_state.body_buffers[side];

    /* One phase per call; phase 1 goes on below only the first time. */
    switch (g_opening_state.setup_phase) {
    case SETUP_BODY:
        result = model_unpack_body(side, img, body_file, 1);
        g_opening_state.setup_phase = SETUP_BODY_TEXTURES;
        break;
    case SETUP_BODY_TEXTURES:
        if (g_opening_scene_order[g_opening_state.next_slot] == 8 &&
            g_opening_state.setup_current_slot != 1) {
            SceneCam *cam;
            int side_index;
            char *archive;
            cam = g_opening_state.cam;
            archive = g_opening_state.archive;
            side_index = fighter->side;
            if (1)
                body_file = archive_get_entry(archive, 0);
            cam->image_data = ((struct SceneVec {
                                  char h[32];
                                  char pad[4];
                              } *)body_file)
                                  ->pad;
            kmLoadTexture(&g_fighter_body_textures[side_index], cam->image_data, 0, 0);
            g_fighter_models[side_index].unk_0234 = 0.0f;
            g_fighter_models[side_index].unk_022C = 45;
            g_opening_state.setup_phase = SETUP_WEAPON;
            return 1;
        }
        model_unpack_body(side, img, body_file, 2);
        g_opening_state.setup_phase = SETUP_WEAPON;
        return 1;
    case SETUP_WEAPON: {
        SceneState *opening = &g_opening_state;
        char *weapon_data = opening->human_files.weapon_data;
        char *image_buffer = opening->image_buffers[side];

        fighter->weapon_data = image_buffer;

        result = model_unpack_weapon(side, -1, fighter->weapon_data, weapon_data, 0);
        cloth_setup_weapon_links(fighter, result);
        noop_stub_weapon_loaded(fighter);
        opening->setup_step++;
        opening->setup_phase = SETUP_BODY;
        return 0;
        break;
    }
    }
    if (g_opening_state.setup_current_slot)
        current = g_opening_state.cur;
    else
        current = g_opening_state.next_slot;
    /* Put the fighter into the scene. */
    g_opening_state.scene_sides[current] = side;
    if (!g_opening_state.slot[current].fighter_count) {
        g_opening_state.slot[current].fighter = side;
        g_opening_state.slot[current].fighter_count++;
    } else {
        g_opening_state.slot[current].second_fighter = side;
        g_opening_state.slot[current].fighter_count++;
    }
    if (!g_opening_state.setup_current_slot) {
        fighter->character = scene->character;
        fighter->costume = g_opening_scene_costumes[sel];
    } else {
        fighter->character = scene->character;
        fighter->costume = g_opening_scene_costumes[sel];
    }
    /* Reset the fighter and connect cloth, shadow, face and looks. */
    fighter->side = side;

    fighter->input_enabled = 0;
    fighter->skip_cancel_rules = 1;
    fighter->ground_height = 0.0f;
    opening_reset_scene_fighter(fighter);
    if (log_enabled)
        debug_log_stub(g_opening_human_work_debug_fmt, img, body_file, step, side, result);
    cloth_setup_body_links(fighter, result);
    if (0)
        step = 0; /* SHC regalloc barrier */
    pose_init_bone_offsets(fighter);
    files = &g_opening_state.human_files;
    face_buffer = g_opening_state.face_buffers[fighter->side];
    if (fighter->character != SC_CHAR_INFERNO)
        model_unpack_shadow(fighter->side, face_buffer, files->shadow_data);
    face_load(fighter, g_opening_state.human_files.face_data);
    fighter->profile = fighter_get_profile(fighter);
    fighter_setup_look_limits(fighter, fighter->profile);
    v.x = v.y = v.z = 0.0f;
    model_set_look_target(0, 0, 0);
    model_set_look_target(1, 0, 0);
    model_set_tint_yuv(fighter->side, SC_COLOR_MAX_F, SC_COLOR_MAX_F, SC_COLOR_MAX_F);
    weapon_reset_form(fighter);
    fighter->active = 0;
    return 1;
}

void opening_setup_weapon_task(void)
{
    SceneState *scene = &g_opening_state;
    Task *task = g_task_current;
    int log_enabled = 0;

    if (scene->weapon_in_use[0].in_use == 0) {
        scene->weapon_in_use[0].in_use = 1;
        opening_create_weapon_model(0);
        task_destroy(task, SC_TASK_END);
        if (log_enabled)
            debug_log_stub(g_opening_weapon_1p_free_msg);
    } else if (scene->weapon_in_use[1].in_use == 0) {
        scene->weapon_in_use[1].in_use = 1;
        opening_create_weapon_model(1);
        task_destroy(task, SC_TASK_END);
        if (log_enabled)
            debug_log_stub(g_opening_weapon_2p_free_msg);
    } else {
        if (log_enabled)
            debug_log_stub(g_opening_weapon_no_free_area_msg);
    }
}

void opening_create_weapon_model(int side)
{
    SceneState *scene;
    SceneMotion *scene_motion;
    char *weapon_data;
    char *img;
    char *model;
    Fighter *fighter;

    scene = &g_opening_state;
    scene_motion = &scene->weapon_motions[scene->weapon_index];
    weapon_data = scene_motion->weapon_data;
    img = scene->image_buffers[side];
    fighter = &g_fighters[side];
    fighter->weapon_data = img;
    if (0)
        debug_log_stub(0); /* SHC regalloc barrier */
    model = (void *)model_unpack_weapon(side, -1, fighter->weapon_data, weapon_data, 0);

    cloth_setup_weapon_links(fighter, (char *)model);
    if (0)
        debug_log_stub(0, 1); /* SHC regalloc barrier */
    noop_stub_weapon_loaded(fighter);
}

void opening_cue_start_motion(void)
{
    SceneState *scene = &g_opening_state;
    int log_enabled = 0;

    if (scene->scene_sides[scene->cur] == 0) {
        scene->side_in_use[0].in_use = 1;
        scene->weapon_in_use[0].in_use = 1;
        opening_cue_start_motion_1p();
        if (log_enabled)
            debug_log_stub(g_opening_select_1p_side_debug_fmt, scene->cur);
    } else {
        scene->side_in_use[1].in_use = 1;
        scene->weapon_in_use[1].in_use = 1;
        opening_cue_start_motion_2p();
        if (log_enabled)
            debug_log_stub(g_opening_select_2p_side_debug_fmt, scene->cur);
    }
}

int opening_claim_scene_side(int sel)
{
    SceneState *scene = &g_opening_state;

    if (scene->scene_sides[sel] == 0) {
        scene->side_in_use[0].in_use = 1;
        scene->weapon_in_use[0].in_use = 1;
        return 0;
    }
    scene->side_in_use[1].in_use = 1;
    scene->weapon_in_use[1].in_use = 1;
    return 1;
}

void opening_pose_fighter_1p(int sel, int frame, int blend)
{
    SceneDef *scene_def =
        &g_opening_scene_table[g_opening_scene_def_ids[g_opening_scene_order[sel]]];
    char *motion = scene_def->motion_id;
    register int draw_mode = scene_def->draw_mode;
    Fighter *fighter = &g_fighters[0];

    opening_pose_fighter(fighter, motion, draw_mode, frame, blend);
}

void opening_pose_fighter_2p(int sel, int frame, int blend)
{
    SceneDef *scene_def =
        &g_opening_scene_table[g_opening_scene_def_ids[g_opening_scene_order[sel]]];
    char *motion = scene_def->motion_id;
    register int draw_mode = scene_def->draw_mode;
    Fighter *fighter = &g_fighters[1];

    opening_pose_fighter(fighter, motion, draw_mode, frame, blend);
}

void opening_pose_fighter(Fighter *fighter, char *motion, int draw_mode, int frame, int blend)
{
    SceneState *scene;
    float big;
    float step;
    char *other_motion;
    char *other_pack;
    float time;

    scene = &g_opening_state;
    fighter->look_mode = 0;
    fighter->last_look_mode = 0;
    if (frame <= 0)
        frame = 1;
    fighter->frame = frame;
    big = 1500.0f;
    step = 24.0f;
    if (0)
        debug_print_stub(0, 1, 2, 3); /* SHC regalloc barrier */
    fighter->motion_id = motion;
    fighter->motion_pack = scene->motion_pack;
    fighter->end_frame = motion_get_frame_count(fighter->motion_pack, fighter->motion_id);
    if (blend == 0) {
        while (fighter->frame > fighter->end_frame)
            fighter->frame -= fighter->end_frame;
    }
    if (0)
        debug_print_stub(0, step, big); /* SHC regalloc barrier */
    fighter->pose_blend_source = 0;
    fighter->pose_blend = 0.0f;
    other_motion = fighter->motion_id;
    other_pack = fighter->motion_pack;
    time = fighter->frame;
    g_system_fighter_draw_mode[fighter->side] = draw_mode;
    fighter->unk_5DA0 = 1;
    fighter->unk_5DA4 = 1;
    pose_evaluate_blend(fighter->motion_pack, fighter->motion_id, other_pack, other_motion,
                        fighter->frame, time, 0.0f, fighter->pose_blend, fighter,
                        fighter->pose_blend_source);
    weapon_update_form(fighter);
    weapon_set_visible_parts(fighter, fighter->character != SC_CHAR_TAKI ? -1 : 3);
    model_set_weapon_flex_enabled(fighter->side, 0);
    if (scene->unk_09B0 == 0) {
        fighter->weapon_morph = 0.0f;
        fighter->whip_extended = 0;
    } else {
        fighter->weapon_morph = 1.0f;
        fighter->whip_extended = 1;
    }
    fighter->attack_phase = SC_ATTACK_IDLE;
    fighter->throw_role = SC_THROW_NONE;
    fighter->guard = 0;
    fighter->reaction = SC_REACTION_NONE;
    fighter->weapon_morph = 0.0f;
    scene->unk_09B0 = 0;
    if (draw_mode != 4)
        face_update(fighter);
    g_system_active_fighters = 1;
    model_set_look_target(0, 0, 0);
    model_set_look_target(1, 0, 0);
}

void opening_draw_black_background(float x, float y)
{
    register PanelBox *box = &g_opening_gradient_box;

    box->x = x;
    box->y = y;
    box->z = 100.001f;
    box->w = SC_SCREEN_WIDTH_F - x;
    box->h = SC_SCREEN_HEIGHT_F - y;
    g_opening_gradient_colors[0] = SC_COLOR_BLACK;
    g_opening_gradient_colors[1] = SC_COLOR_BLACK;
    g_opening_gradient_colors[2] = SC_COLOR_BLACK;
    g_opening_gradient_colors[3] = SC_COLOR_BLACK;
    render_gradient_box(box, g_opening_gradient_colors, SC_LIST_TRANSLUCENT, 1);
}

void opening_draw_tinted_rect(float x, float y, float z, float width, float height,
                              unsigned int alpha)
{
    unsigned int *colors;
    PanelBox *box;

    box = &g_opening_gradient_box;
    box->x = x;
    box->y = y;
    box->z = z;
    box->w = width;
    box->h = height;
    if (alpha > RECT_ALPHA_MAX)
        alpha = RECT_ALPHA_MAX;
    colors = g_opening_gradient_colors;
    colors[0] = (alpha << 24) | 0x108080;
    colors[1] = (alpha << 24) | 0x1010A0;
    colors[2] = (alpha << 24) | 0x101080;
    colors[3] = (alpha << 24) | 0x10A010;
    /* debug print, compiled out */
    if (0)
        debug_print_stub(0, 1, 2, 3); /* SHC regalloc barrier */
    render_gradient_box(box, colors, SC_LIST_TRANSLUCENT, 0);
}

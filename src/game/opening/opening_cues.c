/* @unit 8c0d81c0-8c0d9420 -round=zero -speed */
#include "game/opening_setup.h"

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
extern void pose_evaluate_blend(char *a, char *b, char *c, char *d, float e, float f, float g, float h, Fighter *p, int n);
extern void weapon_update_form(Fighter *p);
extern void weapon_set_visible_parts(Fighter *p, int n);
extern void face_update(Fighter *p);
extern int g_system_active_fighters;
extern PanelBox g_opening_gradient_box;
extern unsigned int g_opening_gradient_colors[4];
extern void render_gradient_box();
extern void debug_print_stub(char *fmt, ...);
extern void opening_draw_tinted_rect(float x, float y, float z, float w, float h, unsigned int alpha);

void opening_cue_init_motion(void)
{
    SceneState *s = &g_opening_state;
    int dbg = 0;

    motion_relocate_pack(s->motion_pack);
    if (dbg)
        debug_log_stub(g_opening_init_motion_msg);
}

void opening_reset_scene_fighter(Fighter *p)
{
    p->tumble_matrix = 0;
    p->limb_goal_weight_a = 0.0f;
    p->limb_goal_weight_b = 0.0f;
    p->foot_pin_weight_a = 0.0f;
    p->foot_pin_weight_b = 0.0f;
    p->control_type = 1;
    p->moveset = p->character;
    p->file_character = p->character;
    p->on_right_side = 0;
    if (p->character == 16)
        p->style = 1;
    else
        p->style = p->character;
    p->body_parts_character = p->character;
    p->unk_5DA0 = 0;
    p->unk_5DA4 = 1;
    p->opponent_side = 1 - p->side;
    p->active = 0;
    p->body_parts_kind = g_character_body_parts_kind[p->body_parts_character];
    p->opponent = &g_fighters[p->opponent_side];
    if (p->side == 0)
        p->hud_text_x = 140.0f;
    else
        p->hud_text_x = 500.0f;
    p->frame = 0.0f;
}

void opening_cue_start_motion_1p(void)
{
    SceneState *s = &g_opening_state;

    task_create(0, 1, opening_update_motion_1p_task, g_opening_motion_1p_task_name);
    s->motion_1p_stopped = 0;
    s->slot[s->cur].frame = s->frame;
}

void opening_cue_start_motion_2p(void)
{
    SceneState *s = &g_opening_state;

    task_create(0, 1, opening_update_motion_2p_task, g_opening_motion_2p_task_name);
    s->motion_2p_stopped = 0;
    s->slot[s->cur].frame_2p = s->frame;
}

void opening_cue_start_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *t;
    int dbg = 0;

    s->unk_032C = 0;
    s->cue_index[g_opening_scene_order[s->cur]] = 0;
    t = s->scene_task;
    t->param = 0;
    s->frame = 0;
    s->scene_side = s->setup_side;
    s->slot[s->next_slot].fighter_count = 0;
    if (dbg)
        debug_log_stub(g_opening_scene_start_debug_fmt, s->cur);
}

void opening_cue_next_scene(void)
{
    SceneState *s = &g_opening_state;
    int *p;
    int r;

    s->unk_032C = 0;
    s->frame = 0;
    s->cue_index[g_opening_scene_order[s->cur]] = 0;
    s->cur++;
    s->next_slot++;
    s->setup_current_slot = 0;
    s->motion_1p_stopped = 1;
    s->motion_2p_stopped = 1;
    s->side_in_use[0].in_use = 0;
    s->side_in_use[1].in_use = 0;
    s->weapon_in_use[0].in_use = 0;
    s->weapon_in_use[1].in_use = 0;
    s->unk_0770 = 0;
    s->work_top = s->work_base;
    for (p = s->texture_counts; p < s->texture_counts + 16;) {
        *p = 0;
        p++;
        *p = 0;
        p++;
    }
    s->texture_total = 0;
    r = input_stop_all_vibration();
}

void opening_cue_finish(void)
{
    Task *t;
    SceneState *s;

    /* debug print, compiled out */
    /* debug print, compiled out */
    if (0) debug_print_stub(0, 1, 2);
    t = g_task_current;
    s = &g_opening_state;
    s->motion_1p_stopped = 1;
    s->motion_2p_stopped = 1;
    s->side_in_use[0].in_use = 0;
    s->side_in_use[1].in_use = 0;
    s->weapon_in_use[0].in_use = 0;
    s->weapon_in_use[1].in_use = 0;
    s->unk_0778 = 1;
    task_destroy(t, 0);
}

void opening_cue_start_ground_background(void)
{
    Task *t = task_create(0, 1, demo_backdrop_update, g_opening_cue_ground_backdrop_task_name);

    t->wait = 200;
    t->state = 1;
}

void opening_cue_start_ground(void)
{
    Task *t = task_create(0, 1, demo_ripple_sheet_update, g_opening_cue_ground_task_name);

    t->frames = 0;
    t->wait = 200;
    t->state = 1;
}

void opening_start_sort_on_task(void)
{
    Task *t = task_create(0, 1, opening_enable_auto_sort_task, g_opening_auto_sort_task_name);

    t->wait = 3;
    t->state = 1;
}

void opening_enable_auto_sort_task(void)
{
    Task *t;

    if (0) debug_print_stub(0, 1); /* SHC regalloc barrier */
    t = g_task_current;
    kmSetAutoSortMode(1);
    task_destroy(t, 0);
}

void opening_update_name_logo_task(void)
{
    SceneState *s;
    Task *t;
    int frame;
    Vec4 v;
    Argb c2;
    Argb c1;
    Argb *p1;
    Argb *p2;
    unsigned int n;
    int k;
    int col, col2;

    t = g_task_current;
    s = &g_opening_state;
    frame = t->frames;
    if (frame == 476) {
        g_task_current = t->parent;
        opening_start_sort_on_task();
        if (0) debug_print_stub(0, s); /* SHC regalloc barrier */
        g_task_current = t;
        task_destroy(t, 0);
    } else {
        if (0) debug_print_stub(0, frame); /* SHC regalloc barrier */
        n = 254.0f + (330 - frame) * 1.9f;
        if (n <= 1)
            n = 1;
        if (n >= 253)
            n = 253;
        p2 = &c2;
        p2->a = n;
        p2->r = p2->g = p2->b = 232;
        p1 = &c1;
        k = p1->a = 254;
        k -= n;
        p1->r = p1->g = p1->b = k;
        if (frame == 0)
            midi_play_event(0);
        if (frame > 200 && frame < 330) {
            s->logo_zoom_step = 0.002f;
            s->logo_zoom += s->logo_zoom_step;
        }
        if (frame >= 330) {
            s->logo_zoom_step += 0.0002f;
            s->logo_zoom_speed += s->logo_zoom_step;
            s->logo_zoom += s->logo_zoom_speed;
        }
        if (frame < 200)
            s->logo_zoom = 1.0f;
        if (s->logo_zoom < 1.0f)
            s->logo_zoom = 1.0f;
        if (frame < 460) {
            title_draw_logo_sprite(320.0f + 3.2f * s->logo_zoom, 240.0f, 1000.0f, *(int *)p1, 0x8000007, s->logo_zoom);
            title_draw_logo_sprite(320.0f + 3.2f * s->logo_zoom, 240.0f, 1010.0f, *(int *)p2, 0, s->logo_zoom);
            if (0) debug_log_stub(0, 1, 2); /* SHC regalloc barrier */
            opening_draw_black_background(0.0f, 0.0f);
        }
        t->frames++;
    }

    if (0) debug_log_stub(0, 1); /* SHC regalloc barrier */
}

void opening_update_motion_1p_task(void)
{
    SceneState *s;
    SceneDef *d;
    Task *t;
    char *a;
    int b;
    int frame;
    Fighter *p;

    t = g_task_current;
    d = &g_opening_scene_table[g_opening_scene_def_ids[g_opening_scene_order[g_opening_state.cur]]];
    a = d->motion_id;
    b = d->draw_mode;
    frame = g_opening_state.slot[g_opening_state.cur].frame;
    if (b & 8)
        g_system_face_detail = 1;
    p = &g_fighters[0];
    if (g_opening_state.motion_1p_stopped == 1)
        task_destroy(t, 0);
    opening_pose_fighter(p, a, b, frame, 0);
    g_opening_state.slot[g_opening_state.cur].frame++;
}

void opening_update_motion_2p_task(void)
{
    SceneState *s;
    SceneDef *d;
    Task *t;
    char *a;
    int b;
    int frame;
    Fighter *p;

    t = g_task_current;
    d = &g_opening_scene_table[g_opening_scene_def_ids[g_opening_scene_order[g_opening_state.cur]]];
    a = d->motion_id;
    b = d->draw_mode;
    frame = g_opening_state.slot[g_opening_state.cur].frame_2p;
    if (b & 8)
        g_system_face_detail = 1;
    p = &g_fighters[1];
    if (g_opening_state.motion_2p_stopped == 1)
        task_destroy(t, 0);
    opening_pose_fighter(p, a, b, frame, 0);
    g_opening_state.slot[g_opening_state.cur].frame_2p++;
}

void opening_setup_human_task(void)
{
    register SceneState *s;
    register int sel;
    Task *t;
    int dbg;

    s = &g_opening_state;
    t = g_task_current;
    dbg = 0;
    if (s->setup_current_slot)
        sel = s->cur;
    else
        sel = s->next_slot;
    if (dbg)
        debug_log_stub(g_opening_init_human_debug_fmt, sel, s->setup_side, s->setup_step);
    if (s->side_in_use[0].in_use == 0) {
        if (opening_setup_human_step(0) == 0) {
            s->side_in_use[0].in_use = 1;
            task_destroy(t, 0);
            s->setup_current_slot = 0;
        }
    } else if (s->side_in_use[1].in_use == 0) {
        s->unk_090C = 1;
        opening_setup_human_step(1);
        if (opening_setup_human_step(1) == 0) {
            s->side_in_use[1].in_use = 1;
            task_destroy(t, 0);
            s->setup_current_slot = 0;
        }
    }
}

int opening_setup_human_step(int side)
{
    int step;
    int sel;
    SceneDef *d;
    SceneArc *a;
    char *res; char *img; char *a0;
    int cur; char *x0;
     int dbg;
    char buf[4];
    Vec3 v;
    Fighter *p;

    step = g_opening_state.setup_step;
    if (g_opening_state.setup_current_slot)
        sel = g_opening_state.cur;
    else
        sel = g_opening_state.next_slot;
    dbg = 0;
    d = &g_opening_scene_table[g_opening_scene_def_ids[g_opening_scene_order[sel]]];
    g_opening_state.setup_side = side;
    p = &g_fighters[side];
    { SceneState *q = &g_opening_state; a = &q->human_files; }
if (0) { step = d->character; } /* SHC regalloc barrier */
    a->body_data = archive_get_entry(a->archive, 0);
    if (0) debug_log_stub(0, 1, 2); /* SHC regalloc barrier */
    a->face_data = archive_get_entry(a->archive, 2);
    a->weapon_data = archive_get_entry(a->archive, 4);
    a->shadow_data = archive_get_entry(a->archive, 1);
    if (sel > 1) {
        int bad = 0;
        SceneArc *b = &g_opening_state.human_files;
        char *name; char *m; char *o; int n; int i;

        sprintf(buf, g_opening_human_file_check_fmt, g_opening_scene_costumes[sel], d->character);
        name = archive_get_entry(b->archive, d->character != 19 ? 5 : 6);
n = 3; i = 0; o = buf; m = name; for (; i < n; i++, o++, m++) {
 if (*m != *o) bad = 1;
 }
if (0) { *o = *m; *m = i; } /* SHC regalloc barrier */
        archive_get_entry(b->archive, 5);
        if (0) { name = archive_get_entry(b->archive, 5); *name = 1; } /* SHC regalloc barrier */
        if (bad) {

            debug_print_stub(g_opening_human_load_error_msg);
            debug_print_stub(g_opening_scene_number_debug_fmt, sel);
            debug_print_stub(g_opening_check_name_debug_fmt, buf);
            debug_print_stub(g_opening_load_name_debug_fmt, name);
            g_opening_state.load_error = 1;
            return;
        }
    }
    a0 = g_opening_state.human_files.body_data;
    img = g_opening_state.body_buffers[side];

    switch (g_opening_state.setup_phase) {
    case 0:
        res = model_unpack_body(side, img, a0, 1);
        g_opening_state.setup_phase = 1;
        break;
    case 1:
        if (g_opening_scene_order[g_opening_state.next_slot] == 8 && g_opening_state.setup_current_slot != 1) {
            SceneCam *c; int n;
            char *e;
            c = g_opening_state.cam; e = g_opening_state.archive; n = p->side;
            if (1) a0 = archive_get_entry(e, 0);
            c->image_data = ((struct SceneVec { char h[32]; char pad[4]; } *)a0)->pad;
            kmLoadTexture(&g_fighter_body_textures[n], c->image_data, 0, 0);
            g_fighter_models[n].unk_0234 = 0.0f;
            g_fighter_models[n].unk_022C = 45;
            g_opening_state.setup_phase = 2;
            return 1;
        }
        model_unpack_body(side, img, a0, 2);
        g_opening_state.setup_phase = 2;
        return 1;
    case 2:
        {
            SceneState *g = &g_opening_state;
            char *x = g->human_files.weapon_data; char *im = g->image_buffers[side];

            p->weapon_data = im;

            res = model_unpack_weapon(side, -1, p->weapon_data, x, 0); cloth_setup_weapon_links(p, res);
            noop_stub_weapon_loaded(p);
            g->setup_step++;
            g->setup_phase = 0;
            return 0;
            break;
        }
    }
    if (g_opening_state.setup_current_slot)
        cur = g_opening_state.cur;
    else
        cur = g_opening_state.next_slot;
    g_opening_state.scene_sides[cur] = side;
    if (!g_opening_state.slot[cur].fighter_count) {
        g_opening_state.slot[cur].fighter = side;
        g_opening_state.slot[cur].fighter_count++;
    } else {
        g_opening_state.slot[cur].second_fighter = side;
        g_opening_state.slot[cur].fighter_count++;
    }
    if (!g_opening_state.setup_current_slot) {
        p->character = d->character;
        p->costume = g_opening_scene_costumes[sel];
    } else {
        p->character = d->character;
        p->costume = g_opening_scene_costumes[sel];
    }
    p->side = side;

    p->input_enabled = 0;
    p->skip_cancel_rules = 1;
    p->ground_height = 0.0f;
    opening_reset_scene_fighter(p);
    if (dbg)
        debug_log_stub(g_opening_human_work_debug_fmt, img, a0, step, side, res);
    cloth_setup_body_links(p, res);
    if (0) step = 0; /* SHC regalloc barrier */
    pose_init_bone_offsets(p);
    a = &g_opening_state.human_files;
    x0 = g_opening_state.face_buffers[p->side];
    if (p->character != 19)
        model_unpack_shadow(p->side, x0, a->shadow_data);
    face_load(p, g_opening_state.human_files.face_data);
    p->profile = fighter_get_profile(p);
    fighter_setup_look_limits(p, p->profile);
    v.x = v.y = v.z = 0.0f;
    model_set_look_target(0, 0, 0);
    model_set_look_target(1, 0, 0);
    model_set_tint_yuv(p->side, 255.0f, 255.0f, 255.0f);
    weapon_reset_form(p);
    p->active = 0;
    return 1;
}

void opening_setup_weapon_task(void)
{
    SceneState *s = &g_opening_state;
    Task *t = g_task_current;
    int dbg = 0;

    if (s->weapon_in_use[0].in_use == 0) {
        s->weapon_in_use[0].in_use = 1;
        opening_create_weapon_model(0);
        task_destroy(t, 0);
        if (dbg)
            debug_log_stub(g_opening_weapon_1p_free_msg);
    } else if (s->weapon_in_use[1].in_use == 0) {
        s->weapon_in_use[1].in_use = 1;
        opening_create_weapon_model(1);
        task_destroy(t, 0);
        if (dbg)
            debug_log_stub(g_opening_weapon_2p_free_msg);
    } else {
        if (dbg)
            debug_log_stub(g_opening_weapon_no_free_area_msg);
    }
}

void opening_create_weapon_model(int side)
{
    SceneState *s;
    SceneMotion *m;
    char *a;
    char *img;
    char *r;
    Fighter *p;

    s = &g_opening_state;
    m = &s->weapon_motions[s->weapon_index];
    a = m->weapon_data;
    img = s->image_buffers[side];
    p = &g_fighters[side];
    p->weapon_data = img;
    if (0) debug_log_stub(0); /* SHC regalloc barrier */
    r = (void *)model_unpack_weapon(side, -1, p->weapon_data, a, 0);

    cloth_setup_weapon_links(p, (char *)r);
    if (0) debug_log_stub(0, 1); /* SHC regalloc barrier */
    noop_stub_weapon_loaded(p);

}

void opening_cue_start_motion(void)
{
    SceneState *s = &g_opening_state;
    int dbg = 0;

    if (s->scene_sides[s->cur] == 0) {
        s->side_in_use[0].in_use = 1;
        s->weapon_in_use[0].in_use = 1;
        opening_cue_start_motion_1p();
        if (dbg)
            debug_log_stub(g_opening_select_1p_side_debug_fmt, s->cur);
    } else {
        s->side_in_use[1].in_use = 1;
        s->weapon_in_use[1].in_use = 1;
        opening_cue_start_motion_2p();
        if (dbg)
            debug_log_stub(g_opening_select_2p_side_debug_fmt, s->cur);
    }
}

int opening_claim_scene_side(int sel)
{
    SceneState *s = &g_opening_state;

    if (s->scene_sides[sel] == 0) {
        s->side_in_use[0].in_use = 1;
        s->weapon_in_use[0].in_use = 1;
        return 0;
    }
    s->side_in_use[1].in_use = 1;
    s->weapon_in_use[1].in_use = 1;
    return 1;
}

void opening_pose_fighter_1p(int sel, int frame, int n)
{
    SceneDef *d = &g_opening_scene_table[g_opening_scene_def_ids[g_opening_scene_order[sel]]];
    char *a = d->motion_id;
    register int b = d->draw_mode;
    Fighter *p = &g_fighters[0];

    opening_pose_fighter(p, a, b, frame, n);
}

void opening_pose_fighter_2p(int sel, int frame, int n)
{
    SceneDef *d = &g_opening_scene_table[g_opening_scene_def_ids[g_opening_scene_order[sel]]];
    char *a = d->motion_id;
    register int b = d->draw_mode;
    Fighter *p = &g_fighters[1];

    opening_pose_fighter(p, a, b, frame, n);
}

void opening_pose_fighter(Fighter *p, char *a, int b, int frame, int n)
{
    SceneState *s;
    float big;
    float step;
    char *a2;
    char *m2;
    float time;

    s = &g_opening_state;
    p->look_mode = 0;
    p->last_look_mode = 0;
    if (frame <= 0)
        frame = 1;
    p->frame = frame;
    big = 1500.0f;
    step = 24.0f;
    if (0) debug_print_stub(0, 1, 2, 3); /* SHC regalloc barrier */
    p->motion_id = a;
    p->motion_pack = s->motion_pack;
    p->end_frame = motion_get_frame_count(p->motion_pack, p->motion_id);
    if (n == 0) {
        while (p->frame > p->end_frame)
            p->frame -= p->end_frame;
    }
    if (0) debug_print_stub(0, step, big); /* SHC regalloc barrier */
    p->pose_blend_source = 0;
    p->pose_blend = 0.0f;
    a2 = p->motion_id;
    m2 = p->motion_pack;
    time = p->frame;
    g_system_fighter_draw_mode[p->side] = b;
    p->unk_5DA0 = 1;
    p->unk_5DA4 = 1;
    pose_evaluate_blend(p->motion_pack, p->motion_id, m2, a2, p->frame, time, 0.0f, p->pose_blend, p, p->pose_blend_source);
    weapon_update_form(p);
    weapon_set_visible_parts(p, p->character != 3 ? -1 : 3);
    model_set_weapon_flex_enabled(p->side, 0);
    if (s->unk_09B0 == 0) {
        p->weapon_morph = 0.0f;
        p->whip_extended = 0;
    } else {
        p->weapon_morph = 1.0f;
        p->whip_extended = 1;
    }
    p->attack_phase = 0;
    p->throw_role = 0;
    p->guard = 0;
    p->reaction = 0;
    p->weapon_morph = 0.0f;
    s->unk_09B0 = 0;
    if (b != 4)
        face_update(p);
    g_system_active_fighters = 1;
    model_set_look_target(0, 0, 0);
    model_set_look_target(1, 0, 0);
}

void opening_draw_black_background(float x, float y)
{
    register PanelBox *b = &g_opening_gradient_box;

    b->x = x;
    b->y = y;
    b->z = 100.001f;
    b->w = 640.0f - x;
    b->h = 480.0f - y;
    g_opening_gradient_colors[0] = 0xFF000000;
    g_opening_gradient_colors[1] = 0xFF000000;
    g_opening_gradient_colors[2] = 0xFF000000;
    g_opening_gradient_colors[3] = 0xFF000000;
    render_gradient_box(b, g_opening_gradient_colors, 2, 1);
}

void opening_draw_tinted_rect(float x, float y, float z, float w, float h, unsigned int alpha)
{
    unsigned int *c;
    PanelBox *b;

    b = &g_opening_gradient_box;
    b->x = x;
    b->y = y;
    b->z = z;
    b->w = w;
    b->h = h;
    if (alpha > 128)
        alpha = 128;
    c = g_opening_gradient_colors;
    c[0] = (alpha << 24) | 0x108080;
    c[1] = (alpha << 24) | 0x1010A0;
    c[2] = (alpha << 24) | 0x101080;
    c[3] = (alpha << 24) | 0x10A010;
    /* debug print, compiled out */
    if (0) debug_print_stub(0, 1, 2, 3);
    render_gradient_box(b, c, 2, 0);
}

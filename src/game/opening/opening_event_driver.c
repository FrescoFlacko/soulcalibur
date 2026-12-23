/* @unit 8c0d7c40-8c0d80e0 -round=zero -speed */
#include "game/opening_setup.h"

extern int archive_read_file(int a, int b, int c, int d, int e, SceneFiles *f);
extern char g_opening_weapon_memory_over_msg[];

void opening_request_weapon_pack(void)
{
    SceneState *s = &g_opening_state;
    SceneArc *a = &s->human_files;
    int start;
    unsigned int q;
    int n;
    int sz;

    q = s->weapon_pack_buffer;
    start = q;
    s->weapon_pack_load.unk_0000 = 0;
    s->weapon_index = 0;
    s->weapon_pack_load.unk_0004 = 1;
    n = q + 31;
    n &= ~31;
    a->archive = (char *)n;
    n = archive_read_file(5, 60, 0, n, 0, &s->weapon_pack_load);
    sz = n - start;
    if (sz > 0x1C0000) {
        debug_print_stub(g_opening_weapon_memory_over_msg);
    }

    s->weapon_pack_load.unk_0008 = 0;
    s->weapon_pack_load.unk_000C = 1;
    s->side_in_use[0].in_use = 1;
}

extern void fighter_setup_look_limits(Fighter *p, int a);
extern void model_set_look_target(int a, int b, int c);

void opening_reset_weapon_fighter(Fighter *p, int n)
{
    Vec4 v;
    Vec4 *q;

    p->tumble_matrix = 0;
    p->limb_goal_weight_a = 0.0f;
    p->limb_goal_weight_b = 0.0f;
    p->foot_pin_weight_a = 0.0f;
    p->foot_pin_weight_b = 0.0f;
    p->control_type = 1;
    p->moveset = p->character;
    p->file_character = p->character;
    p->on_right_side = 0;
    p->style = p->character;
    p->body_parts_character = n;
    p->unk_5DA0 = 0;
    p->unk_5DA4 = 0;
    p->opponent_side = 1 - p->side;
    p->active = 0;
    p->body_parts_kind = g_character_body_parts_kind[p->body_parts_character];
    p->opponent = &g_fighters[p->opponent_side];
    g_system_fighter_draw_mode[p->side] = 4;
    p->frame = 0.0f;
    p->rz = 0.0f;
    p->ry = 0.0f;
    p->rx = 0.0f;
    fighter_setup_look_limits(p, p->profile);
    q = &v;
    q->x = q->y = q->z = 0.0f;
    model_set_look_target(0, 0, 0);
    model_set_look_target(1, 0, 0);
}

extern char *archive_get_entry(char *p, int n);
extern char *model_unpack_weapon(int a, int b, char *c, char *d, int e);
extern void cloth_setup_weapon_links(Fighter *p, char *a);
extern void noop_stub_weapon_loaded(Fighter *p);
extern void cloth_setup_body_links(Fighter *p, int n);
extern void pose_init_default_bone_offsets(Fighter *p);
extern int fighter_get_profile(Fighter *p);

void opening_setup_weapon_fighter(int file, int n, int side)
{
    Vec4 v;
    Vec4 *q;
    SceneState *s = &g_opening_state;
    SceneArc *a = &s->human_files;
    Fighter *p = &g_fighters[side];
    char *obj;
    char *img;
    char *r;

    obj = a->weapon_data = archive_get_entry(a->archive, file);
    img = s->image_buffers[side];
    p->weapon_data = img;
    img = model_unpack_weapon(side, -1, p->weapon_data, obj, 0); cloth_setup_weapon_links(p, img);
    noop_stub_weapon_loaded(p);
    p->character = 1;
    p->costume = 0;
    p->side = side;
    p->input_enabled = 0;
    p->skip_cancel_rules = 1;
    p->moveset = p->character;
    opening_reset_weapon_fighter(p, n);
    cloth_setup_body_links(p, 0);
    pose_init_default_bone_offsets(p);
    p->profile = fighter_get_profile(p);
    fighter_setup_look_limits(p, p->profile);
    q = &v;
    q->x = q->y = q->z = 0.0f;
    model_set_look_target(0, 0, 0);
    model_set_look_target(1, 0, 0);
}

typedef struct {
    unsigned int frame;
    int op;
} SceneCue;

extern SceneCue g_opening_scene_cues[][64];
extern void (*g_opening_cue_functions[])(void);
extern char g_stage_light_sets[];
extern void stage_light_update(char *p);
extern void kmSetCheapShadowMode(int n);

void opening_run_event_driver(void)
{
    Task *t = g_task_current;
    SceneState *s = &g_opening_state;
    int cur = s->cur;
    int ch = g_opening_scene_order[cur];
    SceneCue *e = &g_opening_scene_cues[ch][s->cue_index[ch]];

    if (s->load_error == 0) {
        while (e->frame <= (unsigned int)s->frame && e->frame != -1) {
            g_opening_cue_functions[e->op]();
            if (cur != s->cur)
                break;
            e++;
            s->cue_index[ch]++;
        }
    } else {
        task_destroy(t, 1);
    }
    stage_light_update(g_stage_light_sets);
    {
        union { int i; } mode;

        mode.i = 96;
        kmSetCheapShadowMode(mode.i);
        kmSetCheapShadowMode(96);
    }
    t->param++;
    t->frames++;
    s->frame = t->param;
    s->camera_frame = t->frames;
}
void opening_cue_noop_stub_first(void)
{
}

void opening_cue_noop_stub_second(void)
{
}

extern char g_opening_cue_name_logo_task_name[];
extern char g_opening_human_setup_task_name[];
extern void opening_update_name_logo_task(void);
extern void opening_setup_human_task(void);

void opening_cue_start_name_logo(void)
{
    task_create(0, 1, opening_update_name_logo_task, g_opening_cue_name_logo_task_name);
    opening_request_weapon_pack();
}

void opening_cue_setup_human(void)
{
    SceneState *s = &g_opening_state;
    SceneDef *d = &g_opening_scene_table[g_opening_scene_def_ids[g_opening_scene_order[s->next_slot]]];

    if (d->human_count > 0) {
        Task *t = task_create(0, 1, opening_setup_human_task, g_opening_human_setup_task_name);
    }
}

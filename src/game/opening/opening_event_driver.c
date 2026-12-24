/* @unit 8c0d7c40-8c0d80e0 -round=zero -speed */
/* Opening: runs the list of events and prepares the weapons and models they need. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

extern int archive_read_file(int a, int b, int c, int d, int e, SceneFiles *f);
extern char g_opening_weapon_memory_over_msg[];

void opening_request_weapon_pack(void)
{
    SceneState *scene = &g_opening_state;
    SceneArc *arc = &scene->human_files;
    int start;
    unsigned int buffer;
    int aligned;
    int used;

    buffer = scene->weapon_pack_buffer;
    start = buffer;
    scene->weapon_pack_load.unk_0000 = 0;
    scene->weapon_index = 0;
    scene->weapon_pack_load.unk_0004 = 1;
    aligned = buffer + 31;
    aligned &= ~31;
    arc->archive = (char *)aligned;
    aligned = archive_read_file(5, 60, 0, aligned, 0, &scene->weapon_pack_load);
    used = aligned - start;
    if (used > 0x1C0000) {
        debug_print_stub(g_opening_weapon_memory_over_msg);
    }

    scene->weapon_pack_load.unk_0008 = 0;
    scene->weapon_pack_load.unk_000C = 1;
    scene->side_in_use[0].in_use = 1;
}

extern void fighter_setup_look_limits(Fighter *p, int a);
extern void model_set_look_target(int a, int b, int c);

void opening_reset_weapon_fighter(Fighter *fighter, int character)
{
    Vec4 v;
    Vec4 *rotation;

    fighter->tumble_matrix = 0;
    fighter->limb_goal_weight_a = 0.0f;
    fighter->limb_goal_weight_b = 0.0f;
    fighter->foot_pin_weight_a = 0.0f;
    fighter->foot_pin_weight_b = 0.0f;
    fighter->control_type = SC_CONTROL_CPU;
    fighter->moveset = fighter->character;
    fighter->file_character = fighter->character;
    fighter->on_right_side = 0;
    fighter->style = fighter->character;
    fighter->body_parts_character = character;
    fighter->unk_5DA0 = 0;
    fighter->unk_5DA4 = 0;
    fighter->opponent_side = 1 - fighter->side;
    fighter->active = 0;
    fighter->body_parts_kind = g_character_body_parts_kind[fighter->body_parts_character];
    fighter->opponent = &g_fighters[fighter->opponent_side];
    g_system_fighter_draw_mode[fighter->side] = 4;
    fighter->frame = 0.0f;
    fighter->rz = 0.0f;
    fighter->ry = 0.0f;
    fighter->rx = 0.0f;
    fighter_setup_look_limits(fighter, fighter->profile);
    rotation = &v;
    rotation->x = rotation->y = rotation->z = 0.0f;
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

void opening_setup_weapon_fighter(int file, int character, int side)
{
    Vec4 v;
    Vec4 *rotation;
    SceneState *scene = &g_opening_state;
    SceneArc *arc = &scene->human_files;
    Fighter *fighter = &g_fighters[side];
    char *weapon_data;
    char *img;
    char *unused_result;

    weapon_data = arc->weapon_data = archive_get_entry(arc->archive, file);
    img = scene->image_buffers[side];
    fighter->weapon_data = img;
    img = model_unpack_weapon(side, -1, fighter->weapon_data, weapon_data, 0);
    cloth_setup_weapon_links(fighter, img);
    noop_stub_weapon_loaded(fighter);
    fighter->character = SC_CHAR_MITSURUGI;
    fighter->costume = 0;
    fighter->side = side;
    fighter->input_enabled = 0;
    fighter->skip_cancel_rules = 1;
    fighter->moveset = fighter->character;
    opening_reset_weapon_fighter(fighter, character);
    cloth_setup_body_links(fighter, 0);
    pose_init_default_bone_offsets(fighter);
    fighter->profile = fighter_get_profile(fighter);
    fighter_setup_look_limits(fighter, fighter->profile);
    rotation = &v;
    rotation->x = rotation->y = rotation->z = 0.0f;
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
    Task *task = g_task_current;
    SceneState *scene = &g_opening_state;
    int current = scene->cur;
    int scene_id = g_opening_scene_order[current];
    SceneCue *scene_cue = &g_opening_scene_cues[scene_id][scene->cue_index[scene_id]];

    if (scene->load_error == 0) {
        while (scene_cue->frame <= (unsigned int)scene->frame && scene_cue->frame != -1) {
            g_opening_cue_functions[scene_cue->op]();
            if (current != scene->cur)
                break;
            scene_cue++;
            scene->cue_index[scene_id]++;
        }
    } else {
        task_destroy(task, SC_TASK_END_TREE);
    }
    stage_light_update(g_stage_light_sets);
    {
        union {
            int i;
        } mode;

        mode.i = 96;
        kmSetCheapShadowMode(mode.i);
        kmSetCheapShadowMode(96);
    }
    task->param++;
    task->frames++;
    scene->frame = task->param;
    scene->camera_frame = task->frames;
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
    task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_name_logo_task,
                g_opening_cue_name_logo_task_name);
    opening_request_weapon_pack();
}

void opening_cue_setup_human(void)
{
    SceneState *scene = &g_opening_state;
    SceneDef *scene_def =
        &g_opening_scene_table[g_opening_scene_def_ids[g_opening_scene_order[scene->next_slot]]];

    if (scene_def->human_count > 0) {
        Task *task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_setup_human_task,
                                 g_opening_human_setup_task_name);
    }
}

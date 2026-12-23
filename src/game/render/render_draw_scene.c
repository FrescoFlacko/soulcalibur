/* @unit 8c03ed00-8c03f0c0 @fill NOP:00 -round=zero -speed */
#include "game/fighter.h"

extern System g_system;
extern Model g_fighter_models[2];
extern Pvr g_render_state;
extern int g_stage_id;
extern void model_draw_body(Model *m);
extern void model_draw_body_shine(Model *m);
extern void model_draw_weapon(Model *m);
extern void model_draw_weapon_shine(Model *m);
extern void model_draw_shadow(Model *m, int mesh, Mtx *mtx, int arg);
extern void render_draw_clipped_group(Pvr *pvr, Mesh *mesh);
extern void render_draw_lit_group(Pvr *pvr, Mesh *mesh);
extern void render_draw_lit_group_glow(Pvr *pvr, Mesh *mesh);
extern void stage_drift_draw_scenery(Pvr *pvr, Scene *scene);
extern int stage_light_ground_group(Pvr *pvr, Mesh *mesh);
extern void stage_draw_ground_strips(int n, Light *light);
extern void stage_draw_ground_groups(Pvr *pvr, Mesh *mesh);
extern void stage_draw_ground_objects(Pvr *pvr);
extern void render_draw_clipped_batch(Pvr *pvr, Mesh *mesh);
extern void model_reset_look_time(void);

void render_draw_scene(void)
{
    int blue;
    int high;
    register Pvr *pvr = &g_render_state;
    Model *a = &g_fighter_models[0];
    Model *b;
    Mesh *part;
    Scene *scene;
    float bright;
    int red;
    int green;
    if (g_system.paused)
        pvr->unk_0474++;
    if (a->flash_shade.s_01CC > 0)
        a->skin->unk_0082 = a->flash_shade.b_01CC;
    b = a + 1;
    if (0 < b->flash_shade.s_01CC)
        b->skin->unk_0082 = b->flash_shade.b_01CC;
    if (pvr->stage_draw_mask) {
        if (pvr->scene) {
            scene = pvr->scene;
            bright = g_system.scene_brightness * g_system.stage_brightness;
            red = scene->red * bright;
            green = scene->green * bright;
            blue = scene->blue * bright;
            high = (green << 8) | (red << 16);
            *((int *)0xa05f80b4) = (*((int *)0xa05f80b0) = blue | high);
        }
    }
    switch (a->body_draw_mode.c_0198) {
    case 1:
    case 3:
        model_draw_body(a);
        break;
    case 2:
        model_draw_body_shine(a);
        break;
    }
    switch (b->body_draw_mode.c_0198) {
    case 1:
    case 3:
        model_draw_body(b);
        break;
    case 2:
        model_draw_body_shine(b);
        break;
    }
    switch (a->weapon_draw_mode.c_019A) {
    case 1:
        model_draw_weapon(a);
        break;
    case 2:
        model_draw_weapon_shine(a);
        break;
    }
    switch (b->weapon_draw_mode.c_019A) {
    case 1:
        model_draw_weapon(b);
        break;
    case 2:
        model_draw_weapon_shine(b);
        break;
    }
    switch (a->body_shadow_mode.c_0199) {
    case 1:
        model_draw_shadow(a, a->unk_0008, a->cur->mtx, -1);
        break;
    case 2:
        model_draw_shadow(a, a->unk_0000, a->cur->mtx, -1);
        break;
    }
    switch (b->body_shadow_mode.c_0199) {
    case 1:
        model_draw_shadow(b, b->unk_0008, b->cur->mtx, -1);
        break;
    case 2:
        model_draw_shadow(b, b->unk_0000, b->cur->mtx, -1);
        break;
    }
    if (a->weapon_shadow_mode.c_019B)
        model_draw_shadow(a, a->unk_0004, a->cur->shadow, a->weapon_part_mask);
    if (0 != b->weapon_shadow_mode.c_019B)
        model_draw_shadow(b, b->unk_0004, b->cur->shadow, b->weapon_part_mask);
    if (pvr->scene) {
        scene = pvr->scene;
        part = &scene->layer[2];
        if (pvr->stage_draw_mode && g_stage_id == 14)
            render_draw_lit_group_glow(pvr, part);
        else {
            switch (pvr->stage_draw_mode) {
            case 1:
                render_draw_lit_group(pvr, part);
                break;
            case 2:
                render_draw_clipped_group(pvr, part);
                break;
            case 3:
                render_draw_lit_group_glow(pvr, part);
                break;
            }
        }
        if (pvr->stage_draw_mask) {
            scene = pvr->scene;
            if (scene->version > 4096) {
                stage_drift_draw_scenery(pvr, scene);
            } else {
                part = &scene->layer[0];
                if (part->kind) {
                    if (stage_light_ground_group(pvr, part))
                        stage_draw_ground_strips(part->unk_0000[0], &pvr->light[2]);
                }
                stage_draw_ground_groups(pvr, &scene->layer[4]);
            }
            if (pvr->model_list)
                stage_draw_ground_objects(pvr);
            part = &scene->layer[1];
            if (part->kind)
                render_draw_clipped_batch(pvr, part);
        }
    }
    model_reset_look_time();
}

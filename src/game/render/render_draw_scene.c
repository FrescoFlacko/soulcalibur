/* @unit 8c03ed00-8c03f0c0 @fill NOP:00 -round=zero -speed */
/* Draws a frame of the fight: the stage, both fighters, their weapons and their shadows. */
#include "game/fighter.h"
#include "game/sc_ui_defs.h"

#define DRAW_PLAIN 1 /* body_draw_mode and weapon_draw_mode */
#define DRAW_SHINE 2
#define DRAW_PLAIN_2 3 /* drawn like DRAW_PLAIN */
#define STAGE_LIT 1 /* stage_draw_mode */
#define STAGE_CLIPPED 2
#define STAGE_GLOW 3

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

/* Draws one frame of the fight in the order the lists need: the fog colour, both bodies, the weapons, the shadows,
 * and then the stage. A mode of 0 skips that part of a fighter, 2 is the version for metal and shining surfaces. */
void render_draw_scene(void)
{
    int blue;
    int red_green;
    register Pvr *render_state = &g_render_state;
    Model *model_1p = &g_fighter_models[0];
    Model *model_2p;
    Mesh *part;
    Scene *scene;
    float brightness;
    int red;
    int green;
    if (g_system.paused)
        render_state->unk_0474++;
    if (model_1p->flash_shade.s_01CC > 0)
        model_1p->skin->unk_0082 = model_1p->flash_shade.b_01CC;
    model_2p = model_1p + 1;
    if (0 < model_2p->flash_shade.s_01CC)
        model_2p->skin->unk_0082 = model_2p->flash_shade.b_01CC;
    /* The fog has the colour of the stage at its present brightness. */
    if (render_state->stage_draw_mask) {
        if (render_state->scene) {
            scene = render_state->scene;
            brightness = g_system.scene_brightness * g_system.stage_brightness;
            red = scene->red * brightness;
            green = scene->green * brightness;
            blue = scene->blue * brightness;
            red_green = (green << 8) | (red << 16);
            *((int *)0xa05f80b4) = (*((int *)0xa05f80b0) = blue | red_green);
        }
    }
    /* Bodies. */
    switch (model_1p->body_draw_mode.c_0198) {
    case DRAW_PLAIN:
    case DRAW_PLAIN_2:
        model_draw_body(model_1p);
        break;
    case DRAW_SHINE:
        model_draw_body_shine(model_1p);
        break;
    }
    switch (model_2p->body_draw_mode.c_0198) {
    case DRAW_PLAIN:
    case DRAW_PLAIN_2:
        model_draw_body(model_2p);
        break;
    case DRAW_SHINE:
        model_draw_body_shine(model_2p);
        break;
    }
    /* Weapons. */
    switch (model_1p->weapon_draw_mode.c_019A) {
    case DRAW_PLAIN:
        model_draw_weapon(model_1p);
        break;
    case DRAW_SHINE:
        model_draw_weapon_shine(model_1p);
        break;
    }
    switch (model_2p->weapon_draw_mode.c_019A) {
    case DRAW_PLAIN:
        model_draw_weapon(model_2p);
        break;
    case DRAW_SHINE:
        model_draw_weapon_shine(model_2p);
        break;
    }
    /* Shadows of the bodies, then of the weapons. */
    switch (model_1p->body_shadow_mode.c_0199) {
    case 1:
        model_draw_shadow(model_1p, model_1p->unk_0008, model_1p->cur->mtx, -1);
        break;
    case 2:
        model_draw_shadow(model_1p, model_1p->unk_0000, model_1p->cur->mtx, -1);
        break;
    }
    switch (model_2p->body_shadow_mode.c_0199) {
    case 1:
        model_draw_shadow(model_2p, model_2p->unk_0008, model_2p->cur->mtx, -1);
        break;
    case 2:
        model_draw_shadow(model_2p, model_2p->unk_0000, model_2p->cur->mtx, -1);
        break;
    }
    if (model_1p->weapon_shadow_mode.c_019B)
        model_draw_shadow(model_1p, model_1p->unk_0004, model_1p->cur->shadow,
                          model_1p->weapon_part_mask);
    if (0 != model_2p->weapon_shadow_mode.c_019B)
        model_draw_shadow(model_2p, model_2p->unk_0004, model_2p->cur->shadow,
                          model_2p->weapon_part_mask);
    /* The stage: scenery, ground and the objects on it. */
    if (render_state->scene) {
        scene = render_state->scene;
        part = &scene->layer[2];
        if (render_state->stage_draw_mode && g_stage_id == SC_STAGE_CHAOS)
            render_draw_lit_group_glow(render_state, part);
        else {
            switch (render_state->stage_draw_mode) {
            case STAGE_LIT:
                render_draw_lit_group(render_state, part);
                break;
            case STAGE_CLIPPED:
                render_draw_clipped_group(render_state, part);
                break;
            case STAGE_GLOW:
                render_draw_lit_group_glow(render_state, part);
                break;
            }
        }
        if (render_state->stage_draw_mask) {
            scene = render_state->scene;
            if (scene->version > 4096) {
                stage_drift_draw_scenery(render_state, scene);
            } else {
                part = &scene->layer[0];
                if (part->kind) {
                    if (stage_light_ground_group(render_state, part))
                        stage_draw_ground_strips(part->unk_0000[0], &render_state->light[2]);
                }
                stage_draw_ground_groups(render_state, &scene->layer[4]);
            }
            if (render_state->model_list)
                stage_draw_ground_objects(render_state);
            part = &scene->layer[1];
            if (part->kind)
                render_draw_clipped_batch(render_state, part);
        }
    }
    model_reset_look_time();
}

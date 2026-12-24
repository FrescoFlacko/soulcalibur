/* @unit 8c08f540-8c08ff20 -round=zero -speed */
/* Opening demo: a rippling sheet of light. */
#include "game/demo_scene.h"
#include "game/sc_ui_defs.h"

typedef struct {
    int unk_00;
    union {
        unsigned int packed;
        unsigned char part[4]; /* blue, green, red, alpha */
    } color;
    Vec4 pos; /* 0x08 */
    Vec4 out; /* 0x18, transformed */
    float u, v; /* 0x28 */
} Corner;

typedef struct {
    Mtx matrix;
    float x, y, z; /* 0x40 */
    float rx, ry, rz; /* 0x4C */
    float unk_58; /* 0x58 */
    int count; /* 0x5C */
    Corner corner[1200]; /* 0x60 */
} Grid;

typedef struct {
    char unk_00[172];
    unsigned short frame;
} Screen;

extern Screen g_system;
extern unsigned int g_task_run_count;
extern Mtx g_view_matrix;
extern void midi_play_song(int song);
extern unsigned int texture_create_uv_grid(unsigned int *out, unsigned int base, int count, int a,
                                           int b, int c, int d, int e, int width, int height, int f,
                                           int g, int h);
extern unsigned int rand_lfsr(void);
extern void demo_ground_dust_spawn(unsigned int skins);
extern float math_hypot_2d(float x, float z);
extern float math_sin_angle16(int angle);
extern void math_mtx_mul(Mtx *target, Mtx *left, Mtx *right);
extern void render_project_to_screen(Vec4 *in, Vec4 *out);
extern void opening_draw_scrolling_ground(void);

/* A rippling sheet of light, 30 by 40 points: each point's height and alpha follow its distance from
 * the middle, with random flicker on the far half. It rises until frame 1100, then sinks, and the
 * task ends once the scene has run 1700 frames. */
void demo_ripple_sheet_update(void)
{
    Task *task = g_task_current;
    unsigned int *skins = (unsigned int *)g_task_current_work;
    SceneState *scene = &g_opening_state;
    Grid *grid = (Grid *)scene->work_area;
    Corner *corner = grid->corner;
    Corner *vertex;
    Mtx matrix;
    float level, scale, height, camera;
    int i, j;
    CameraState *view;
    Mtx *model = &grid->matrix;

    if (task->frames == 0) {
        SceneState *state = &g_opening_state;
        unsigned int base = state->work_top;
        midi_play_song(1);
        base = texture_create_uv_grid(skins, base, 24, 63, 63, 1, 1, 4, 256, 512, 0, 0, 0);
        if (0) /* never runs; only here for the register order, as below */
            corner = vertex;
        state->work_top = base;
    }
    if ((rand_lfsr() & 31) == 5)
        demo_ground_dust_spawn(*skins);
    vertex = corner;
    view = &g_camera_state;
    camera = view->eye_z;
    if (0) /* SHC regalloc barrier */
        camera++;
    if (0) /* SHC regalloc barrier */
        vertex++;
    if (0) /* SHC regalloc barrier */
        math_mtx_rot_zyx(model, 0, 0, 0);
    if (TASK_FRAMES(task) > 1100)
        level = -((TASK_FRAMES(task) - 1100) * 0.0029174705f) + 0.35f;
    else if (TASK_FRAMES(task) > 480)
        level = math_sin_turns(TASK_FRAMES(task) / 60.0f) * TASK_FRAMES(task) * 2.5e-05f + 0.35f;
    else
        level = TASK_FRAMES(task) * 0.0007291666f;
    if (0) /* SHC regalloc barrier */
        scene++;
    if (0) /* SHC regalloc barrier */
        level = corner->u;
    if (TASK_FRAMES(task) < 1290) {
        float base_scale = 4.3f;
        if (TASK_FRAMES(task) >= 1100)
            ; /* the original tests this and does nothing */
        scale = base_scale;
        if (0) /* SHC regalloc barrier */
            scale++;
    } else
        scale = 0.2f;
    height = level + 0.7f;
    if (0) /* SHC regalloc barrier */
        model++, model++;
    for (i = 0; i < 30; i++) {
        if (0) /* SHC regalloc barrier */
            model++, model++;
        if (0) /* SHC regalloc barrier */
            scale++;
        for (j = 0; j < 40; j++) {
            float dy, dx, ripple, bright, distance, softened;
            unsigned char *part;

            dy = vertex->pos.y + -19.997f;
            dx = vertex->pos.x - camera + -22.0f;
            ripple = fabs(vertex->pos.x * 0.415f - camera) * 0.0865f;
            vertex->pos.z = ripple;
            vertex->pos.z *= -vertex->pos.z;
            vertex->pos.z += height;
            part = vertex->color.part;
            bright = dy * dy * 0.232f;
            distance = math_hypot_2d(dy, dx * 0.715f);
            bright += distance * distance * 1.1832051f;
            if (bright > 130.0f) {
                softened = (bright - 130.0f) * 0.0214f + 130.0f;
                if (0) /* SHC regalloc barrier */
                    scale = 130.0f;
                if (softened > 200.0f)
                    softened = (softened - 200.0f) * 0.0334f + 200.0f;
                bright = softened;
            }
            if (dy < 0) {
                distance =
                    math_hypot_2d(-dy + math_sin_angle16(g_system.frame * 1999) * 11.0f + -120.0f,
                                  dx + math_sin_angle16((unsigned short)g_task_run_count * 1301) *
                                           6.0f) +
                    1e-6f;
                distance = 234567.0f / (distance * distance);
                bright += distance;
            }
            if (bright > SC_COLOR_MAX_F)
                bright = SC_COLOR_MAX_F;
            part[3] = bright;
            vertex++;
        }
    }
    math_mtx_rot_zyx(model, grid->rx, grid->ry, grid->rz);
    model->m30 = grid->x;
    model->m31 = grid->y;
    model->m32 = grid->z;
    math_mtx_mul(&matrix, &g_view_matrix, model);
    ld_ext((float(*)[4]) & matrix);
    for (i = 0; i < grid->count; i++) {
        render_project_to_screen(&corner->pos, &corner->out);
        corner->out.z *= scale;
        corner++;
    }
    opening_draw_scrolling_ground();
    if (scene->camera_frame > 1700)
        task_destroy(task, SC_TASK_END);
    task->frames++;
}

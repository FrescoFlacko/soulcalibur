/* @unit 8c0d6d40-8c0d7300 -round=zero -speed */
/* Load the textures and models of a scene. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

typedef struct {
    char pad_00[0x0C];
    char *mtx;
    char pad_10[0x1C - 0x10];
    short matrix_count;
} Model;

typedef struct {
    int unk_00;
    char pad_04[0x10];
} CamInfo;

typedef struct {
    float m00, m01, m02, m03, m10, m11, m12, m13, m20, m21, m22, m23, m30, m31, m32, m33;
} MtxF;

extern MtxF g_opening_model_textures[];
extern int model_unpack_shape(SceneModel **out, int a, int *b, MtxF *mtx);
extern void math_mtx_rot_zyx_bams(MtxF *mtx, int x, int y, int z);

typedef struct {
    int unk_00;
    int width;
    int height;
    int format;
    char *pixels;
} TextureInfo;

typedef struct {
    int index;
    int count;
    int base;
} LoadWork;

extern short g_scroll_plane;
extern char g_opening_scene_names[][32];
extern char g_opening_dummy_texture_name[], g_opening_unknown_texture_debug_fmt[];
extern int texture_free_all_pages(void);
extern int scroll_load_texture(int w, int h, int format, int mipmap, char *data);
extern char *archive_get_entry(char *arc, int index);
extern void texture_clear_transparent_pixels(char *p);
extern void debug_print_stub(char *fmt, ...);
extern void task_destroy(Task *t, int n);
extern int strncmp(const char *a, const char *b, int n);
extern int strlen(const char *s);
void opening_create_scene_model(int *p, int i, int k);

/* Sets up the textures and models of the current scene from its archive. The last entry of the archive holds the
 * name of the scene, which has to agree with the one that is wanted.
 *
 * cam->format tells what an entry is: 0xFEFF a model, 0xFEFE a texture that also sets a flag, otherwise the
 * texture format; the size of the header depends on that. */
void opening_setup_scene_textures(void)
{
    SceneState *state = &g_opening_state;
    TextureInfo *cam = (TextureInfo *)state->cam;
    char *arc = state->archive;
    int texture_index = 0;
    int model_index = 0;
    int diff;
    int length;
    unsigned short id;
    int i;
    int j;
    char *data;
    int work_top;
    char *entry;
    Model *model;
    MtxF *pool;
    MtxF *matrices;

    texture_free_all_pages();
    g_scroll_plane = 0;
    if (0) /* SHC regalloc barrier */
        debug_log_stub(0);
    diff = 0;
    /* Is it the right archive? */
    if (strncmp(g_opening_scene_names[g_opening_scene_order[state->cur]],
                g_opening_dummy_texture_name, 5) != 0) {
        length = strlen(g_opening_scene_names[g_opening_scene_order[state->cur]]);
        entry = archive_get_entry(arc, state->texture_entry_count);
        for (i = 0; i < length; i++) {
            if (0) /* SHC regalloc barrier */
                state->load_error = g_opening_scene_order[state->cur];
            if (entry[i] != g_opening_scene_names[g_opening_scene_order[state->cur]][i])
                diff = 1;
        }
        length = (int)archive_get_entry(arc, state->texture_entry_count);
        if (0) /* SHC regalloc barrier */
            debug_log_stub(0, arc);
        if (diff) {
            if (0) /* SHC regalloc barrier */
                debug_log_stub(0, length);
            state->load_error = 1;
            return;
        }
    }
    state->unk_0774 = 0;
    for (i = 0; i < state->texture_entry_count; i++, cam++) {
        entry = archive_get_entry(arc, i);
        switch (cam->format) {
        case SC_TEXTURE_TWIDDLED_YUV:
            cam->pixels = entry + 32;
            data = cam->pixels;
            id = scroll_load_texture(cam->width, cam->height, cam->format, 1, data);
            state->tex[texture_index] = id;
            if (0) { /* SHC regalloc barrier */
                debug_log_stub(0, entry);
                break;
            }
            texture_index++;
            break;
        case SC_TEXTURE_PALETTE_8BIT:
            cam->pixels = entry;
            if (0) /* SHC regalloc barrier */
                state->load_error = 1280;
            data = entry;
            data += 544;
            id = scroll_load_texture(cam->width, cam->height, cam->format, 1, data);
            state->tex[texture_index] = id;
            texture_index++;
            break;
        case SC_TEXTURE_PALETTE_4BIT:
            cam->pixels = entry;
            data = entry + 64;
            if (0) /* SHC regalloc barrier */
                texture_index++;
            id = scroll_load_texture(cam->width, cam->height, cam->format, 1, data);
            state->tex[texture_index] = id;
            if (0) { /* SHC regalloc barrier */
                debug_log_stub(0, entry);
                break;
            }
            texture_index++;
            break;
        case SC_TEXTURE_TWIDDLED_1555:
            if (0)
                ; /* SHC regalloc barrier */
            texture_clear_transparent_pixels(entry);
            if (0) /* SHC regalloc barrier */
                state->texture_counts[model_index] = 1.0f;
            if (0) /* SHC regalloc barrier */
                cam->format = 64;
            cam->pixels = entry + 32;
            data = cam->pixels;
            id = scroll_load_texture(cam->width, cam->height, cam->format, 1, data);
            state->tex[texture_index] = id;
            if (0) { /* SHC regalloc barrier */
                debug_log_stub(0, entry);
                break;
            }
            texture_index++;
            break;
        case SC_TEXTURE_TWIDDLED_4444:
            cam->pixels = entry + 32;
            data = cam->pixels;
            id = scroll_load_texture(cam->width, cam->height, cam->format, 1, data);
            state->tex[texture_index] = id;
            if (0) { /* SHC regalloc barrier */
                debug_log_stub(0, entry);
                break;
            }
            texture_index++;
            break;
        case 0xFEFE:
            cam->pixels = entry + 32;
            data = cam->pixels;
            cam->format = SC_TEXTURE_TWIDDLED_YUV;
            state->unk_0774 = 1;
            id = scroll_load_texture(cam->width, cam->height, cam->format, 1, data);
            state->tex[texture_index] = id;
            if (0) { /* SHC regalloc barrier */
                debug_print_stub(0, entry);
                break;
            }
            texture_index++;
            break;
        /* A model, with all its matrices set to no movement. */
        case 0xFEFF:
            work_top = state->work_top;
            pool = g_opening_model_textures;
            pool += state->texture_total;
            work_top = model_unpack_shape(&state->model[model_index], work_top, (int *)entry, pool);
            state->work_top = work_top;
            model = (Model *)state->model[model_index];
            matrices = (MtxF *)model->mtx;
            for (j = 0; j < model->matrix_count; j++) {
                math_mtx_rot_zyx_bams(&matrices[j], 0, 0, 0);
                matrices[j].m30 = matrices[j].m31 = matrices[j].m32 = 0.0f;
                matrices[j].m03 = matrices[j].m13 = matrices[j].m23 = matrices[j].m33 = 1.0f;
            }
            state->unk_07BC = *(int *)entry;
            state->texture_counts[model_index] = cam->unk_00;
            state->nmtx[model_index] = model->matrix_count;
            state->texture_total += cam->unk_00;
            model_index++;
            if (0) /* SHC regalloc barrier */
                texture_index = texture_index + texture_index + texture_index;
            break;
        default:
            debug_print_stub(g_opening_unknown_texture_debug_fmt, i);
            break;
        }
    }
}

void opening_load_model_task(void)
{
    SceneState *scene = &g_opening_state;
    Task *task = g_task_current;
    LoadWork *w = (LoadWork *)g_task_current_work;
    char *arc = scene->archive;
    char *shape_data;

    shape_data = archive_get_entry(arc, w->index + w->base);
    opening_create_scene_model((int *)shape_data, w->index, w->base);
    w->index++;
    if (w->index >= w->count)
        task_destroy(task, SC_TASK_END);
}

void opening_create_scene_model(int *shape_data, int i, int k)
{
    int work_top = g_opening_state.work_top;
    CamInfo *cam = (CamInfo *)&g_opening_state.cam[i + k];
    MtxF *pool = g_opening_model_textures;
    Model *model;
    MtxF *matrices;
    int *header;
    int j;

    pool += g_opening_state.texture_total;
    work_top = model_unpack_shape(&g_opening_state.model[i], work_top, shape_data, pool);
    g_opening_state.work_top = work_top;
    model = (Model *)g_opening_state.model[i];
    matrices = (MtxF *)model->mtx;
    for (j = 0; j < model->matrix_count; j++) {
        math_mtx_rot_zyx_bams(&matrices[j], 0, 0, 0);
        matrices[j].m30 = matrices[j].m31 = matrices[j].m32 = 0.0f;
        matrices[j].m03 = matrices[j].m13 = matrices[j].m23 = matrices[j].m33 = 1.0f;
    }
    header = shape_data;
    g_opening_state.unk_07BC = *header;
    g_opening_state.texture_counts[i] = cam->unk_00;
    g_opening_state.texture_total = g_opening_state.texture_total + cam->unk_00;
}

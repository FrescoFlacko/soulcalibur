/* @unit 8c0d6d40-8c0d7300 -round=zero -speed */
/* Load the textures and models of a scene. */
#include "game/opening_setup.h"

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

void opening_setup_scene_textures(void)
{
    SceneState *s = &g_opening_state;
    TextureInfo *cam = (TextureInfo *)s->cam;
    char *arc = s->archive;
    int n = 0;
    int m = 0;
    int diff;
    int len;
    unsigned short id;
    int i;
    int j;
    char *data;
    int a;
    char *p;
    Model *model;
    MtxF *pool;
    MtxF *mtx;

    texture_free_all_pages();
    g_scroll_plane = 0;
    if (0) /* SHC regalloc barrier */
        debug_log_stub(0);
    diff = 0;
    if (strncmp(g_opening_scene_names[g_opening_scene_order[s->cur]], g_opening_dummy_texture_name, 5) != 0) {
        len = strlen(g_opening_scene_names[g_opening_scene_order[s->cur]]);
        p = archive_get_entry(arc, s->texture_entry_count);
        for (i = 0; i < len; i++) {
            if (0) /* SHC regalloc barrier */
                s->load_error = g_opening_scene_order[s->cur];
            if (p[i] != g_opening_scene_names[g_opening_scene_order[s->cur]][i])
                diff = 1;
        }
        len = (int)archive_get_entry(arc, s->texture_entry_count);
        if (0) /* SHC regalloc barrier */
            debug_log_stub(0, arc);
        if (diff) {
            if (0) /* SHC regalloc barrier */
                debug_log_stub(0, len);
            s->load_error = 1;
            return;
        }
    }
    s->unk_0774 = 0;
    for (i = 0; i < s->texture_entry_count; i++, cam++) {
        p = archive_get_entry(arc, i);
        switch (cam->format) {
        case 259:
            cam->pixels = p + 32;
            data = cam->pixels;
            id = scroll_load_texture(cam->width, cam->height, cam->format, 1, data);
            s->tex[n] = id;
            if (0) { /* SHC regalloc barrier */
                debug_log_stub(0, p);
                break;
            }
            n++;
            break;
        case 1792:
            cam->pixels = p;
            if (0) /* SHC regalloc barrier */
                s->load_error = 1280;
            data = p;
            data += 544;
            id = scroll_load_texture(cam->width, cam->height, cam->format, 1, data);
            s->tex[n] = id;
            n++;
            break;
        case 1280:
            cam->pixels = p;
            data = p + 64;
            if (0) /* SHC regalloc barrier */
                n++;
            id = scroll_load_texture(cam->width, cam->height, cam->format, 1, data);
            s->tex[n] = id;
            if (0) { /* SHC regalloc barrier */
                debug_log_stub(0, p);
                break;
            }
            n++;
            break;
        case 256:
            if (0) ; /* SHC regalloc barrier */
            texture_clear_transparent_pixels(p);
            if (0) /* SHC regalloc barrier */
                s->texture_counts[m] = 1.0f;
            if (0) /* SHC regalloc barrier */
                cam->format = 64;
            cam->pixels = p + 32;
            data = cam->pixels;
            id = scroll_load_texture(cam->width, cam->height, cam->format, 1, data);
            s->tex[n] = id;
            if (0) { /* SHC regalloc barrier */
                debug_log_stub(0, p);
                break;
            }
            n++;
            break;
        case 258:
            cam->pixels = p + 32;
            data = cam->pixels;
            id = scroll_load_texture(cam->width, cam->height, cam->format, 1, data);
            s->tex[n] = id;
            if (0) { /* SHC regalloc barrier */
                debug_log_stub(0, p);
                break;
            }
            n++;
            break;
        case 0xFEFE:
            cam->pixels = p + 32;
            data = cam->pixels;
            cam->format = 259;
            s->unk_0774 = 1;
            id = scroll_load_texture(cam->width, cam->height, cam->format, 1, data);
            s->tex[n] = id;
            if (0) { /* SHC regalloc barrier */
                debug_print_stub(0, p);
                break;
            }
            n++;
            break;
        case 0xFEFF:
            a = s->work_top;
            pool = g_opening_model_textures;
            pool += s->texture_total;
            a = model_unpack_shape(&s->model[m], a, (int *)p, pool);
            s->work_top = a;
            model = (Model *)s->model[m];
            mtx = (MtxF *)model->mtx;
            for (j = 0; j < model->matrix_count; j++) {
                math_mtx_rot_zyx_bams(&mtx[j], 0, 0, 0);
                mtx[j].m30 = mtx[j].m31 = mtx[j].m32 = 0.0f;
                mtx[j].m03 = mtx[j].m13 = mtx[j].m23 = mtx[j].m33 = 1.0f;
            }
            s->unk_07BC = *(int *)p;
            s->texture_counts[m] = cam->unk_00;
            s->nmtx[m] = model->matrix_count;
            s->texture_total += cam->unk_00;
            m++;
            if (0) /* SHC regalloc barrier */
                n = n + n + n;
            break;
        default:
            debug_print_stub(g_opening_unknown_texture_debug_fmt, i);
            break;
        }
    }
}

void opening_load_model_task(void)
{
    SceneState *s = &g_opening_state;
    Task *t = g_task_current;
    LoadWork *w = (LoadWork *)g_task_current_work;
    char *arc = s->archive;
    char *p;

    p = archive_get_entry(arc, w->index + w->base);
    opening_create_scene_model((int *)p, w->index, w->base);
    w->index++;
    if (w->index >= w->count)
        task_destroy(t, 0);
}

void opening_create_scene_model(int *p, int i, int k)
{
    int a = g_opening_state.work_top;
    CamInfo *cam = (CamInfo *)&g_opening_state.cam[i + k];
    MtxF *pool = g_opening_model_textures;
    Model *model;
    MtxF *mtx;
    int *q;
    int j;

    pool += g_opening_state.texture_total;
    a = model_unpack_shape(&g_opening_state.model[i], a, p, pool);
    g_opening_state.work_top = a;
    model = (Model *)g_opening_state.model[i];
    mtx = (MtxF *)model->mtx;
    for (j = 0; j < model->matrix_count; j++) {
        math_mtx_rot_zyx_bams(&mtx[j], 0, 0, 0);
        mtx[j].m30 = mtx[j].m31 = mtx[j].m32 = 0.0f;
        mtx[j].m03 = mtx[j].m13 = mtx[j].m23 = mtx[j].m33 = 1.0f;
    }
    q = p;
    g_opening_state.unk_07BC = *q;
    g_opening_state.texture_counts[i] = cam->unk_00;
    g_opening_state.texture_total = g_opening_state.texture_total + cam->unk_00;
}

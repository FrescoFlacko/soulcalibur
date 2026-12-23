/* @unit 8c0d7300-8c0d7c40 -round=zero -speed */
/* Reset the matrices of a scene model and advance its matrix pool. */
#include "game/opening_setup.h"

typedef struct {
    char pad_00[0x0C];
    char *mtx;
    char pad_10[0x1C - 0x10];
    short matrix_count;
} Model;
typedef struct {
    float m00, m01, m02, m03, m10, m11, m12, m13, m20, m21, m22, m23, m30, m31, m32, m33;
} MtxF;

extern MtxF g_opening_model_textures[];
extern int model_unpack_shape(SceneModel **out, int a, int *b, MtxF *mtx);
extern void math_mtx_rot_zyx_bams(MtxF *mtx, int x, int y, int z);

extern char g_keyboard_key_states[];
extern int g_system;
typedef struct {
    int v;
} SceneMode;

extern volatile SceneMode g_system_build_type;
extern int g_opening_face_characters[];
extern short g_scroll_plane;
extern void texture_free_all_pages(int *work);
extern int *archive_get_entry(char *files, int id);
extern int scroll_load_texture(int w, int h, int fmt, int n, char *pixels);

void opening_setup_face_textures(void)
{
    SceneState *s;
    SceneCam *cam;
    int *p;
    int h, w, i, j, id, a;
    SceneState *q;
    char *files;
    MtxF *mtx, *pool;
    Model *model;
    char *pix;
    unsigned short t;

    if (0) { /* SHC regalloc barrier */
        *p = 0;
        debug_print_stub(0, &cam, &s);
        q->texture_total++;
    }
    for (;;) {
        break;
    }
    s = &g_opening_state;
    cam = s->cam;
    files = s->archive;
    if (0) { /* SHC regalloc barrier */
        {
            register int d;
            d = *p;
            p[2] = d;
        }
        {
            int d;
            d = i;
            *p = d;
        }
        {
            int d;
            d = *p;
            *p = d;
        }
        {
            int d;
            d = *p;
            *p = d;
            *p = d;
        }
        {
            int d;
            d = i;
            *p = d;
        }
    }
    texture_free_all_pages(&g_system);
    g_scroll_plane = 150;
    for (i = 0; i < 6; i++) {
        if (i < 3) {
            w = 128;
            h = 256;
            if (g_system_build_type.v == 5L) {
                id = g_opening_face_characters[i] + 20;
                if (g_keyboard_key_states[48] & 1)
                    id = i + 21;
                if (g_keyboard_key_states[49] & 1)
                    id = i + 24;
                if (g_keyboard_key_states[50] & 1)
                    id = i + 27;
                if (g_keyboard_key_states[51] & 1)
                    id = i + 30;
                if (g_keyboard_key_states[52] & 1)
                    id = i + 33;
                if (g_keyboard_key_states[53] & 1)
                    id = i + 36;
                if (g_keyboard_key_states[54] & 1)
                    id = i + 39;
            } else {
                if (0) /* SHC regalloc barrier */
                    texture_free_all_pages(0);
                id = g_opening_face_characters[i] + 21;
                if (0) { /* SHC regalloc barrier */
                    int d;
                    d = i;
                    *p = d;
                    *p = d;
                }
            }
        } else {
            w = 128;
            h = 256;
            if (g_system_build_type.v == 5L) {
                id = g_opening_face_characters[i];
                if (g_keyboard_key_states[48] & 1)
                    id = i;
                if (g_keyboard_key_states[49] & 1)
                    id = i + 3;
                if (g_keyboard_key_states[50] & 1)
                    id = i + 6;
                if (g_keyboard_key_states[51] & 1)
                    id = i + 9;
                if (g_keyboard_key_states[52] & 1)
                    id = i + 12;
                if (g_keyboard_key_states[53] & 1)
                    id = i + 15;
                if (g_keyboard_key_states[54] & 1)
                    id = i + 18;
            } else {
                id = g_opening_face_characters[i];
                if (0) /* SHC regalloc barrier */
                    id = i;
            }
            if (0) { /* SHC regalloc barrier */
                int d;
                d = id;
                *p = d;
                *p = d;
                *p = d;
                *p = d;
                *p = d;
                *p = d;
                *p = d;
                *p = d;
            }
        }
        if (0) /* SHC regalloc barrier */
            s++;
        pix = (char *)archive_get_entry(files, id);
        cam->image_data = pix;
        pix = cam->image_data;
        pix += 544;
        t = scroll_load_texture(w, h, 0x700, 1, pix);
        s->tex[i] = t;
        cam++;
    }
    if (0) /* SHC regalloc barrier */
        *p = 256;
    for (i = 0; i < 2; i++) {
        p = archive_get_entry(files, i + 42);
        if (0) /* SHC regalloc barrier */
            s++;
        q = s;
        a = q->work_top;
        if (0) { /* SHC regalloc barrier */
            a++;
            a++;
        }
        pool = g_opening_model_textures;
        pool += q->texture_total;
        if (0) { /* SHC regalloc barrier */
            a++;
            if (files) ;
        }
        a = model_unpack_shape(&q->model[i], a, p, pool);
        q->work_top = a;
        model = (Model *)q->model[i];
        mtx = (MtxF *)model->mtx;
        for (j = 0; j < model->matrix_count; j++) {
            math_mtx_rot_zyx_bams(&mtx[j], 0, 0, 0);
            mtx[j].m30 = mtx[j].m31 = mtx[j].m32 = 0.0f;
            mtx[j].m03 = mtx[j].m13 = mtx[j].m23 = mtx[j].m33 = 1.0f;
        }
        if (0) /* SHC regalloc barrier */
            g_opening_model_textures->m00 = 0.0f;
        q = s;
        q->unk_07BC = *p;
        q->texture_counts[i] = 1;
        q->nmtx[i] = model->matrix_count;
        q->texture_total++;
    }
}

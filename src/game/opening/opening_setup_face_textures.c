/* @unit 8c0d7300-8c0d7c40 -round=zero -speed */
/* Reset the matrices of a scene model and advance its matrix pool. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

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

/* Loads the six pictures for the scene with the faces, three wide and three tall ones, and the two models behind
 * them. In the build for testing, the keys 1 to 7 choose other pictures. */
void opening_setup_face_textures(void)
{
    SceneState *state;
    SceneCam *cam;
    int *shape_data;
    int height, width, i, j, id, work_top;
    SceneState *opening;
    char *files;
    MtxF *matrices, *pool;
    Model *model;
    char *pixels;
    unsigned short texture;

    if (0) { /* SHC regalloc barrier */
        *shape_data = 0;
        debug_print_stub(0, &cam, &state);
        opening->texture_total++;
    }
    for (;;) {
        break;
    }
    state = &g_opening_state;
    cam = state->cam;
    files = state->archive;
    if (0) { /* SHC regalloc barrier */
        {
            register int unused_word;
            unused_word = *shape_data;
            shape_data[2] = unused_word;
        }
        {
            int unused_word;
            unused_word = i;
            *shape_data = unused_word;
        }
        {
            int unused_word;
            unused_word = *shape_data;
            *shape_data = unused_word;
        }
        {
            int unused_word;
            unused_word = *shape_data;
            *shape_data = unused_word;
            *shape_data = unused_word;
        }
        {
            int unused_word;
            unused_word = i;
            *shape_data = unused_word;
        }
    }
    texture_free_all_pages(&g_system);
    g_scroll_plane = 150;
    /* The pictures; the wide ones follow the 21 tall ones in the archive. */
    for (i = 0; i < 6; i++) {
        if (i < 3) {
            width = 128;
            height = 256;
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
                    int unused_word;
                    unused_word = i;
                    *shape_data = unused_word;
                    *shape_data = unused_word;
                }
            }
        } else {
            width = 128;
            height = 256;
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
                int unused_word;
                unused_word = id;
                *shape_data = unused_word;
                *shape_data = unused_word;
                *shape_data = unused_word;
                *shape_data = unused_word;
                *shape_data = unused_word;
                *shape_data = unused_word;
                *shape_data = unused_word;
                *shape_data = unused_word;
            }
        }
        if (0) /* SHC regalloc barrier */
            state++;
        pixels = (char *)archive_get_entry(files, id);
        cam->image_data = pixels;
        pixels = cam->image_data;
        pixels += 544;
        texture = scroll_load_texture(width, height, SC_TEXTURE_PALETTE_8BIT, 1, pixels);
        state->tex[i] = texture;
        cam++;
    }
    if (0) /* SHC regalloc barrier */
        *shape_data = 256;
    /* The models, with all their matrices set to no movement. */
    for (i = 0; i < 2; i++) {
        shape_data = archive_get_entry(files, i + 42);
        if (0) /* SHC regalloc barrier */
            state++;
        opening = state;
        work_top = opening->work_top;
        if (0) { /* SHC regalloc barrier */
            work_top++;
            work_top++;
        }
        pool = g_opening_model_textures;
        pool += opening->texture_total;
        if (0) { /* SHC regalloc barrier */
            work_top++;
            if (files)
                ;
        }
        work_top = model_unpack_shape(&opening->model[i], work_top, shape_data, pool);
        opening->work_top = work_top;
        model = (Model *)opening->model[i];
        matrices = (MtxF *)model->mtx;
        for (j = 0; j < model->matrix_count; j++) {
            math_mtx_rot_zyx_bams(&matrices[j], 0, 0, 0);
            matrices[j].m30 = matrices[j].m31 = matrices[j].m32 = 0.0f;
            matrices[j].m03 = matrices[j].m13 = matrices[j].m23 = matrices[j].m33 = 1.0f;
        }
        if (0) /* SHC regalloc barrier */
            g_opening_model_textures->m00 = 0.0f;
        opening = state;
        opening->unk_07BC = *shape_data;
        opening->texture_counts[i] = 1;
        opening->nmtx[i] = model->matrix_count;
        opening->texture_total++;
    }
}

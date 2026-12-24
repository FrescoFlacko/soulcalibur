/* @unit 8c08ff20-8c0905e0 -round=zero -speed */
/* Opening demo: the banner that drifts towards the camera, and its plain backdrop. */
#include "game/demo_scene.h"
#include "game/sc_ui_defs.h"

#define BANNER_OFFSET 0xE190 /* the banner in the scene's work area */
#define SHEET_ROWS 30
#define SHEET_COLUMNS 40
#define SHEET_COLOR 0xFFFDFDFD
#define SAND_COLOR 0xFFEBAB4C

#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    int unk_00;
    unsigned int color;
    Vec4 pos; /* 0x08 */
    Vec4 out; /* 0x18, transformed */
    float u, v; /* 0x28 */
} Corner;

typedef struct {
    Mtx matrix;
    float x, y, z; /* 0x40 */
    float rx, ry, rz; /* 0x4C */
    int count; /* 0x58 */
    Corner corner[4]; /* 0x5C */
} Banner;

typedef struct {
    Mtx matrix;
    float x, y, z; /* 0x40 */
    float rx, ry, rz; /* 0x4C */
    float unk_58; /* 0x58 */
    int count; /* 0x5C */
    Corner corner[1200]; /* 0x60 */
} Grid;

typedef struct {
    int unk_00[2];
    unsigned int format;
    int unk_0C[4];
    unsigned int address; /* 0x1C */
    int unk_20[8];
} Texture; /* 0x40 bytes */

typedef struct {
    unsigned int cmd;
    float x, y, z;
    float u, v;
    unsigned int color;
    unsigned int offset;
} TaVertex;

typedef struct {
    float x, y, width, height, depth;
} Band;
typedef struct {
    unsigned int packed;
} PackedColor;

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)

extern unsigned int *g_vertex_buffer_desc;
extern Texture g_texture_table[];
extern Mtx g_view_matrix;
extern Band g_demo_gradient_box;
extern unsigned int g_demo_gradient_colors[4];
extern float rand_lfsr_unit(void);
extern int kmSetFogVertexColor(PackedColor color);
extern void math_mtx_rot_zyx(Mtx *matrix, float x, float y, float z);
extern void math_mtx_mul(Mtx *target, Mtx *left, Mtx *right);
extern void render_project_to_screen(Vec4 *in, Vec4 *out);
extern void render_gradient_box(Band *band, unsigned int *colours, int mode, int flags);

void demo_backdrop_init(void)
{
    SceneState *scene = &g_opening_state;
    int i;
    Banner *panel = (Banner *)(scene->work_area + BANNER_OFFSET);
    int j;
    int corners;
    Corner *vertex = panel->corner;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            vertex->pos.x = j * 7250.0f;
            vertex->pos.y = -(i * 3800.0f);
            vertex->pos.z = 0;
            vertex->pos.w = 1.0f;
            vertex->u = j * 1.0f;
            vertex->v = i * 1.0f;
            if (vertex->v >= 1.0f)
                vertex->v = 0.99f;
            vertex->color = -1;
            vertex++;
        }
    }
    panel->rx = 0.134f;
    panel->ry = 0;
    panel->rz = 0;
    panel->x = -3625.0f;
    panel->y = 2220.0f;
    panel->z = -3210.0f;
    corners = 4;
    panel->count = corners;
}

void demo_ripple_sheet_init(void)
{
    int count = 0;
    SceneState *scene = &g_opening_state;
    Grid *grid = (Grid *)scene->work_area;
    Corner *corner = grid->corner;
    int i, j, alpha;
    unsigned int color;
    PackedColor packed_color;

    for (i = 0; i < SHEET_ROWS; i++) {
        alpha = SC_COLOR_MAX_F - (float)i * (rand_lfsr_unit() + 11.0f);
        if (alpha > SC_COLOR_MAX)
            alpha = SC_COLOR_MAX;
        if (alpha <= 0)
            alpha = 0;
        if (i & 1)
            color = alpha << 24;
        for (j = 0, color = alpha << 24; j < SHEET_COLUMNS;) {
            corner->pos.x = j * 2.5f + (-29.9999981f);
            corner->pos.y = i * 4.0f + (-35.99999619f);
            corner->pos.z = 0.0f;
            corner->pos.w = 1.0f;
            corner->u = j * (4.5f / SHEET_COLUMNS);
            corner->v = i * (3.2f / SHEET_ROWS);
            corner->unk_00 = SHEET_COLOR;
            corner->color = color;
            j++;
            count++;
            corner++;
        }
    }
    grid->rx = 0.25f;
    grid->ry = 0.0f;
    grid->rz = 0.0f;
    grid->x = -25.0f;
    grid->y = 0.0f;
    grid->z = -16.0f;
    grid->count = count;
    grid->unk_58 = 0.0f;
    packed_color.packed = SAND_COLOR;
    kmSetFogVertexColor(packed_color);
    demo_backdrop_init();
}

/* Sends the banner to the graphics chip as a textured strip of four corners. It starts at frame 201 of the camera.
 * The lower two corners have an offset colour. */
void demo_backdrop_submit(void)
{
    SceneState *scene = &g_opening_state;
    Banner *banner = (Banner *)(scene->work_area + BANNER_OFFSET);
    register Corner *corner = banner->corner;
    Texture *texture = &g_texture_table[scene->tex[3]];
    unsigned int *write_place;
    int pad[1]; /* unused, but it has a stack slot */
    TaVertex *vertex;
    register unsigned int packet;
    unsigned int offset;

    if (scene->camera_frame < 201)
        return;
    write_place = g_vertex_buffer_desc;
    /* Write through the store queue at the end of the vertex buffer. */
    QACR0 = QACR1 = *write_place >> 24;
    packet = (*write_place & QUEUE_OFFSET) | STORE_QUEUE;
    ((unsigned int *)packet)[0] = 0x8080000E;
    ((unsigned int *)packet)[1] = SC_ISP_DEPTH_GREATER;
    ((unsigned int *)packet)[2] = 0x207020ED;
    ((unsigned int *)packet)[3] = (texture->address >> 3 & SC_TCW_ADDRESS) | texture->format;
    prefetch((void *)packet);
    packet += 32;
    /* The corners. */
    vertex = (TaVertex *)packet;
    (vertex + 1)->cmd = SC_TA_VERTEX;
    vertex->cmd = SC_TA_VERTEX;
    offset = 0;
    vertex->x = corner->out.x;
    vertex->y = corner->out.y;
    vertex->z = corner->out.z;
    vertex->u = corner->u;
    vertex->v = corner->v;
    vertex->color = corner->color;
    vertex->offset = offset;
    prefetch(vertex);
    corner++;
    vertex++;
    vertex->x = corner->out.x;
    vertex->y = corner->out.y;
    vertex->z = corner->out.z;
    vertex->u = corner->u;
    vertex->v = corner->v;
    vertex->color = corner->color;
    vertex->offset = offset;
    prefetch(vertex);
    corner++;
    vertex++;
    offset = 0xDF000000;
    vertex->x = corner->out.x;
    vertex->y = corner->out.y;
    vertex->z = corner->out.z;
    vertex->u = corner->u;
    vertex->v = corner->v;
    vertex->color = corner->color;
    vertex->offset = offset;
    prefetch(vertex);
    corner++;
    vertex++;
    vertex->cmd = SC_TA_VERTEX_END;
    vertex->x = corner->out.x;
    vertex->y = corner->out.y;
    vertex->z = corner->out.z;
    vertex->u = corner->u;
    vertex->v = corner->v;
    vertex->color = corner->color;
    vertex->offset = offset;
    prefetch(vertex);
    vertex++;
    packet = QUEUE_AREA;
    packet &= *write_place;
    vertex = (TaVertex *)((unsigned int)vertex & QUEUE_OFFSET);
    packet |= (unsigned int)vertex;
    *write_place = packet;
    while (0) /* SHC regalloc barrier */
        vertex->cmd = SC_TA_VERTEX;
}

void demo_backdrop_update(void)
{
    Task *task = g_task_current;
    SceneState *scene = &g_opening_state;
    Banner *banner = (Banner *)(scene->work_area + BANNER_OFFSET);
    Corner *corner = banner->corner;
    Mtx *matrix = &banner->matrix;
    Mtx view_world;
    Band *band;
    register int i;

    banner->z += 1.765f;
    banner->y += 0.22360679f;
    banner->rx -= 0.000002f;
    corner[0].pos.x -= 0.3f;
    corner[1].pos.x += 0.3f;
    math_mtx_rot_zyx(matrix, banner->rx, banner->ry, banner->rz);
    matrix->m30 = banner->x;
    matrix->m31 = banner->y;
    matrix->m32 = banner->z;
    math_mtx_mul(&view_world, &g_view_matrix, matrix);
    ld_ext((float(*)[4]) & view_world);
    for (i = 0; i < banner->count; i++) {
        render_project_to_screen(&corner->pos, &corner->out);
        corner++;
    }
    demo_backdrop_submit();
    band = &g_demo_gradient_box;
    band->x = 0.0f;
    band->y = 0.0f;
    band->depth = 0.0001f;
    band->width = SC_SCREEN_WIDTH_F;
    band->height = SC_SCREEN_HEIGHT_F;
    g_demo_gradient_colors[0] = SAND_COLOR;
    g_demo_gradient_colors[1] = SAND_COLOR;
    g_demo_gradient_colors[2] = SAND_COLOR;
    g_demo_gradient_colors[3] = SAND_COLOR;
    render_gradient_box(band, g_demo_gradient_colors, SC_LIST_OPAQUE, 0);
    if (scene->camera_frame > 1700)
        task_destroy(task, SC_TASK_END);
}

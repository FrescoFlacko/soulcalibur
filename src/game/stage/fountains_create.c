/* @unit 8c0804e0-8c081620 -round=zero -speed */
typedef struct { float x, y, z, w; } Vec4;
typedef struct { char pad_00[48]; int flags; } Image;
typedef struct { char *data; int count; int unk_08, unk_0C, unk_10; } Setup;
typedef struct { int unk_00[2]; int flags; int texture; } Look;
typedef struct {
    Image *image;                       /* 0x00 */
    int texture;
    char *small;                        /* 0x08 */
    int unk_0C[3];
    char *stream;                       /* 0x18 */
    int unk_1C[2];
    char *spray;
    unsigned parameter, isp, tsp, control, colour, offset;   /* 0x28 */
    int unk_40[2];
    char *ripple;                       /* 0x48 */
} Work;
typedef struct {
    int unk_00[3];
    float depth;                        /* 0x0C */
    float unk_10, angle, unk_18;
    Look *look;                         /* 0x1C */
    char points, unk_21, unk_22, unk_23;
    Vec4 *ring;                         /* 0x24 */
    void *colors;
    void *uvs;
    void *strip;                        /* 0x30 */
    float u, v;                         /* 0x34 */
    int unk_3C;
    float unk_40, unk_44, unk_48;
    unsigned colour;                    /* 0x4C */
    char *frames;                       /* 0x50 */
    float phase, rate;                  /* 0x54 */
    float glow;                         /* 0x5C */
    float size[2];                      /* 0x60 */
    int index;                          /* 0x68 */
} Ripple;
typedef struct {
    int unk_00[3];
    float depth;                        /* 0x0C */
    float unk_10, angle, unk_18;
    Look *look;                         /* 0x1C */
    char points, unk_21, unk_22, unk_23;
    Vec4 *ring;                         /* 0x24 */
    void *colors;
    void *uvs;
    void *strip;                        /* 0x30 */
    float u, v;                         /* 0x34 */
    int unk_3C;
    float unk_40, unk_44, unk_48;
    int unk_4C;
    char *frames;                       /* 0x50 */
    float frame, rate;                  /* 0x54 */
    char *uv;                           /* 0x5C */
    float scale;                        /* 0x60 */
    int sways;
} Stream;
typedef struct {
    int unk_00[8];
    float size, unk_24, unk_28, unk_2C, unk_30;     /* 0x20 */
    char kind, unk_35, unk_36, flip;
    short unk_38, frame;
    void *part;                          /* 0x3C */
    char *image;                        /* 0x40 */
    int index;                          /* 0x44 */
    struct { int parameter, isp; unsigned flags; int texture; unsigned colour; int offset, unk_18[2]; } sprite;    /* 0x48 */
    float unk_68, unk_6C, unk_70;
    float red, green, blue;              /* 0x74 */
    float bright;                       /* 0x80 */
    int unk_84[5];
    float angle;                        /* 0x98 */
    int unk_9C[4];
} FountainTop;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth;
    short id, life;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    float x, y, z, w;                   /* 0x20 */
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
typedef struct { char pad_000000[0x17AFE0]; char table[1]; } Net;

extern Net *g_work_ram;
extern Task *g_task_current;
extern Setup g_fountain_top_uv_sheet, g_fountain_top_alt_uv_sheet, g_fountain_stream_uv_sheet, g_fountain_spray_uv_sheet, g_fountain_ripple_uv_sheet;
extern int g_fountain_top_uv_sheet_count, g_fountain_top_alt_uv_sheet_count, g_fountain_stream_uv_sheet_count, g_fountain_spray_uv_sheet_count, g_fountain_ripple_uv_sheet_count;
extern Look g_fountain_ripple_ta_params, g_fountain_stream_ta_params;
extern Vec4 g_fountain_positions[4], g_fountain_upper_stream_positions[4], g_fountain_lower_stream_positions[4], g_fountain_upper_stream_points[], g_fountain_lower_stream_points[], g_fountain_stream_colors[];
extern float g_fountain_angles[4];
extern char g_fountain_ripple_strip[], g_fountain_ripple_uvs[], g_fountain_upper_stream_uvs[], g_fountain_lower_stream_uvs[], g_fountain_stream_strip[];
extern char k_task_name_fountain_view[], k_task_name_fountain_ripple[], k_task_name_fountain_top[], k_task_name_fountain_top_glow[], k_task_name_fountain_stream_up[], k_task_name_fountain_stream_down[];
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern int archive_get_entry(int file, int index), rand_lfsr(void), rand(void);
extern void texture_load_pal4(int file, int first, int kind, Work *image, char *table);
extern void palette_load(int palette, int first, int count, int mode);
extern void palette_set_brightness(int width, int from, int to);
extern void texture_build_glyph_uvs(Setup *setup, float width, float height);
extern float rand_lfsr_unit(void);
extern void fountain_view_task(void), fountain_ripple_update(void), fountain_top_update(void), fountain_top_glow_update(void), fountain_stream_update(void);
#define R() (rand() & 0x7fff)
#define ALIGN(p) ((char *)(((int)(p) + 31) & ~31))

char *fountains_create(char *mem, int file)
{
    Task *task, *t, *n;
    Work *w;
    char *p, *heap;
    int i, j;
    Vec4 *at, *end;
    float *angle;
    float size;

    task = task_create(8, 1, fountain_view_task, k_task_name_fountain_view);
    w = (Work *)(task + 1);
    texture_load_pal4(archive_get_entry(file, 1), 1, 19, w, g_work_ram->table);
    palette_load(archive_get_entry(file, 3), 320, 16, 0);
    palette_set_brightness(320, 16, 288);
    p = ALIGN(mem);
    mem = p + 512;
    g_fountain_top_uv_sheet_count = 32;
    g_fountain_top_uv_sheet.data = p;
    w->small = p;
    size = 512.0f;
    texture_build_glyph_uvs(&g_fountain_top_uv_sheet, size, size);
    p = ALIGN(mem);
    mem = p + 512;
    g_fountain_top_alt_uv_sheet_count = 32;
    g_fountain_top_alt_uv_sheet.data = p;
    w->small = p;
    texture_build_glyph_uvs(&g_fountain_top_alt_uv_sheet, 512.0f, 512.0f);
    p = ALIGN(mem);
    mem = p + 256;
    g_fountain_stream_uv_sheet_count = 16;
    g_fountain_stream_uv_sheet.data = p;
    w->stream = p;
    texture_build_glyph_uvs(&g_fountain_stream_uv_sheet, 512.0f, 512.0f);
    p = ALIGN(mem);
    mem = p + 144;
    g_fountain_spray_uv_sheet_count = 9;
    g_fountain_spray_uv_sheet.data = p;
    w->spray = p;
    texture_build_glyph_uvs(&g_fountain_spray_uv_sheet, 512.0f, 512.0f);
    w->parameter = 0xa0840009;
    w->isp = 0xcc000000;
    w->tsp = w->image->flags | 0x8491a0c0;
    w->control = (w->texture & 0xf81fffff) | 0x2800000;
    w->colour = 0xeeffffff;
    w->offset = 0;
    p = ALIGN(mem);
    heap = 256 + p;
    g_fountain_ripple_uv_sheet_count = 16;
    g_fountain_ripple_uv_sheet.data = p;
    w->ripple = p;
    texture_build_glyph_uvs(&g_fountain_ripple_uv_sheet, 512.0f, 512.0f);
    g_fountain_ripple_ta_params.flags = w->image->flags | 0x8491a0c0;
    g_fountain_ripple_ta_params.texture = w->texture;
    g_task_current = task;
    for (i = 0; i < 4; i++) {
        at = &g_fountain_positions[i];
        if (0) task->z = 0.22f; /* dead reference: orders the constants */
        for (j = 0; j < 2; j++) {
            Ripple *h;

            t = task_create(5, 1, fountain_ripple_update, k_task_name_fountain_ripple);
            h = (Ripple *)(t + 1);
            h->index = i;
            t->unk_3C = j;
            t->x = at->x;
            t->y = -1.53f;
            t->z = at->z;
            t->w = 1.0f;
            h->depth = 0.75f;
            h->unk_18 = 0.0f;
            h->unk_10 = 0.0f;
            h->angle = 0.0f;
            h->look = &g_fountain_ripple_ta_params;
            h->points = 24;
            h->unk_21 = 2;
            h->unk_22 = 2;
            h->ring = (Vec4 *)heap;
            heap = heap + 384;
            h->colors = 0;
            h->uvs = g_fountain_ripple_uvs;
            h->strip = g_fountain_ripple_strip;
            h->u = 0.0f;
            h->v = 0.0f;
            h->unk_40 = 1.0f;
            h->unk_44 = 1.0f;
            h->unk_48 = 1.0f;
            h->unk_23 = 0;
            h->colour = 0xffeefff0;
            h->frames = w->ripple;
            h->phase = 0.0f;
            h->rate = 0.22f;
            h->size[0] = 2.3f;
            h->size[1] = 2.1f;
            if (j != 0)
                h->glow = 0.4f;
            else
                h->glow = 0.0f;
            if (0) h->depth = 0.75f; /* dead reference: orders the constants */
        }
    }
    g_task_current = 0;
    at = g_fountain_positions;
    for (i = 0; i < 4; i++) {
        FountainTop *f, *g;
        int flags;

        g_task_current = task;
        t = task_create(1, 1, fountain_top_update, k_task_name_fountain_top);
        f = (FountainTop *)(t + 1);
        g_task_current = 0;
        *(Vec4 *)&t->x = *at;
        f->size = 737.99994f;
        f->unk_24 = 1.2f;
        f->unk_28 = 1.0f;
        f->unk_2C = 1.0f;
        f->unk_30 = 1.1f;
        f->kind = 2;
        f->unk_35 = 0;
        f->unk_36 = 1;
        f->flip = rand_lfsr() & 1;
        f->frame = 0;
        f->part = &f->sprite;
        f->image = w->small;
        f->index = i;
        f->unk_68 = rand_lfsr_unit() * 64.0f;
        f->unk_6C = 0.5f;
        f->unk_70 = rand_lfsr_unit();
        f->red = 245.0f;
        f->green = 169.0f;
        f->blue = 163.0f;
        f->bright = 160.0f;
        flags = 0xc000000;
        f->sprite.parameter = 0xa0840009;
        f->sprite.isp = 0xcc000000;
        flags = flags | w->image->flags | 0x91a0c0;
        f->sprite.flags = flags;
        f->sprite.texture = w->texture;
        f->sprite.colour = 0xff000000;
        f->sprite.offset = 0;
        g_task_current = t;
        n = task_create(1, 1, fountain_top_glow_update, k_task_name_fountain_top_glow);
        g = (FountainTop *)(n + 1);
        *(Vec4 *)&n->x = *at;
        *g = *f;
        g->unk_28 = 1.015f;
        g->unk_2C = 1.015f;
        g->unk_30 = 1.2f;
        g->red = 255.0f;
        g->green = 276.0f;
        g->blue = 286.0f;
        g->bright = 294.0f;
        flags = 0x84000000;
        g->part = &g->sprite;
        flags = flags | w->image->flags | 0x91a0c0;
        g->sprite.flags = flags;
        g->angle = g_fountain_angles[i] + -0.4f;
        g_task_current = 0;
        at++;
    }
    g_fountain_stream_ta_params.flags = w->image->flags | 0x849180c0;
    g_fountain_stream_ta_params.texture = w->texture;
    angle = g_fountain_angles;
    for (i = 0; i < 4; i++) {
        Stream *e;

        n = task_create(5, 1, fountain_stream_update, k_task_name_fountain_stream_up);
        e = (Stream *)(n + 1);
        n->x = g_fountain_upper_stream_positions[i].x;
        n->y = g_fountain_upper_stream_positions[i].y;
        n->z = g_fountain_upper_stream_positions[i].z;
        n->w = 1.0f;
        e->depth = 0.8f;
        e->unk_18 = 0.0f;
        e->unk_10 = 0.0f;
        e->angle = *angle++;
        e->look = &g_fountain_stream_ta_params;
        e->points = 10;
        e->unk_21 = 2;
        e->unk_22 = 2;
        e->ring = g_fountain_upper_stream_points;
        e->colors = (char *)g_fountain_stream_colors;
        e->uvs = g_fountain_upper_stream_uvs;
        e->strip = g_fountain_stream_strip;
        e->u = 0.0f;
        e->v = 0.0f;
        e->unk_40 = 1.0f;
        e->unk_44 = 1.0f;
        e->unk_48 = 1.0f;
        e->unk_23 = 1;
        e->frames = w->stream;
        e->frame = R() * (16.0f / 32767.0f);
        e->rate = 0.73f;
        e->uv = heap;
        e->scale = 1.03f;
        heap = heap + 40;
    }
    g_fountain_stream_ta_params.flags = w->image->flags | 0x849180c0;
    g_fountain_stream_ta_params.texture = w->texture;
    angle = g_fountain_angles;
    for (i = 0; i < 4; i++) {
        Stream *e;
        Vec4 *to, *from;

        n = task_create(5, 1, fountain_stream_update, k_task_name_fountain_stream_down);
        e = (Stream *)(1 + n);
        n->x = g_fountain_lower_stream_positions[i].x;
        n->z = g_fountain_lower_stream_positions[i].z;
        n->y = g_fountain_lower_stream_positions[i].y + -0.9f;
        e->unk_44 = 1.2f;
        n->w = 1.0f;
        e->sways = 1;
        e->depth = 0.8f;
        e->unk_18 = 0.0f;
        e->unk_10 = 0.0f;
        e->angle = *angle++;
        e->look = &g_fountain_stream_ta_params;
        e->points = 10;
        e->unk_21 = 2;
        e->unk_22 = 2;
        e->ring = (Vec4 *)heap;
        heap = heap + 160;
        from = g_fountain_lower_stream_points;
        to = e->ring;
        for (j = 0; j < 10; j++)
            *to++ = *from++;
        e->colors = (char *)g_fountain_stream_colors;
        e->uvs = g_fountain_lower_stream_uvs;
        e->strip = g_fountain_stream_strip;
        e->u = 0.0f;
        e->v = 0.0f;
        e->unk_40 = 1.0f;
        e->unk_48 = 1.0f;
        e->unk_23 = 1;
        e->frames = w->stream;
        e->frame = (16.0f / 32767.0f) * R();
        e->rate = 0.68f;
        e->uv = heap;
        heap = heap + 40;
        e->scale = 1.02f;
    }
    return heap;
}

/* @unit 8c0da9c0-8c0db380 -round=zero -speed */
#include "game/opening_setup.h"

extern char g_opening_sophitia_frame_task_name[];
void opening_draw_sophitia_frame_task(void);

typedef struct {
    char ch[64];
    char color[64];
} TextRow;

typedef struct {
    char pad_000[0x3B0];
    int width[256];
} Glyphs;

void opening_init_sophitia_frame_scene(void)
{
    SceneState *s = &g_opening_state;
    SceneCam *cam = &s->cam[0];
    char *p = cam->image_data;
    Task *n;

    palette_load(p + 20, 256, 256, 0x18000);
    n = task_create(0, 1, opening_draw_sophitia_frame_task, g_opening_sophitia_frame_task_name);
}

void opening_draw_sophitia_frame_task(void)
{
    SceneState *s = &g_opening_state;
    Quad quad;
    Sprite sprite;
    Sprite *p;
    int j;
    int sel = 0;
    Quad *q = &quad;
    int i;

    q->x = 0.0f;
    q->y = 0.0f;
    q->z = 3.0f;
    q->w = 640.0f;
    q->h = 480.0f;
    q->u = 256;
    q->v = 256;
    q->tex = (float)s->tex[0];
    q->palette = 16;
    q->brightness = 1.0f;
    q->alpha = -48;
    q->rotation = 0;
    render_draw_palette_sprite(q);
    for (i = 0; i < 8; i++) {
        sel = sel == 1 ? 0 : 1;
        for (j = 0; j < 10; j++) {
            sel = sel == 1 ? 0 : 1;
            p = &sprite;
            p->x = j * 64.0f;
            p->y = i * 64.0f;
            p->z = 0.001f;
            p->w = 64.0f;
            p->h = 64.0f;
            p->tex = (float)s->tex[sel + 1];
            p->rotation = 0;
            p->alpha = -1;
            p->u = 64;
            p->v = 64;
            p->brightness = 1.0f;
            render_draw_sprite(p);
        }
    }
}

void opening_draw_mitsurugi_background_task(void)
{
    Task *t;
    TextRow *text;
    SceneState *s;
    Sprite g;
    Sprite *p;
    float y, left, scroll;
    int row, col, i, n, c;

    t = g_task_current;
    text = (TextRow *)g_task_current_work;
    s = &g_opening_state;
    n = 0;
    scroll = (unsigned int)t->frames * 8.8f;
    for (row = 0; row < 5; row++) {
        col = 0;
        y = row * 86.0f + 15.0f;
        for (; col < 5; col++) {
            left = col * 65.0f;
            for (i = 0; i < 2485; i += 355) {
                float x;
                c = text->ch[n];
                x = left - i + scroll + 30.0f;
                if (x > -100.0f && x < 640.0f) {
                    p = &g;
                    p->x = x;
                    p->y = y;
                    p->z = 0.001f;
                    p->w = 60.0f;
                    p->h = 81.0f;
                    p->tex = ((Glyphs *)s)->width[c];
                    p->rotation = text->color[n];
                    p->alpha = 0xFF;
                    p->u = 64;
                    p->v = 64;
                    p->brightness = 1.0f;
                    render_draw_sprite(p);
                    p->x = x;
                    p->y = y;
                    p->z = 3.0f;
                    p->w = 60.0f;
                    p->h = 81.0f;
                    p->tex = ((Glyphs *)s)->width[c];
                    p->rotation = text->color[n];
                    p->alpha = 0x80;
                    p->u = 64;
                    p->v = 64;
                    p->brightness = 1.0f;
                    render_draw_sprite(p);
                }
                if (0) /* SHC regalloc barrier */
                    debug_print_stub(0, i, i);
                n++;
                if (n > 63)
                    n = 0;
            }
        }
    }
    t->frames++;
    if (0) /* SHC regalloc barrier */
        debug_print_stub(0, 60.0f, 1.0f, 1.0f);
}

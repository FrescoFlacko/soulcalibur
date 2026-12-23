/* @unit 8c0de940-8c0debc0 -round=zero -speed */
typedef struct {
    float x, y, z;
    float w, h;
    float tex;
    int tex_w;
    int tex_h;
    float brightness;
    float u;
    float v;
    float u_size;
    float v_size;
    char alpha;
} Sprite;

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef struct {
    char pad_000[0x3B0];
    int tex0;
    int tex1;
    int tex2;
    int tex3;
} SceneTextures;

extern SceneTextures g_opening_state;
extern Box g_opening_gradient_box;
extern unsigned int g_opening_gradient_colors[4];
extern void render_draw_sprite_uv(Sprite *s);
extern void render_gradient_box(Box *box, unsigned int *color, int a, int b);

void opening_draw_fight_faceoff_background(int t)
{
    Sprite s;
    SceneTextures *g = &g_opening_state;
    Sprite *p = &s;

    if (t <= 17) {
        p->x = 0.0f;
        p->y = 0.0f;
        p->z = 0.001f;
        p->w = 640.0f;
        p->h = 480.0f;
        p->tex_w = 256;
        p->tex_h = 256;
        p->tex = g->tex2;
        p->brightness = 1.0f;
        p->alpha = -1;
        p->u = 0.0f;
        p->u_size = 0.5f;
        p->v = 0.5f;
        p->v_size = 1.0f;
        render_draw_sprite_uv(p);
    }
    if (t > 17 && t <= 33) {
        p->x = 0.0f;
        p->y = 0.0f;
        p->z = 0.001f;
        p->w = 640.0f;
        p->h = 480.0f;
        p->tex_w = 256;
        p->tex_h = 256;
        p->tex = g->tex0;
        p->brightness = 1.0f;
        p->alpha = -1;
        p->u = 0.0f;
        p->u_size = 1.0f;
        p->v = 0.6f;
        p->v_size = 0.8f;
        render_draw_sprite_uv(p);
    }
    if (t > 33 && t <= 114) {
        p->x = 0.0f;
        p->y = 0.0f;
        p->z = 0.001f;
        p->w = 640.0f;
        p->h = 480.0f;
        p->tex_w = 256;
        p->tex_h = 256;
        p->tex = g->tex0;
        p->brightness = 1.0f;
        p->alpha = -1;
        p->u = 0.0f;
        p->u_size = 1.0f;
        p->v = 0.0f;
        p->v_size = 0.5f;
        render_draw_sprite_uv(p);
    }
    if (t > 114) {
        p->x = 0.0f;
        p->y = 0.0f;
        p->z = 0.001f;
        p->w = 640.0f;
        p->h = 326.0f;
        p->tex_w = 256;
        p->tex_h = 256;
        p->tex = g->tex3;
        p->brightness = 1.0f;
        p->alpha = -1;
        p->u = 0.0f;
        p->u_size = 1.0f;
        p->v = 0.0f;
        p->v_size = 1.0f;
        render_draw_sprite_uv(p);
        {
        Box *q = &g_opening_gradient_box;
        q->x = 0.0f;
        q->y = 0.0f;
        q->z = 0.002f;
        q->w = 640.0f;
        q->h = 150.0f;
        g_opening_gradient_colors[0] = 0xFF000000;
        g_opening_gradient_colors[1] = 0xFF000000;
        g_opening_gradient_colors[2] = 0xFF000000;
        g_opening_gradient_colors[3] = 0xFF000000;
        render_gradient_box(q, g_opening_gradient_colors, 0, 1);
        }
        {
        Box *q = &g_opening_gradient_box;
        q->x = 0.0f;
        q->y = 326.0f;
        q->z = 100.001f;
        q->w = 640.0f;
        q->h = 200.0f;
        g_opening_gradient_colors[0] = 0xFF000000;
        g_opening_gradient_colors[1] = 0xFF000000;
        g_opening_gradient_colors[2] = 0xFF000000;
        g_opening_gradient_colors[3] = 0xFF000000;
        render_gradient_box(q, g_opening_gradient_colors, 0, 1);
        }
    }
}

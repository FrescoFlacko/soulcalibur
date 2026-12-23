/* @unit 8c0de720-8c0de8c0 -round=zero -speed */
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
    char pad_000[0x3B0];
    int tex0;
} SceneTextures;

extern SceneTextures g_opening_state;
extern void render_draw_sprite_uv(Sprite *s);

void opening_draw_fight_stance_background(int t)
{
    Sprite s;
    SceneTextures *g = &g_opening_state;
    Sprite *p = &s;

    if (t <= 169) {
        p->x = 0.0f - t * 3.5f;
        p->y = 0.0f;
        p->z = 0.001f;
        p->w = 1280.0f;
        p->h = 640.0f;
        p->tex_w = 256;
        p->tex_h = 256;
        p->tex = g->tex0;
        p->brightness = 1.0f;
        p->alpha = -1;
        p->u = 0.0f;
        p->u_size = 1.0f;
        p->v = 0.5f;
        p->v_size = 1.0f;
        render_draw_sprite_uv(p);
    }
    if (t > 169 && t <= 182) {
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
        p->v = 0.2f;
        p->v_size = 0.8f;
        render_draw_sprite_uv(p);
    }
    if (t > 182) {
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
        p->u = 0.3f;
        p->u_size = 0.7f;
        p->v = 0.3f;
        p->v_size = 0.7f;
        render_draw_sprite_uv(p);
    }
}

/* @unit 8c08f2a0-8c08f540 -round=zero -speed */
/* Opening demo: a curtain of light, then the glow in a fighter's hand. */
#include "game/stage_task.h"
#include "game/sc_ui_defs.h"

#define BACKDROP_DEPTH 0.001f /* behind everything else */

typedef struct {
    float x, y, z, w;
} Point;
typedef struct {
    float m[4][4];
} Joint;

typedef struct {
    Point pos;
    float size; /* 0x10 */
    union {
        unsigned int color; /* 0x14 */
        unsigned char part[4];
    } u;
} Glow;

typedef struct {
    float x, y, z, width, height, texture;
    int texture_width, texture_height;
    float unk_20, u, v, u_width, v_height;
    signed char alpha;
} Sprite;

typedef struct {
    char unk_000[944];
    int texture;
} Texture;

typedef struct {
    Joint joint[96], hand; /* 0x1800 */
} Pose;

typedef struct {
    Pose *joints;
    char unk_0004[17884 - 4];
} Model;

extern Task *g_task_current;
extern char *g_task_current_work;
extern Texture g_opening_state;
extern Model g_fighter_model_bones[];
extern void render_draw_sprite_uv(Sprite *sprite, Texture *texture);
extern void render_glow_disc(Glow *glow, float size, unsigned int color);

/* A curtain of light slides over the screen; at frame 302 a glow starts at the player's hand,
 * grows, brightens until frame 316 and then fades. */
void demo_light_curtain_glow_update(void)
{
    Task *task = g_task_current;
    Glow *glow = (Glow *)g_task_current_work;
    Texture *texture = &g_opening_state;
    Task *parent = task->parent;
    int *player = (int *)(parent + 1);
    Sprite sprite;
    Sprite *quad = &sprite;
    Point point;
    float elapsed, w, y, k;
    float speed;
    int time, fading, since_start, alpha;
    unsigned int now;

    y = parent->pos_w; /* unused, but the original reads it */
    task->pos_w -= 0.0035f;
    if (task->pos_w < 0.34999997f)
        task->pos_w = 0.34999997f;
    speed = task->pos_w;
    task->pos.y -= speed;
    y = task->pos.y;
    elapsed = (unsigned int)task->frames;
    w = elapsed * 0.15f + (elapsed + 1.0f) * elapsed * 0.00088f;
    quad->x = -w;
    quad->y = y;
    quad->z = BACKDROP_DEPTH;
    quad->width = w * 2.0f + SC_SCREEN_WIDTH_F;
    quad->height = 900.0f;
    quad->texture_width = 256;
    quad->texture_height = 256;
    quad->texture = texture->texture;
    quad->unk_20 = 1.0f;
    quad->alpha = -1;
    quad->u = 0.0f;
    quad->u_width = 1.0f;
    quad->v = 0.0f;
    quad->v_height = 1.0f;
    render_draw_sprite_uv(quad, texture);
    task->frames++;
    now = task->frames;
    if (now >= 302 && now <= 330) {
        time = task->frames;
        if (time > 316) {
            time -= time - 316; /* hold at the peak */
            fading = 1;
        } else
            fading = 0;
        if (time == 302) {
            ld_ext((float(*)[4]) & g_fighter_model_bones[*player].joints->hand);
            point.x = 0.5f;
            point.y = point.z = 0.0f;
            point.w = 1.0f;
            ftrv((float *)&point, (float *)&glow->pos);
            glow->pos.w = 1.0f;
            glow->u.color = 0x00E8E8FF;
        }
        since_start = time - 302;
        glow->size += (since_start * 20 + 100) * 0.615f;
        alpha = glow->u.part[3];
        k = since_start * 0.4f;
        k = k * k;
        if (!fading) {
            alpha += k + 11.0f;
            if (alpha > SC_COLOR_MAX)
                alpha = SC_COLOR_MAX;
        } else {
            alpha -= k + 11.0f;
            if (alpha < 0)
                alpha = 0;
        }
        glow->u.part[3] = alpha;
        if (alpha)
            render_glow_disc(glow, -glow->size, glow->u.color);
    }
}

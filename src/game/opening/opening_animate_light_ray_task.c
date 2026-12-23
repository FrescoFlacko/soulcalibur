/* @unit 8c0db600-8c0db6e0 -round=zero -speed */
#include "game/opening_scene.h"

typedef struct {
    char pad_00[8];
    float rot_z;
    char pad_0C[0x18 - 0x0C];
    unsigned char blue, green, red, alpha;
    unsigned char offset_blue, offset_green, offset_red, offset_alpha;
    char pad_20[0x98 - 0x20];
    float phase;
    char pad_9C[0xAC - 0x9C];
    float spin;
} GlowWork;

void opening_animate_light_ray_task(void)
{
    Task *t = g_task_current;
    GlowWork *w = (GlowWork *)g_task_current_work;

    if ((unsigned int)t->frames < 5) {
    }
    w->rot_z += w->spin;
    w->alpha = (int)(math_sin_turns((unsigned int)t->frames * 0.5f / (unsigned int)t->param) * 206.0f);
    w->red = w->green = w->blue = 255;
    w->offset_alpha = w->offset_red = w->offset_green = w->offset_blue = 0;
    t->frames++;
    if ((unsigned int)t->param < (unsigned int)t->frames)
        task_destroy(t, 0);
}

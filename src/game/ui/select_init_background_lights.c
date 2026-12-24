/* @unit 8c0e6780-8c0e6880 -round=zero -speed */
/* Character select: start values of the three lights in the background. */
#include "game/opening_setup.h"

typedef struct {
    float x, y, z, dx, dy, dz, power;
    int a, b, c;
    int da, db, dc;
} BackgroundLight;

typedef struct {
    char unk_000[1988];
    BackgroundLight lights[3];
} SelectScene;

extern SelectScene g_mode_work;
extern int rand(void);

void select_init_background_lights(void)
{
    BackgroundLight *background_light;
    unsigned int i;

    for (i = 0; i < 3; i++) {
        background_light = &g_mode_work.lights[i];
        background_light->x = 0.0f;
        background_light->y = 40.0f;
        background_light->z = 330.0f;
        background_light->dx = 4.0f;
        background_light->dy = 4.0f;
        background_light->dz = 2.0f;
        background_light->power = 1.2f;
        background_light->a = rand();
        background_light->b = rand();
        background_light->c = rand();
        background_light->db = rand() % 40 + 200;
        background_light->da = rand() % 40 + 150;
        background_light->dc = rand() % 40 + 180;
    }
}

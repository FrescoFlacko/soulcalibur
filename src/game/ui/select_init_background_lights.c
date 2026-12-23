/* @unit 8c0e6780-8c0e6880 -round=zero -speed */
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
    BackgroundLight *p;
    unsigned int i;

    for (i = 0; i < 3; i++) {
        p = &g_mode_work.lights[i];
        p->x = 0.0f;
        p->y = 40.0f;
        p->z = 330.0f;
        p->dx = 4.0f;
        p->dy = 4.0f;
        p->dz = 2.0f;
        p->power = 1.2f;
        p->a = rand();
        p->b = rand();
        p->c = rand();
        p->db = rand() % 40 + 200;
        p->da = rand() % 40 + 150;
        p->dc = rand() % 40 + 180;
    }
}

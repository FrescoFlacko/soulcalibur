/* @unit 8c0e6660-8c0e6780 -round=zero -speed */
/* Character select: builds the mesh in the background. */
#include "game/raw_access.h"

typedef struct {
    float x, y, z;
    float nx, ny, nz;
    unsigned int color;
    float u, v;
    int pad;
} Vtx;

typedef struct {
    float x, y, z, w;
    float px, pz;
    float unk_18;
    Vtx *vtx;
    char unk_20[0x60 - 0x20];
} Grid;

typedef struct {
    char unk_000[0x704];
    Grid grid[2];
} Stage;

extern Stage g_mode_work;

int select_init_background_mesh(Vtx *v)
{
    int i, j, k;
    float x;
    int count = 2;
    int bytes = 0;
    float dx = 75.0f;
    float dz = 75.0f;
    Stage *stage = &g_mode_work;
    float step = 100.0f;
    float far = 1000.0f;

    for (i = 0; i < count; i++) {
        Grid *grid = &stage->grid[i];

        grid->x = 0.0f;
        grid->y = 0.0f;
        grid->z = 0.0f;
        grid->w = 0.0f;
        x = far;
        grid->px = 50.0f - i * step;
        grid->pz = x;
        grid->vtx = v;
        grid->unk_18 = 0.0f;
        for (j = 0; j < 40; j++) {
            for (k = 0; k < 40; k++) {
                v->x = k * dx - 1500.0f;
                v->y = 0.0f;
                v->z = -1500.0f + j * dz;
                v->u = v->x / 600.0f;
                v->v = v->z / 600.0f;
                v->nx = 1.0f;
                bytes += sizeof(Vtx);
                v++;
            }
        }
    }
    if (0) /* compiled out; keeps the size counter in its register */
        bytes = 0;
    return bytes;
}

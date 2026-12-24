/* @unit 8c0da720-8c0da9c0 -round=zero -speed */
/* Opening: lets puffs of smoke out at one side of the screen. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

#define RANDF ((rand() & 0x7FFF) * (1.0f / 32767.0f))

typedef struct {
    char pad_00[0x0C];
    int w, h;
    char pad_14[0x1C - 0x14];
    unsigned int addr;
    char pad_20[0x28 - 0x20];
} TexInfo;

typedef struct {
    char pad_00[0x20];
    float x, y, w, h;
    float scale;
    char image, reload, low, turn;
    char wide;
    unsigned int *head;
    unsigned char *uv;
    unsigned int parameter, isp, tsp, texture;
    unsigned int color;
    int offset_color;
    char pad_5C[0x64 - 0x5C];
    float unk_64, unk_68, unk_6C;
    float frame_time, frame_step, unk_78, dx;
    float dy;
    short unk_84;
} SmokeWork;

typedef struct {
    char pad_00[0x20];
    float x, y, z;
    float pos_w;
    char pad_30[0x38 - 0x30];
    int side;
    int frames;
    SmokeWork w;
} SmokeTask;

extern unsigned char g_dust_images[];
extern TexInfo g_effect_textures[];
extern char g_opening_smoke_puff_task_name[];
extern int rand(void);
extern float rand_lfsr_unit(void);
extern float rand_lcg_unit(void);
extern unsigned int texture_get_size_code(int n);
extern void opening_animate_smoke_task(void);

void opening_emit_smoke_task(void)
{
    SmokeTask *emitter = (SmokeTask *)g_task_current;
    unsigned char *ids;
    TexInfo *texture_info;
    int side;
    unsigned int tsp;
    unsigned int tcw;
    int i;
    side = emitter->side;
    ids = g_dust_images;
    texture_info = &g_effect_textures[*ids];
    tsp = texture_get_size_code(texture_info->w) << 3 | texture_get_size_code(texture_info->h) |
          0x0C91A0C0;
    tcw = (texture_info->addr >> 3 & SC_TCW_ADDRESS) | SC_TCW_PALETTE_4BIT;
    if (0)
        debug_print_stub(0, tcw); /* SHC regalloc barrier */
    for (i = 0; i < 3; i++) {
        SmokeTask *puff = (SmokeTask *)task_create(
            SC_TASK_KIND_SPRITE_3, 1, opening_animate_smoke_task, g_opening_smoke_puff_task_name);

        if (puff) {
            SmokeWork *w = &puff->w;
            float unused_frame;

            puff->x = emitter->x + (rand_lfsr_unit() - 0.5f) * 60.0f;

            puff->y = emitter->y + (rand_lfsr_unit() - 0.5f) * 20.0f;
            puff->z = emitter->z + (RANDF - 0.5f) * 1.0f;
            puff->pos_w = 1.0f;
            w->x = w->y = 245.99997f;
            w->w = 0.1f;
            w->h = 0.1f;
            w->scale = 1.5f;
            w->image = 2;
            w->turn = 0;
            w->wide = 1;
            w->head = &w->parameter;
            w->uv = g_dust_images;
            w->frame_time = 0.0f;
            w->frame_step = rand_lfsr_unit() * 0.25f + 0.25f;
            w->unk_78 = RANDF * 0.2f + 0.05f;
            w->unk_64 = (rand_lcg_unit() - 0.5f) * 0.7f;
            w->unk_68 = (RANDF - 0.7f) * 0.3f;
            w->unk_6C = (rand_lfsr_unit() - 0.5f) * 0.7f;
            w->parameter = SC_PCW_SPRITE;
            w->isp = 0x8A400000;
            w->tsp = tsp;
            w->texture = tcw;
            w->color = 0xFF334455;
            w->offset_color = 0;
            w->unk_84 = 0;
            if (side == 0)
                w->dx = rand_lfsr_unit() * 16.0f;
            else
                w->dx = -(rand_lfsr_unit() * 16.0f);
            w->dy = -(RANDF * 4.4f);
        } else
            i = 3;
    }
}

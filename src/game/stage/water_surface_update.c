/* @unit 8c079400-8c079680 -round=zero -speed */
/* An animated water surface. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    char unk_00[28];
    unsigned address;
    char unk_20[32];
} Texture;
typedef struct {
    int unk_00, unk_04, tsp;
    unsigned texture;
    float u, v;
    int unk_18;
    float m[12];
    float x, y, z;
} Sheet;
typedef struct {
    Texture *frames;
    Sheet *sheet;
    int count;
    float du, dv, time, step;
    int unk_1C;
    float base_y, unk_24, size, phase, rate, range;
    Vec3 rot;
    int kind, tsp, unk_4C;
    float wave;
} Film;
extern Film *g_task_current_work;
extern int rand(void);
extern float rand_lfsr_unit(void), math_floor(float), math_sin_turns(float);
extern void math_mtx_rot_zyx(float *, float, float, float);

#define FILM_WAVE_STEP_RANGE 3.0518508e-07f
#define FILM_WAVE_STEP_LEAST 0.0003f
#define ROT_Y_SWAY 0.0001f
#define WATER_SURFACE_FILM_WAVE_STEP_RANGE 3.0518508e-09f
#define WATER_SURFACE_FILM_WAVE_STEP_LEAST 0.00005f

/* Plays the frames of a texture on a sheet that turns, scrolls and pulses. */
void water_surface_update(void)
{
    Film *film = g_task_current_work;
    Sheet *sheet;
    Texture *frame;
    float time, step, scroll, phase, range;
    int frame_no;
    time = film->time;
    step = film->step;
    time += step;
    frame_no = (int)time;
    if (step > 0.0f) {
        if (frame_no >= film->count) {
            frame_no = 0;
            time -= (float)film->count;
        }
    } else if (time < 0.0f) {
        int count = film->count;
        time += (float)count;
        frame_no = count - 1;
    }
    film->time = time;
    sheet = film->sheet;
    switch (film->kind) {
    case 1:
        if (frame_no & 1)
            sheet->u = 0.5f;
        else
            sheet->u = 0.0f;
        sheet->v = 0.0f;
        frame_no >>= 1;
        film->wave += (float)(rand() & SC_RAND_MAX) * FILM_WAVE_STEP_RANGE + FILM_WAVE_STEP_LEAST;
        film->wave -= math_floor(film->wave);
        film->rot.y = math_sin_turns(film->wave) * ROT_Y_SWAY;
        break;
    case 2:
        film->wave -= (float)(rand() & SC_RAND_MAX) * WATER_SURFACE_FILM_WAVE_STEP_RANGE +
                      WATER_SURFACE_FILM_WAVE_STEP_LEAST;
        film->wave -= math_floor(film->wave);
        film->rot.y = film->wave;
    case 0:
        scroll = sheet->u;
        scroll += film->du;
        if (scroll > 2.0f)
            scroll -= 1.0f;
        else if (scroll < 0.0f)
            scroll += 2.0f;
        sheet->u = scroll;
        scroll = sheet->v;
        scroll += film->dv;
        if (scroll > 2.0f)
            scroll -= 1.0f;
        else if (scroll < 0.0f)
            scroll += 2.0f;
        sheet->v = scroll;
        break;
    }
    frame = &film->frames[frame_no];
    sheet->texture = (frame->address >> 3 & SC_PVR_TEXTURE_ADDRESS) | 0xab000000;
    phase = film->phase;
    phase += rand_lfsr_unit() * film->rate;
    film->phase = phase;
    range = film->range;
    sheet->y = film->size = film->base_y - range + math_sin_turns(phase) * range;
    sheet->x = 0.0f;
    sheet->z = 0.0f;
    math_mtx_rot_zyx(sheet->m, film->rot.x, film->rot.y, film->rot.z);
    sheet->tsp = film->tsp;
}

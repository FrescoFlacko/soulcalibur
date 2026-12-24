/* @unit 8c0afc60-8c0afde0 -round=zero -speed */
/* Starts the shock wave of a hit; strong hits have their own pictures. */

typedef struct {
    float x, y, z;
} Vec3;
typedef struct {
    float m[3][4];
    float x, y, z, w;
} Mtx;
typedef struct {
    int unk_00[2];
    int flags;
} Unk;
typedef struct Fighter {
    char unk_0000[0x5BA4];
    int unk_5BA4[4];
    Vec3 pos;
} Fighter;

typedef struct {
    Fighter *fighter;
    int priority;
    int unk_08;
    int unk_0C[4];
    Mtx matrix; /* 0x1C */
    Mtx second; /* 0x5C */
    int color; /* 0x9C */
    int color_step;
    void *texture;
    int flat;
} Wave;

extern Wave *effect_alloc(int type);
extern void math_mtx_rot_zyx(Mtx *matrix, float x, float y, float z);
extern void math_matrix_scale_axes(Mtx *matrix, Vec3 *scale);
extern void math_mtx_set_scale(Mtx *matrix, float scale);
extern Vec3 g_effect_scratch_vec[];
extern char g_shock_wave_images_flat[], g_shock_wave_images_weak[], g_shock_wave_images_strong[];

#define AT(type, p, offset) (*(type *)((char *)(p) + (offset)))

void effect_start_shock_wave(Fighter *fighter, Vec3 *place, int angle, float size)
{
    Wave *wave = effect_alloc(5);
    int state_offset = 23864;
    register Vec3 *scale;
    register Mtx *matrix;
    register Vec3 *base;

    Mtx *second;

    if (wave) {
        base = (Vec3 *)((char *)fighter + 23460);
        base = (Vec3 *)((char *)base + 16);
        wave->fighter = fighter;
        matrix = &wave->matrix;
        wave->priority = 24;
        wave->unk_08 = angle;
        math_mtx_rot_zyx(matrix, base->x, base->y, base->z);
        scale = g_effect_scratch_vec;
        if (AT(int, AT(char *, fighter, state_offset), 32236) & 16) {
            scale->x = size * 4.0f;
            scale->y = scale->z = 0.064f;
            wave->flat = 1;
            wave->texture = g_shock_wave_images_flat;
        } else {
            scale->x = size;
            scale->y = scale->z = size * 2.0f;
            wave->flat = 0;
            if (AT(int, fighter, 30828) < 7)
                wave->texture = g_shock_wave_images_weak;
            else
                wave->texture = g_shock_wave_images_strong;
        }
        math_matrix_scale_axes(matrix, scale);
        matrix->x = place->x;
        matrix->y = place->y;
        matrix->z = place->z;
        matrix->w = 1.0f;
        second = &wave->second;
        math_mtx_set_scale(second, 1.0f);
        wave->color = 0xFE000;
        wave->color_step = 0xA955;
    }
}

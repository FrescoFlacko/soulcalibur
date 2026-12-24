/* @unit 8c07dd20-8c07ea60 @fill NOP -round=zero -speed */
/* A flake of snow: it drifts with the wind and meets the fighters. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    char unk_00[0x17afe0];
    char table[4];
} Game;

typedef struct {
    int unk_00[5];
    unsigned short clut[16]; /* 0x14 */
    int unk_34[2];
    short width, height; /* 0x3C */
    unsigned short pixels[1]; /* 0x40 */
} PaletteImage;

typedef struct {
    int unk_00[4];
    short width, height; /* 0x10 */
    unsigned short pixels[1]; /* 0x14 */
} OutImg;

typedef struct {
    int unk_00[7];
    unsigned address; /* 0x1C */
    int unk_20[8];
} Image;

typedef struct {
    Image *image;
    unsigned ta3;
} Pair;

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos; /* 0x20 */
    int unk_30, unk_34;
    unsigned turn_counter; /* 0x38 */
    int unk_3C;
} Task;

typedef struct {
    char unk_00[252];
    int way;
} DropTask;

typedef struct {
    int unk_00[7];
    unsigned life; /* 0x1C */
    float chance, height; /* 0x20 */
    int unk_28[2];
    float low[2], high[2]; /* 0x30 */
} Source;

typedef struct {
    Task task;
    Source work[1];
} Parent;

typedef struct {
    int ta[4];
    union {
        unsigned all;
        struct {
            unsigned char b, g, r, a;
        } part;
    } color;
} Look;

typedef struct {
    float view[3]; /* 0x00 */
    int unk_0C[7];
    float sx, sy, sz; /* 0x28 */
    char mode, unk_35, unk_36;
    unsigned char turn; /* 0x37 */
    short unk_38, frame;
    Look *look; /* 0x3C */
    int *uv; /* 0x40 */
    unsigned rest; /* 0x44 */
    unsigned age; /* 0x48 */
    int unk_4C;
    float dx, dy, dz; /* 0x50 */
    int unk_5C;
    unsigned color; /* 0x60 */
    float drift_phase_x, drift_phase_z; /* 0x64 */
} Drop;

typedef struct {
    float xx, xy, xz, xw, yx, yy, yz, yw, zx, zy, zz, zw, x, y, z, w;
} Place;

typedef struct {
    int index;
    float depth;
    int unk_08[2];
} Hit;

typedef struct {
    int active;
    char unk_04[0x86d8];
} Player;

typedef struct {
    Place *bones;
    char unk_04[17880];
} Body;

typedef struct {
    char unk_0000[0x414];
    float wind_x, wind_y, wind_z;
    char unk_0420[0x86dc - 0x420];
} Mover;

extern Game *g_work_ram;
extern Image g_texture_table[];
extern Task *g_task_current;
extern Drop *g_task_current_work;
extern int g_task_prewarming;
extern int g_system_demo_kind;
extern Vec3 g_wind_vector;
extern Body g_fighter_model_bones[2];
extern Player g_fighters_active[2];
extern Hit g_particle_hit_spheres[];
extern Mover g_fighters[2];

extern int lz_decompress(int file, PaletteImage *dst);
extern unsigned short scroll_load_texture(int w, int h, int fmt, int flags, unsigned short *pixels);
extern int rand_lfsr(void), syTmrGenGetCount(void), rand(void);
extern float rand_lfsr_unit(void), math_floor(float), math_hypot_2d(float, float);
extern int math_point_in_cylinder(float *at, float *point, float radius, float low, float high);
extern float math_distance_3d(float *, float *);
extern int ring_is_outside(float x, float z);
extern void task_destroy(Task *, int);

#define MILLI(n) ((n)*0.001f)

/* Conversion of the palette: five bits for each colour, four bits in the result. */
#define COLOR_555_BITS 0x7fff
#define COLOR_5_BITS 31
#define BLUE_SHIFT 10
#define GREEN_SHIFT 5
#define ALPHA_4444_SHIFT 12
#define BLUE_4444_SHIFT 8
#define GREEN_4444_SHIFT 4
#define PIXEL_BITS 15

#define PALETTE_COLORS 16
#define FIGHTER_REACH_DEMO 1.9f
#define FIGHTER_REACH 1.2f
#define STICK_HEIGHT 0.7f
#define STICK_TOP 0.9f
#define FALL_KEEP 0.8f
#define SNOW_RED 110
#define SNOW_GREEN 122
#define SNOW_BLUE 142
#define SNOW_RED_F 110.0f
#define SNOW_GREEN_F 122.0f
#define SNOW_BLUE_F 142.0f
#define DIM_RED 687.5f
#define DIM_GREEN 762.5f
#define DIM_BLUE 887.5f
#define RGB_BITS 0x00ffffff
#define DARKEST_RGB 0x000b0b0b
#define DARKEST 11
#define FIGHTER_NEARNESS_SCALE 0.1f
#define WIND_SHARE 0.005f
#define TURBULENCE (1.0f / 22.0f)
#define FALL_WAVE_BITS 1023
#define FALL_WAVE_SIZE 12
#define FALL_WAVE_SHIFT 10
#define SIDE_MOVE (1.0f / 44.0f)
#define FALL_MOVE 0.0625f
#define BELOW_FLOOR (-0.15f)
#define REST_FRAMES 32
#define SINK_START 0.152f
#define SINK_SCALE 125.0f
#define SINK_KEEP 0.95f
#define DEEPEST (-0.7f)
#define MELT_ALPHA_STEP 7
#define FULL_ALPHA 255

#define CLUT_COUNT 16
#define ALPHA_MOST 15
#define BLUE_MOST 15
#define GREEN_MOST 15
#define RED_MOST 15
#define PAL_COUNT 16
#define PVR_TEXTURE_WORD 0x10000000

/* Turns a 16-colour picture into a texture whose brightness has become transparency, for smoke. "color" gives the one
 * colour of the result; with 0 the brightest palette entry is used. "scale" makes it denser or thinner. "comp" says
 * that the file is packed. */
void smoke_texture_convert(int file, int comp, Pair *out, int unused, unsigned color, float scale)
{
    int mem = (int)g_work_ram->table;
    PaletteImage *palette_image;
    OutImg *out_img;
    unsigned short pal[PALETTE_COLORS];
    unsigned short *clut;
    unsigned short *pixel_in;
    unsigned short *pixel_out;
    unsigned int i, best, max_sum;
    unsigned int brightest;
    unsigned int x, y;
    int width, height;
    unsigned short texture_id;

    if (comp) {
        int len;
        palette_image =
            (PaletteImage *)((mem & ~31) - ((int)&((PaletteImage *)0)->pixels & 31) + 64);
        len = lz_decompress(file, palette_image);
        mem = (int)palette_image + len;
    } else {
        palette_image = (PaletteImage *)file;
    }
    out_img = (OutImg *)((mem & ~31) - ((int)&((OutImg *)0)->pixels & 31) + 64);
    if (scale <= 0.0f)
        scale = 1.0f;
    scale *= 0.5f;

    /* Brightness of each palette entry becomes its alpha; remember the brightest one. */
    clut = palette_image->clut;
    best = 0;
    max_sum = 0;
    for (i = 0; i < CLUT_COUNT; i++) {
        unsigned int red, blue, green, alpha;
        red = clut[i] & COLOR_555_BITS;
        blue = red >> BLUE_SHIFT;
        green = (red >> GREEN_SHIFT) & COLOR_5_BITS;
        red &= COLOR_5_BITS;
        if (blue > green) {
            if (blue > red)
                brightest = blue;
            else
                brightest = (green > red) ? green : red;
        } else {
            if (green > red)
                brightest = green;
            else
                brightest = (blue > red) ? blue : red;
        }
        red += blue + green;
        if (max_sum < red) {
            best = i;
            max_sum = red;
        }
        alpha = (unsigned int)((float)brightest * scale);
        if (alpha > ALPHA_MOST)
            alpha = ALPHA_MOST;
        pal[i] = alpha << ALPHA_4444_SHIFT;
    }

    /* No colour given: round the brightest entry to 4 bits per channel. */
    if (!color) {
        unsigned int red, blue, green;
        red = clut[best];
        red = red & COLOR_555_BITS;
        blue = red >> BLUE_SHIFT;
        green = (red >> GREEN_SHIFT) & COLOR_5_BITS;
        red &= COLOR_5_BITS;
        blue = (blue >> 1) + (blue & 1);
        if (blue > BLUE_MOST)
            blue = BLUE_MOST;
        green = (green >> 1) + (green & 1);
        if (green > GREEN_MOST)
            green = GREEN_MOST;
        red = (red >> 1) + (red & 1);
        if (red > RED_MOST)
            red = RED_MOST;
        color = (blue << BLUE_4444_SHIFT) | (green << GREEN_4444_SHIFT) | red;
    }

    for (i = 0; i < PAL_COUNT; i++) {
        pal[i] |= color;
    }

    if (0U) { /* SHC regalloc barrier */
        int dmy = 0x12345000;
        *(volatile int *)0x12340000 = dmy;
        *(volatile int *)0x12340001 = dmy;
        *(volatile int *)0x12340002 = dmy;
        *(volatile int *)0x12340003 = dmy;
        *(volatile int *)0x12340004 = dmy;
        *(volatile int *)0x12340005 = dmy;
        *(volatile int *)0x12340006 = dmy;
        *(volatile int *)0x12340007 = dmy;
        *(volatile int *)0x12340008 = dmy;
        *(volatile int *)0x12340009 = dmy;
        *(volatile int *)0x1234000a = dmy;
        *(volatile int *)0x1234000b = dmy;
        *(volatile int *)0x1234000c = dmy;
        *(volatile int *)0x1234000d = dmy;
        *(volatile int *)0x1234000e = dmy;
        *(volatile int *)0x1234000f = dmy;
        *(volatile int *)0x12340010 = dmy;
    }
    /* Four pixels per word, looked up in the new palette. */
    width = palette_image->width;
    height = palette_image->height;
    out_img->width = width << 2;
    out_img->height = height;
    pixel_in = palette_image->pixels;
    pixel_out = out_img->pixels;
    y = height;
    if (0U) { /* SHC regalloc barrier */
        *(volatile int *)pixel_in = 0x1234567a;
        *(volatile int *)pixel_in = 0x1234567b;
        *(volatile int *)0x1234567c = width;
        *(volatile int *)0x1234567d = y;
        *(volatile int *)0x1234567e = y;
    }
    for (; y > 0; y--) {
        for (x = width; x > 0; x--) {
            unsigned int four_pixels = *pixel_in++;
            unsigned int index;
            index = four_pixels & PIXEL_BITS;
            *pixel_out++ = pal[index];
            index = (four_pixels >> 4) & PIXEL_BITS;
            *pixel_out++ = pal[index];
            index = (four_pixels >> 8) & PIXEL_BITS;
            *pixel_out++ = pal[index];
            index = (four_pixels >> 12) & PIXEL_BITS;
            *pixel_out++ = pal[index];
        }
    }

    texture_id = scroll_load_texture(out_img->width, out_img->height, 0x102, 1, out_img->pixels);
    out->image = &g_texture_table[texture_id];
    out->ta3 =
        ((g_texture_table[texture_id].address >> 3) & SC_PVR_TEXTURE_ADDRESS) | PVR_TEXTURE_WORD;
}

#define VEL_Z_RANGE (255.0f / 4096.0f)
#define VIEW_DEPTH_LIMIT (-2.5f)
#define AGE_LIMIT 0x600
#define DIMNESS_OFFSET 0.16f
#define VEL_X_KEEP 0.995f
#define VEL_Z_KEEP 0.995f
#define VEL_X_SCALE 0.01f
#define VEL_Z_SCALE 0.01f
#define FLAKE_DIVISOR 44.0f

/* Moves one snow flake. It falls with the wind, is brushed aside by a fighter who touches it (more so near the top of
 * a joint), is carried by the wind that fighters make, and lies on the ground for a moment before it fades. A flake
 * far from the camera is removed. */
void snow_flake_update(void)
{
    Task *t = g_task_current;
    Drop *flake = g_task_current_work;
    Source *s = ((Parent *)t->parent)->work;
    int who = 2;
    float reach;
    float *view;
    Vec3 *wind;
    unsigned state;
    unsigned i;
    float phase_x, phase_z;
    float wind_z, wind_x;
    float vel_x, vel_y, vel_z;
    float x, y, z;
    unsigned u, v;

    if (!g_task_prewarming) {
        reach = g_system_demo_kind ? FIGHTER_REACH_DEMO : FIGHTER_REACH;
        if (0U) {
            view = flake->view;
        } /* SHC regalloc barrier */
        flake->age++;
        if (flake->age > s->life) {
            float view_depth = (view = flake->view)[2];
            if (view_depth < VIEW_DEPTH_LIMIT || view_depth > s->height) {
                if (rand_lfsr() - (int)flake->age < AGE_LIMIT)
                    goto end;
            }
        }
    }
    /* Does it touch a fighter? State 1 is low on a joint, 2 near the top, 3 at the top. */
    wind = &g_wind_vector;
    state = 0;
    if (!g_task_prewarming) {
        for (i = 0; i < 2; i++) {
            Place *bones = g_fighter_model_bones[i].bones;
            if (g_fighters_active[i].active &&
                math_point_in_cylinder(&bones[3].x, &t->pos.x, reach, s->low[i], s->high[i])) {
                Hit *hit;
                int bone;
                who = i ^ 1;
                for (hit = g_particle_hit_spheres, bone = hit->index; bone >= 0;
                     hit++, bone = hit->index) {
                    if (math_distance_3d(&bones[bone].x, &t->pos.x) < hit->depth) {
                        int above = t->pos.y - bones[bone].y;
                        int size = hit->depth;
                        if (0U) {
                            *(volatile int *)flake = above;
                        } /* SHC regalloc barrier */
                        if (above > STICK_HEIGHT * size) {
                            if (above > STICK_TOP * size)
                                state = 3;
                            else
                                state = 2;
                        } else
                            state = 1;
                        break;
                    }
                }
                if (state) {
                    i = 2;
                    if (t->pos.y > MILLI(50)) {
                        if (state > 1) {
                            if (state == 3)
                                flake->dy = 0.0f;
                            else
                                flake->dy *= FALL_KEEP;
                        }
                        flake->dx *= -0.5f;
                        flake->dz *= -0.5f;
                    } else {
                        flake->dx = 0.0f;
                        flake->dz = 0.0f;
                    }
                }
            }
        }
        {
            float dep = flake->view[2];
            Look *look = flake->look;
            flake->sy = 1.0f;
            flake->sx = 1.0f;
            if (dep > 0.0f) {
                if (dep > 0.16f) {
                    look->color.part.r = SNOW_RED;
                    look->color.part.g = SNOW_GREEN;
                    look->color.part.b = SNOW_BLUE;
                } else {
                    float dimness = DIMNESS_OFFSET - dep;
                    look->color.part.r = (int)(SNOW_RED_F - dimness * DIM_RED);
                    look->color.part.g = (int)(SNOW_GREEN_F - dimness * DIM_GREEN);
                    look->color.part.b = (int)(SNOW_BLUE_F - dimness * DIM_BLUE);
                    if ((look->color.all & RGB_BITS) < DARKEST_RGB) {
                        look->color.part.r = look->color.part.g = look->color.part.b = DARKEST;
                    }
                }
            }
        }
        /* SHC regalloc barrier */
        if (0U) {
            *(volatile unsigned *)flake = i;
            *(volatile int *)flake = 2;
            *(volatile float *)flake = 0.7f;
        } /* SHC regalloc barrier */
        {
            unsigned turn = t->turn_counter;
            unsigned step = rand_lfsr() & SC_ROLL_4;
            if (((DropTask *)t)->way & 1)
                turn += step;
            else
                turn -= step;
            t->turn_counter = turn;
            turn >>= 4;
            turn &= 3;
            if (turn & 2)
                turn ^= 1;
            flake->turn = turn;
        }
    }

    phase_x = flake->drift_phase_x;
    phase_z = flake->drift_phase_z;
    vel_x = (rand() & SC_RAND_MAX) * (255.0f / SC_FIXED_ONE / SC_RAND_MAX_F);
    vel_z = rand_lfsr_unit() * (VEL_Z_RANGE);
    phase_x += vel_x;
    phase_z = phase_z + vel_z;
    phase_x -= math_floor(phase_x);
    phase_z -= math_floor(phase_z);
    flake->drift_phase_x = phase_x;
    flake->drift_phase_z = phase_z;

    if (who == 2) {
        wind_x = wind->x;
        wind_z = wind->z;
    } else {
        Place *bone = &g_fighter_model_bones[who].bones[96];
        float strength =
            math_hypot_2d(t->pos.x - bone->x, t->pos.z - bone->z) * FIGHTER_NEARNESS_SCALE;
        strength = 1.0f - strength;
        if (strength > 0.0f) {
            wind_x = g_fighters[who].wind_x * strength + wind->x;
            wind_z = wind->z + g_fighters[who].wind_z * strength;
        } else {
            wind_x = wind->x;
            wind_z = wind->z;
        }
    }

    /* SHC regalloc barrier */
    if (0U) {
        *(volatile int *)view = 0x12345678;
        *(volatile int *)view = 0x12345679;
    } /* SHC regalloc barrier */
    flake->dx += wind_x * WIND_SHARE;
    flake->dz += wind_z * WIND_SHARE;
    if ((!(syTmrGenGetCount() & SC_ROLL_8)) == 5) {
        flake->dx -= (phase_x * (TURBULENCE) + (TURBULENCE)) * wind_x;
        flake->dz -= (phase_z * (TURBULENCE) + (TURBULENCE)) * wind_z;
    }
    /* Slow down, then fall. */
    vel_x = flake->dx;
    vel_z = flake->dz;
    vel_x *= VEL_X_KEEP;
    vel_z *= VEL_Z_KEEP;
    vel_x = math_floor(vel_x * 100.0f) * VEL_X_SCALE;
    vel_z = math_floor(vel_z * 100.0f) * VEL_Z_SCALE;
    vel_y = flake->dy;
    vel_y +=
        (rand_lfsr_unit() * 0.14f -
         ((((u + v) & FALL_WAVE_BITS) * FALL_WAVE_SIZE) >> FALL_WAVE_SHIFT) * 0.001f + MILLI(-59)) *
        0.5f;
    if (vel_y > MILLI(240))
        vel_y = MILLI(240);
    else if (vel_y < MILLI(112))
        vel_y = MILLI(112);

    x = t->pos.x;
    y = t->pos.y;
    z = t->pos.z;
    flake->dx = vel_x;
    flake->dy = vel_y;
    flake->dz = vel_z;
    if (0U) { /* SHC regalloc barrier */
        *(volatile float *)flake = 1.0f / FLAKE_DIVISOR;
        *(volatile float *)flake = 1.0f / FLAKE_DIVISOR;
        *(volatile float *)flake = 1.0f / FLAKE_DIVISOR;
        *(volatile float *)flake = z;
        *(volatile float *)flake = z;
        *(volatile float *)flake = x;
    }
    t->pos.x = x + vel_x * (SIDE_MOVE);
    t->pos.z = z + vel_z * (SIDE_MOVE);
    t->pos.y = y - vel_y * FALL_MOVE;
    y = t->pos.y;

    /* Near the ground: settle on the ring, or sink past its edge. */
    if (y < MILLI(152)) {
        if (y > -0.5f && !ring_is_outside(t->pos.x, t->pos.z)) {
            if (y >= BELOW_FLOOR) {
                if (y < MILLI(12)) {
                    vel_x = fabsf(vel_x);
                    vel_z = fabsf(vel_z);
                    if (++flake->rest > REST_FRAMES)
                        goto end;
                    if (vel_x > MILLI(16) || vel_z > MILLI(16)) {
                        if (y < 0.0f) {
                            t->pos.y = 0.0f;
                            flake->dy = 0.0f;
                        }
                    } else {
                        t->pos.y = 0.0f;
                        flake->dy = 0.0f;
                    }
                } else {
                    flake->rest = (unsigned)((SINK_START - y) * SINK_SCALE);
                    flake->dx *= SINK_KEEP;
                    flake->dy *= SINK_KEEP;
                    flake->dz *= SINK_KEEP;
                }
            } else
                goto end;
        } else {
            if (y < DEEPEST) {
                if (++flake->rest > REST_FRAMES)
                    goto end;
                syTmrGenGetCount();
                flake->dx = flake->dy = flake->dz = 0.0f;
            } else if (flake->rest) {
                flake->rest = flake->rest - 1;
            }
        }
    } else if (flake->rest) {
        flake->rest--;
    }

    {
        Look *look = flake->look;
        look->color.part.a = -((char)flake->rest * MELT_ALPHA_STEP) + FULL_ALPHA;
    }
    return;
end:
    for (;;) {
        break;
    } /* SHC regalloc barrier */
    task_destroy(t, 0);
}

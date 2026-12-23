/* @unit 8c01f080-8c0211c0 @fill NOP:00 -round=zero -speed */
#include "machine.h"
#include "private.h"
#define sqrtf(x) _builtin_sqrtf(x)

typedef struct { float x, y, z, w; } Vec4;
typedef struct { float m[4][4]; } Matrix;
typedef struct {
    Matrix dir;
    Matrix col;
    unsigned char shade_bytes[4];
    unsigned r, g, b;
} Light;
typedef struct { char unk_00[0x30]; float x, y, z; } Body;
typedef struct { unsigned char b, g, r; } Color;
typedef struct { unsigned char b, g, r, a; } Bgra;
typedef struct { Color amb; char unk_03[9]; Light light[4]; } LightSet;
typedef struct { char unk_0000[0x230]; Color color; } Skin;
typedef struct { char unk_0000[0x240]; Color color; char unk_0243[0x45DC - 0x243]; } Model;
typedef struct Fighter {
    char unk_0000[0x5920];
    int trail_index;
    Vec4 trail_points[4];
    char unk_5964[0x5C0C - 0x5964];
    int no;
    char unk_5C10[0x5C30 - 0x5C10];
    int character;
    char unk_5C34[0x5D00 - 0x5C34];
    int glow_hue;
    int glow_sat;
    int glow_value;
    float glow_level;
    char unk_5D10[0x5D38 - 0x5D10];
    struct Fighter *opponent;
    char unk_5D3C[0x5D9C - 0x5D3C];
    Skin *model;
    char unk_5DA0[0x5DB0 - 0x5DA0];
    Body *body;
    char unk_5DB4[0x78DC - 0x5DB4];
    float height_offset;
    char unk_78E0[0x7D54 - 0x78E0];
    float life;
    char unk_7D58[0x7F74 - 0x7D58];
    float dim_level;
    char unk_7F78[0x86B8 - 0x7F78];
    float motion_rate;
    char unk_86BC[0x86CC - 0x86BC];
    int mission_glow;
    char unk_86D0[0x86DC - 0x86D0];
} Fighter;
typedef struct {
    char unk_0000[0x114];
    int game_frame;
    int paused;
    char unk_011C[0x164 - 0x11C];
    int skin_override[2];
    int fighter_alpha[2];
    int fighter_shade[2];
    char unk_017C[0x2F4 - 0x17C];
    float brightness;
    float dim_level;
    char unk_02FC[0x304 - 0x2FC];
    float scene_brightness;
    float stage_brightness;
    char unk_030C[0x318 - 0x30C];
    int fade_kind;
    float fade_level;
    float fade_step;
    short clamp_max_hue;
    short clamp_max_sat;
    short clamp_max_value;
    int clamp_max;
    short clamp_min_hue;
    short clamp_min_sat;
    short clamp_min_value;
    int clamp_min;
    int stage_light_on;
    char unk_0340[0x348 - 0x340];
    unsigned char model_red;
    unsigned char model_green;
    unsigned char model_blue;
} System;
typedef struct {
    char unk_0000[0x7C];
    float yaw;
    char unk_0080[0xFC - 0x80];
    float view_pitch;
    float view_yaw;
    char unk_0104[0x13C - 0x104];
    float x, y, z;
} Camera;
typedef struct { short hue_or_pitch, sat_or_yaw, value, level; } Key;
typedef struct { Key key[11]; } KeySet;
typedef struct { char unk_00[110]; KeySet set; char unk_C6[288 - 198]; } Stage;
typedef struct {
    char unk_0000[0x6C];
    int paused;
    char unk_0070[0xC0 - 0x70];
    float fighter_distance;
    char unk_00C4[0xF0 - 0xC4];
    Fighter *inferno_fighter;
    int inferno_side;
    volatile int inferno_forced;
    float inferno_x;
    float inferno_y;
    float inferno_z;
    char unk_0108[0x10C - 0x108];
    short inferno_hue;
    short inferno_value;
    char unk_0110[0x114 - 0x110];
    float inferno_level;
} GameState;
typedef struct { short unk_0000[7]; unsigned short fade_in_kind; } Scene;
typedef struct { float x, y; } Angle;
typedef struct { short a, b, c, d; } Hue;
typedef struct { float x0, y0, x1, y1, z; } Box;
struct Rgb { int r, g, b; };
typedef struct { short hue, sat; } Tint;
typedef struct {
    Tint tint;
    float value;
    int mode;
    int count;
    float decay;
    Vec4 *pos;
    int dark;
} Glow;
typedef struct { int unk_00[4]; int r, g, b; char unk_1C[0x110]; Glow glow; } ColorSet;

extern System g_system;
extern GameState g_match;
extern Fighter g_fighters[2];
extern Model g_fighter_models[2];
extern Camera g_camera_state;
extern ColorSet g_scratch_work;
extern Glow g_flash_light; extern volatile int g_hsv_result_r,g_hsv_result_g,g_hsv_result_b;
extern Vec4 g_flash_light_default_pos;
extern LightSet g_model_light_set;
extern Light g_fighter_lights[2];
extern Stage g_stage_data_table[];
extern Angle g_charge_light_angle_table[4];
extern Hue k_fade_initial_hue;
extern Scene *g_current_stage;
extern int g_stage_light_doubled, g_system_fade_kind, g_fade_last_kind;
extern float g_stage_light_backlight, g_stage_light_backlight_lift, g_stage_light_backlight_gain, g_stage_light_excess;
extern short g_flash_light_color_table[];
extern unsigned short g_flash_light_decay_table[];
extern void color_hsv_to_rgb(int h, int s, int v);
extern float math_fixed12_to_float(int angle);
extern float math_wrap_half_turn(float x);
extern float math_atan2_turns(float y, float x);
extern float atan2f(float y, float x);
extern void model_set_shadow_light(int who, float x, float y, float z);
extern void kmSetCheapShadowMode(int n);
extern void render_fill_box(Box *box, unsigned int color, int n);
extern void replay_record_event(Fighter *f, int n);
float flash_light_update(float *out);
void fighter_light_update(Fighter *p, Light *src, int near);

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define ABS(a) ((a) < 0.0f ? -(a) : (a))
#define LERP(a, b, t) ((a) += ((b) - (a)) * (t))

void stage_light_update(KeySet *set)
{
    Light light;
    Fighter *f0;
    int ax[2];
    Matrix *dir;
    int i, n, j, cond;
    register int ay[2];
    Vec4 rgb;
    float div, mul, k, scale, base;
    Matrix work[4];
    Matrix *col;
    Fighter *f1;
    Glow *g;
    float glow, pitch, yaw;

    cond = g_match.inferno_side != -1 || g_match.inferno_forced != 0;
    if (cond) {
        float t = (g_match.fighter_distance - 1.0f < 0.0f ? 0.0f : g_match.fighter_distance - 1.0f);
        k = MAX(0.0f, 7.0f - t) * 0.75f / 7.0f + 0.25f;
        k = k * k;
    } else {
        k = 1.0f;
    }
    g_system.dim_level = MAX(g_fighters[0].dim_level, g_fighters[1].dim_level);
    f0 = &g_fighters[0];
    f1 = &g_fighters[1];
    {
        float t = g_system.brightness;
        t = t - g_system.dim_level;
        if (t < 0.0f)
            t = 0.0f;
        if (0) { ax[0] = div; ax[0] = div; } /* SHC regalloc barrier */
        if (0) cond = 0;
        g_system.scene_brightness = scale = MIN(1.0f, t);
    }
    g_model_light_set.amb.r = g_model_light_set.amb.g = g_model_light_set.amb.b = (int)MIN(255.0f, scale * g_system.stage_brightness * 255.0f);
    base = 0.0f;
    div = 1.0f;
    mul = 1.0f;
    g_fighter_models[0].color.r = g_fighter_models[1].color.r = (float)g_system.model_red * scale;
    g_fighter_models[0].color.g = g_fighter_models[1].color.g = (float)g_system.model_green * scale;
    g_fighter_models[0].color.b = g_fighter_models[1].color.b = (float)g_system.model_blue * scale;
    for (i = 0; i <= 2; i++, set++) {
        register Key *kc;
        float lev, a, y;
        register Key *kd;
        lev = scale;
        dir = &light.dir;
        col = &light.col;
        switch (i) {
        case 0:
            lev = lev * g_system.stage_brightness;
            break;
        }
        kc = (Key *)set + 5;
        kd = (Key *)set;
        if (0) ax[0] = (int)col; /* SHC regalloc barrier */
        for (j = 0; j < 4; j++, kc++, kd++) {
            int hue, sat, val;
            int j4;
            float sx, cx, cy, sy, x;
            a = math_fixed12_to_float(kc->level);
            if (0) dir->m[0][j] = a; /* SHC regalloc barrier */
            x = math_fixed12_to_float(kd->hue_or_pitch);
            y = math_fixed12_to_float(kd->sat_or_yaw);
            if (kd->hue_or_pitch & 0x8000)
                x = x + math_wrap_half_turn(g_camera_state.view_pitch);
            fsca((int)(x * 65536.0f), &sx, &cx);
            if (0) { ax[0] = mul; ax[0] = mul; } /* SHC regalloc barrier */
            if (kd->sat_or_yaw & 0x8000)
                y -= 0.5f - math_wrap_half_turn(g_camera_state.view_yaw);
            fsca((int)(y * 65536.0f), &sy, &cy);
            if (i == 1 && g_stage_light_doubled) {
                float t, amt;
                switch (j) {
                default:
                    amt = 0.0f;
                    g_stage_light_backlight_gain = 0.0f;
                    break;
                case 0:
                    g_stage_light_backlight = math_wrap_half_turn(g_camera_state.yaw - y);
                    g_stage_light_backlight = (0.5f - ABS(g_stage_light_backlight)) * 2.0f;
                    g_stage_light_backlight = g_stage_light_backlight * (float)set->key[10].level / 4096.0f;
                    g_stage_light_backlight_lift = g_stage_light_backlight - 0.33333334f < 0.0f ? 0.0f : g_stage_light_backlight - 0.33333334f;
                    g_stage_light_backlight_lift = g_stage_light_backlight_lift / 0.6666667f;
                    g_stage_light_backlight_gain = g_stage_light_backlight - 0.33333334f < 0.0f ? 0.0f : g_stage_light_backlight - 0.33333334f;
                    g_stage_light_backlight_gain = g_stage_light_backlight_gain * 2.0f / 0.6666667f;
                    g_stage_light_backlight_gain = MIN(1.0f, g_stage_light_backlight_gain);
                    g_stage_light_excess = g_stage_light_backlight - 0.277777765f;
                    g_stage_light_excess = g_stage_light_excess / 0.72222221f;
                    g_stage_light_backlight_gain = g_stage_light_backlight * g_stage_light_backlight * g_stage_light_backlight * g_stage_light_backlight * g_stage_light_backlight * 0.5f;
                    g_stage_light_excess = 0.0f;
                    if (0) ax[0] = i; /* SHC regalloc barrier */
                    if (0) ax[0] = a;
                    amt = -0.16666667f;
                    break;
                case 1:
                    amt = 0.16666667f;
                    break;
                }
                y += g_stage_light_backlight_lift * amt;
                a += a * g_stage_light_backlight_gain;
            } else {
                g_stage_light_excess = g_stage_light_backlight = 0.0f;
            }
            if (g_system.stage_light_on == 0)
                a = 0.0f;
            fsca((int)(y * 65536.0f), &sy, &cy);
            dir->m[0][j] = a * cx * sy;
            dir->m[1][j] = a * sx;
            dir->m[2][j] = a * cx * cy;
            dir->m[3][j] = 0.0f;
            if (0) { ax[0] = j4; ax[0] = j4; } /* SHC regalloc barrier */
            hue = kc->hue_or_pitch & 8191;
            sat = (int)((float)(kc->sat_or_yaw & 8191) * mul / div);
            val = (int)((float)(kc->value & 8191) * lev);
            val = val > 4096 ? 4096 : val;
            color_hsv_to_rgb(hue, sat >> 4, val);
            col->m[j][0] = math_fixed12_to_float(g_hsv_result_r) * 256.0f;
            col->m[j][1] = math_fixed12_to_float(g_hsv_result_g) * 256.0f;
            col->m[j][2] = math_fixed12_to_float(g_hsv_result_b) * 256.0f;
            col->m[j][3] = 0.0f;
        }
        a = math_fixed12_to_float(set->key[10].sat_or_yaw) * 255.0f;
        y = math_fixed12_to_float(set->key[10].value);
        {
            float t = g_stage_light_excess;
            float c = g_stage_light_excess > 0.0f ? 0.01f : 0.05f;
            y += c * t;
        }
        y += (1.0f - y) * base / div;
        y = lev * y;
        if (0) ax[0] = (int)kc; /* SHC regalloc barrier */
        y = k * y;
        y = MIN(1.0f, y);
        lev = MAX(0.0f, y);
        if (g_system.stage_light_on) {
            color_hsv_to_rgb(set->key[10].hue_or_pitch, (int)a, (int)(lev * 256.0f));
            light.r = g_hsv_result_r;
            light.g = g_hsv_result_g;
            light.b = g_hsv_result_b;
        } else {
            light.r = light.g = light.b = 255;
        }
        light.shade_bytes[2] = 0;
        light.shade_bytes[3] = 255;
        switch (i) {
        case 0:
            g_model_light_set.light[0] = light;
            break;
        case 2:
            g_model_light_set.light[3] = light;
            if (g_stage_light_doubled)
                g_model_light_set.light[3].dir.m[0][2] = g_model_light_set.light[3].dir.m[1][2] = g_model_light_set.light[3].dir.m[2][2] = 0.0f;
            break;
        case 1:
            g = &g_flash_light;
            glow = flash_light_update((float *)&rgb);
            if (0) { int zz; zz = ax[0]; ax[0] = zz; } /* SHC regalloc barrier */
            if (cond) {
                float dx, dy, dz;
                Body *b0 = g_match.inferno_fighter->body;
                Body *b1 = g_match.inferno_fighter->opponent->body;
                switch (g_match.inferno_forced) {
                case 0:
                    dx = b1->x - b0->x;
                    dy = 0.3f - b0->y;
                    if (0) ax[0] = lev; /* SHC regalloc barrier */
                    if (0) { ax[0] = div; ax[0] = div; }
                    dz = b1->z - b0->z;
                    break;
                case 1:
                    dx = b0->x - g_match.inferno_x;
                    dy = b0->y - g_match.inferno_y;
                    dz = b0->z - g_match.inferno_z;
                    break;
                }
                pitch = math_atan2_turns(dy, sqrtf(dx * dx + dz * dz));
                yaw = math_atan2_turns(dx, dz);
            }
            if ((ax[0] = kd->hue_or_pitch) & 0x8000)
                ax[0] += g_camera_state.view_pitch * 4096.0f;
            if ((ay[0] = kd->sat_or_yaw) & 0x8000)
                ay[0] -= 2048.0f - g_camera_state.view_yaw * 4096.0f;
            {
                for (j = 0; j < 2; j++) {
                    Fighter *p = &g_fighters[j];
                    Glow *q;
                    int w, v, h;
                    if (cond) {
                        Key *d;
                        Key *c;
                        d = &g_stage_data_table[14].set.key[0];
                        c = &g_stage_data_table[14].set.key[0];
                        c += 5;
                        for (n = 0; n < 1; n++, d++, c++) {
                            float l = (float)c->level / 4096.0f;
                            float yw = (float)d->hue_or_pitch / 4096.0f;
                            float pt = n == 0 ? 0.0f : (float)d->sat_or_yaw / 4096.0f;
                            float s1, c1, s2, c2;
                            if (0) ax[0] = n; /* SHC regalloc barrier */
                            if (p->character == 19) {
                                pt -= yaw;
                                yw = 0.0f;
                                ax[0] = 1024;
                                ay[0] = 0;
                                if (0) glow = 0; /* SHC regalloc barrier */
                                goto set;
                            } else {
                                yw += pitch;
                                pt += yaw;
                                if (n == 0) {
                                    float s, s3, cc, u;
                                    int t = g_system.game_frame;
                                    int t2 = t;
                                    t2 = t2 << 13;
                                    t = (t << 10) * 4864 / 4096;
                                    fsca((unsigned short)t2, &s, &cc);
                                    fsca((unsigned short)t, &s3, &cc);
                                    l += 0.27f * s + 0.15f * s3;
                                    l = k * l;
                                    l = l * g_match.inferno_level;
                                    if (0) ; /* SHC regalloc barrier */
                                    ax[0] = yw * 4096.0f;
                                    ay[0] = pt * 4096.0f;
                                    if (0) ax[0] = base; /* SHC regalloc barrier */
                                    {
                                        int w = -MIN(127.0f, l * 127.0f / 3.5f) + 160.0f;
                                        kmSetCheapShadowMode(w);
                                    }
                                }
                            }
                        set:
                            fsca((int)(yw * 65536.0f), &s1, &c1);
                            fsca((int)(pt * 65536.0f), &s2, &c2);
                            dir->m[0][n] = l * c1 * s2;
                            dir->m[1][n] = l * s1;
                            dir->m[2][n] = l * c1 * c2;
                            dir->m[3][n] = 0.0f;
                        }
                    }
                    if (0) { int z0, z1, z2; z0 = ax[0]; z1 = ax[1]; z2 = ax[0]; replay_record_event(p, j); ax[0] = z0; ax[0] = z1; ax[0] = z2; ax[1] = z0; ax[1] = z1; ax[1] = z2; } /* SHC regalloc barrier */
                    if (glow > 0.0f) {
                        Body *b = p->body;
                        Vec4 *pos = g->pos;
                        float dx = pos->x - b->x;
                        float dy = pos->y - b->y;
                        float dz = pos->z - b->z;
                        float len = sqrtf(dx * dx + dz * dz);
                        float l;
                        register float t;
                        float c3, s3, s4, c4;
                        if (0) len = len + len; /* SHC regalloc barrier */
                        ax[1] = -(int)(atan2f(dy, len) * 65536.0f / 6.283184f);
                        ay[1] = (int)(atan2f(dx, dz) * 65536.0f / 6.283184f) - 32768;
                        t = MAX(1.0f, sqrtf(len * len + dy * dy) * 0.8f);
                        t = t * t;
                        l = 1.6f / t;
                        glow /= t;
                        fsca(ax[1], &s3, &c3);
                        fsca(ay[1], &s4, &c4);
                        dir->m[0][3] = l * c3 * s4;
                        dir->m[1][3] = l * s3;
                        dir->m[2][3] = l * c3 * c4;
                        dir->m[3][3] = 0.0f;
                        col->m[3][0] = rgb.x;
                        col->m[3][1] = rgb.y;
                        col->m[3][2] = rgb.z;
                        col->m[3][3] = 0.0f;
                    } else {
                        col->m[3][0] = col->m[3][1] = col->m[3][2] = col->m[3][3] = 0.0f;
                    }
                    fighter_light_update(p, &light, g_stage_light_doubled);
                    q = &g_flash_light;
                    if (0) q->count = 0; /* SHC regalloc barrier */
                    h = q->dark ? (int)(glow * 4096.0f) : 0;
                    h -= 1024;
                    if (h < 0) {
                        w = 512 - MIN(512, -h);
                        ax[0] = ax[0] << 20 >> 20;
                        h = ax[0] + (-ax[0] - 1024) * w / 512;
                        v = ay[0];
                        if (w == 0 && q->count >= 8)
                            q->dark = 0;
                    } else {
                        w = 512 - (h > 512 ? 512 : h);
                        ax[1] = ax[1] >> 4 << 20 >> 20;
                        h = ax[1] + (-ax[1] - 1024) * w / 512;
                        v = ay[1] >> 4;
                    }
                    if (g_match.inferno_forced == 1 && p->character != 19) {
                        v = g_match.inferno_value;
                        h = g_match.inferno_hue;
                    }
                    h = h << 20 >> 20;
                    h = h < 0 ? -h : h;
                    h = h < 113 ? 113 : h;
                    {
                        float s5, c5, s6, c6;
                        fsca(h << 4, &s5, &c5);
                        fsca(v << 4, &s6, &c6);
                        model_set_shadow_light(j, c5 * s6, s5, c5 * c6);
                    }
                    if (0) f1->dim_level = f0->dim_level; /* SHC regalloc barrier */
                    if (0) { ax[0] = (int)p; }
                }
                if (0) ; /* SHC regalloc barrier */
            } break;
        }
    }
}


void color_clamp_reset(void)
{
    System *sys = &g_system;

    sys->clamp_max_hue = 0;
    sys->clamp_max_sat = 0;
    sys->clamp_max_value = 255;
    sys->clamp_min_hue = 0;
    sys->clamp_min_sat = 0;
    sys->clamp_min_value = 0;
}

void color_clamp_apply(void)
{
    System *sys = &g_system;

    color_hsv_to_rgb(sys->clamp_max_hue, sys->clamp_max_sat, sys->clamp_max_value);
    ((Bgra *)&sys->clamp_max)->a = 255;
    ((Bgra *)&sys->clamp_max)->r = g_scratch_work.r;
    ((Bgra *)&sys->clamp_max)->g = g_scratch_work.g;
    ((Bgra *)&sys->clamp_max)->b = g_scratch_work.b;
    color_hsv_to_rgb(sys->clamp_min_hue, sys->clamp_min_sat, sys->clamp_min_value);
    ((Bgra *)&sys->clamp_min)->a = 0;
    ((Bgra *)&sys->clamp_min)->r = g_scratch_work.r;
    ((Bgra *)&sys->clamp_min)->g = g_scratch_work.g;
    ((Bgra *)&sys->clamp_min)->b = g_scratch_work.b;
}

void showcase_unlock_pad(void)
{
    g_system_fade_kind = 0;
}

void fade_start(int kind, int time)
{
    System *sys = &g_system;

    sys->fade_kind = g_fade_last_kind = kind;
    sys->fade_step = 1.2f / (float)time;
    sys->fade_level = -0.2f;
    color_clamp_reset();
    switch (kind) {
    case 0:
        break;
    case 1:
        sys->clamp_max_hue = 0;
        sys->clamp_max_sat = 0;
        sys->clamp_max_value = 0;
        sys->clamp_min_hue = 0;
        sys->clamp_min_sat = 0;
        sys->clamp_min_value = 0;
        break;
    case 2:
        break;
    case 3:
        sys->clamp_min_hue = 0;
        sys->clamp_min_sat = 0;
        sys->clamp_min_value = 255;
        sys->clamp_max_hue = 0;
        sys->clamp_max_sat = 0;
        sys->clamp_max_value = 255;
        break;
    case 4:
        break;
    }
}

void fade_reverse(void)
{
    System *sys = &g_system;

    switch (g_fade_last_kind) {
    case 1:
        sys->fade_kind = 2;
        break;
    case 5:
        sys->fade_kind = 6;
        break;
    case 2:
        sys->fade_kind = 1;
        break;
    case 6:
        sys->fade_kind = 5;
        break;
    case 3:
        sys->fade_kind = 4;
        break;
    case 7:
        sys->fade_kind = 8;
        break;
    case 4:
        sys->fade_kind = 3;
        break;
    case 8:
        sys->fade_kind = 7;
        break;
    }
    sys->fade_level = 1.0f - sys->fade_level;
}

void fade_set_level(int kind, float level)
{
    System *sys;

    if (level > 0.0f) {
        sys = &g_system;
        sys->fade_kind = kind;
        sys->fade_step = 0.0f;
        sys->fade_level = level;
    }
}

void fade_update(void)
{
    Hue hue;
    Box box;
    System *sys = &g_system;
    unsigned int alpha;
    int done;
    float t;

    hue = k_fade_initial_hue;
    if (sys->paused == 0)
        sys->fade_level += sys->fade_step;
    if (sys->fade_level >= 1.0f) {
        sys->fade_level = 1.0f;
        done = 1;
    } else
        done = 0;
    t = 0.0f > sys->fade_level ? 0.0f : sys->fade_level;
    switch (sys->fade_kind) {
    case 0:
        return;
    case 1:
        sys->clamp_max_value = (int)(t * 255.0f);
        if (done)
            sys->fade_kind = 0;
        goto end;
    case 2:
        sys->clamp_max_value = (int)(255.0f - t * 255.0f);
        done = 0;
    case 3:
        sys->clamp_min_value = (int)(255.0f - t * 255.0f);
        if (done)
            sys->fade_kind = 0;
        goto end;
    case 4:
        sys->clamp_min_value = (int)(t * 255.0f);
        done = 0;
    case 5:
        hue.c = 0;
        alpha = (unsigned int)(255.0f - t * 255.0f);
        if (done)
            sys->fade_kind = 0;
        break;
    case 6:
        hue.c = 0;
        alpha = (unsigned int)(t * 255.0f);
        done = 0;
        break;
    case 7:
        hue.c = 255;
        alpha = (unsigned int)(255.0f - t * 255.0f);
        if (done)
            sys->fade_kind = 0;
        break;
    case 8:
        hue.c = 255;
        alpha = (unsigned int)(t * 255.0f);
        done = 0;
        break;
    }
    box.x0 = 0.0f;
    box.y0 = 0.0f;
    box.x1 = 640.0f;
    box.y1 = 480.0f;
    box.z = 3333.0f;
    color_hsv_to_rgb(hue.a, hue.b, hue.c);
    render_fill_box(&box, (alpha << 24) | (g_scratch_work.r << 16) | (g_scratch_work.g << 8) | g_scratch_work.b, 2);
end:
    if (done)
        sys->fade_kind = 0;
}

void stage_start_fade_in(void)
{
    switch (g_current_stage->fade_in_kind) {
    case 2:
        fade_start(5, 64);
        break;
    case 1:
        fade_start(7, 64);
        break;
    }
}

void flash_light_reset(void)
{
    Glow *g = &g_flash_light;

    g->value = 0.0f;
    g->pos = &g_flash_light_default_pos;
}
void flash_light_start(Fighter *f, int n)
{
    int i;
    short *p;
    Glow *g = &g_flash_light;

    i = ((n >> 3) & 15) * 2;
    g->tint.hue = (p = &g_flash_light_color_table[i])[0];
    g->tint.sat = p[1];
    g->value = 1.0f;
    g->mode = (n >> 1) & 3;
    g->decay = math_fixed12_to_float(g_flash_light_decay_table[(n >> 7) & 3]);
    switch (n & 1) {
    case 0:
        g->pos = &g_flash_light_default_pos;
        break;
    case 1:
        g->pos = &f->trail_points[f->trail_index];
        break;
    }
    g->count = 0;
    if (g_system.scene_brightness < 1.0f)
        g->dark = 1;
}

void flash_light_start_recorded(Fighter *f, int n)
{
    flash_light_start(f, n);
    replay_record_event(f, n);
}

float flash_light_update(float *out)
{
    int hue, sat, lim;
    float value;
    Glow *g = &g_scratch_work.glow;

    switch (g->mode) {
    case 0:
        hue = g->tint.hue;
        sat = g->tint.sat;
        value = g->value;
        break;
    case 1:
        hue = g->tint.hue;
        if (g_system.game_frame & 2) {
            sat = 0;
            value = g->value * 2.0f;
        } else {
            sat = g->tint.sat;
            value = g->value;
        }
        break;
    }
    color_hsv_to_rgb(hue, sat, (int)(value * 256.0f));
    out[0] = g_scratch_work.r;
    out[1] = g_scratch_work.g;
    out[2] = g_scratch_work.b;
    lim = 8;
    if (g_match.paused == 0) {
        g->count++;
        if (g->count >= lim) {
            g->value = 0.0f > g->value * g->decay ? 0.0f : g->value * g->decay;
        }
    }
    if (g->count < lim)
    { int q = (g->count << 9) / lim + 768; value = math_fixed12_to_float(q); }
    else
        value = g->value;
    return value;
}

void fighter_light_update(Fighter *p, Light *src, int near)
{
    float t = p->glow_level;
    Color *out = &p->model->color;
    Light light;
    int r, g, b;
    int h, s, v;
    float k, f;
    float sn, cs;

    light = *src;
    if (g_system.skin_override[p->no] && (unsigned)p->no) {
        r = 255;
        g = 200;
        b = 96;
    } else {
        r = g = b = 255;
    }
    h = 150;
    f = 0.5f;
    v = 4096;
    s = 224;
    switch (p->mission_glow) {
    case 0:
        goto skip;
    case 1:
        h = 16;
        s = 256;
        f = (p->motion_rate - 1.0f) / f;
        fsca((int)((float)g_system.game_frame * (800.0f + f * 1200.0f)), &sn, &cs);
        k = MIN(1.0f, f * 2.0f) * (sn * 0.3f + (0.8f - 0.3f));
        break;
    case 2:
        v = 6144;
        k = (1.0f - p->life / 240.0f) * 0.75f + 0.25f;
        break;
    case 3:
        fsca(g_system.game_frame * 600, &sn, &cs);
        h = 80;
        f += sn * 0.13f;
        k = f;
        break;
    case 4:
        f = -p->height_offset / f;
        v = 6144;
        k = f / 2.0f + 0.4f;
        break;
    }
    color_hsv_to_rgb(h, s, v);
    light.r += (int)((float)g_scratch_work.r / 16.0f - (float)light.r) * k;
    light.g += (int)((float)g_scratch_work.g / 16.0f - (float)light.g) * k;
    light.b += (int)((float)g_scratch_work.b / 16.0f - (float)light.b) * k;
    {
        int dr, dg, db;
        k = MIN(1.0f, k);
        dr = (r - MIN(g_scratch_work.r >> 4, r)) * k;
        dg = (g - MIN(g_scratch_work.g >> 4, g)) * k;
        db = (b - MIN(g_scratch_work.b >> 4, b)) * k;
        r -= MIN(r, dr);
        g -= MIN(g, dg);
        b -= MIN(b, db);
    }
skip:
    if (near) {
        Vec4 *m = (Vec4 *)&light;
        float dx = p->body->x - g_camera_state.x;
        float dy = p->body->y - g_camera_state.y;
        float dz = p->body->z - g_camera_state.z;
        float e;
        float d = sqrtf(dx * dx + dy * dy + dz * dz);
        if (d < 2.0f)
            d = 2.0f;
        if (d > 5.0f)
            d = 5.0f;
        if (0) d = d / 3.0f * 3.0f; /* SHC regalloc barrier */
        d = (d - 2.0f) / 3.0f;
        e = g_stage_light_backlight;
        d = 1.0f - d;
        e *= 3.0f;
        d = MIN(1.0f, e) * d;
        if (0) d = 0; /* SHC regalloc barrier */
        if (0) m++;
        d += 0.1f;
        if (d > 1.0f)
            d = 1.0f;
        m[0].z *= d;
        m[1].z *= d;
        m[2].z *= d;
    }
    if (t > 0.0f) {
        int i;
        Angle *a;
        Matrix *dir;
        Matrix *col;
        float cr, cg, cb;
        int dr, dg, db;
        color_hsv_to_rgb(p->glow_hue, p->glow_sat, p->glow_value);
        cr = g_scratch_work.r;
        cg = g_scratch_work.g;
        cb = g_scratch_work.b;
        dir = (Matrix *)&light;
        a = g_charge_light_angle_table;
        col = &light.col;
        for (i = 0; i < 4; i++) {
            float s1, c1, s2, c2;
            LERP(col->m[i][0], cr, t);
            LERP(col->m[i][1], cg, t);
            LERP(col->m[i][2], cb, t);
            fsca((int)((a->x + g_camera_state.view_pitch) * 65536.0f), &s1, &c1);
            fsca((int)((a->y + g_camera_state.view_yaw - 0.5f) * 65536.0f), &s2, &c2);
            LERP(dir->m[0][i], c1 * s2 * 2.0f, t);
            LERP(dir->m[1][i], s1 * 2.0f, t);
            LERP(dir->m[2][i], c1 * c2 * 2.0f, t);
            a++;
        }
        light.r += (int)(cr * 4.0f - (float)light.r) * t;
        light.g += (int)(cg * 4.0f - (float)light.g) * t;
        light.b += (int)(cb * 4.0f - (float)light.b) * t;
        dr = ((float)r - cr) * t;
        dg = ((float)g - cg) * t;
        db = ((float)b - cb) * t;
        r -= MIN(r, dr);
        g -= MIN(g, dg);
        b -= MIN(b, db);
    }
    light.shade_bytes[3] = g_system.fighter_alpha[p->no];
    light.shade_bytes[2] = g_system.fighter_shade[p->no];
    g_fighter_lights[p->no] = light;
    if (0) b = 0; /* SHC regalloc barrier */
    out->r = r;
    out->g = g;
    out->b = b;
}

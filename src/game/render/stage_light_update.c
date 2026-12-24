/* @unit 8c01f080-8c0211c0 @fill NOP:00 -round=zero -speed */
/* Lights of the stage and the fighters, screen fades, and the flash of a hit. */
#include "machine.h"
#include "private.h"
#include "game/sc_ui_defs.h"

#define FADE_IN_FROM_WHITE 1 /* fade_in_kind of a stage */
#define FADE_IN_FROM_BLACK 2
#define FLASH_AT_STAGE 0 /* bit 0 of a flash: where the light is */
#define FLASH_AT_WEAPON 1
#define FLASH_STEADY 0 /* glow->mode */
#define FLASH_FLICKERS 1
#define GLOW_NONE 0 /* fighter->mission_glow: the mission condition that colours a fighter */
#define GLOW_SPEED 1
#define GLOW_POISON 2
#define GLOW_REGEN 3
#define GLOW_SINKING 4

#define sqrtf(x) _builtin_sqrtf(x)

typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    float m[4][4];
} Matrix;
typedef struct {
    Matrix dir;
    Matrix col;
    unsigned char shade_bytes[4];
    unsigned r, g, b;
} Light;
typedef struct {
    char unk_00[0x30];
    float x, y, z;
} Body;
typedef struct {
    unsigned char b, g, r;
} Color;
typedef struct {
    unsigned char b, g, r, a;
} Bgra;
typedef struct {
    Color amb;
    char unk_03[9];
    Light light[4];
} LightSet;
typedef struct {
    char unk_0000[0x230];
    Color color;
} Skin;
typedef struct {
    char unk_0000[0x240];
    Color color;
    char unk_0243[0x45DC - 0x243];
} Model;
typedef struct Fighter {
    char unk_0000[0x5920];
    int trail_index;
    Vec4 trail_points[4];
    char unk_5964[0x5C0C - 0x5964];
    int side;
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
    Body *root_matrix;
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
typedef struct {
    short hue_or_pitch, sat_or_yaw, value, level;
} Key;
typedef struct {
    Key key[11];
} KeySet;
typedef struct {
    char unk_00[110];
    KeySet set;
    char unk_C6[288 - 198];
} Stage;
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
typedef struct {
    short unk_0000[7];
    unsigned short fade_in_kind;
} Scene;
typedef struct {
    float x, y;
} Angle;
typedef struct {
    short a, b, c, d;
} Hue;
typedef struct {
    float x0, y0, x1, y1, z;
} Box;
struct Rgb {
    int r, g, b;
};
typedef struct {
    short hue, sat;
} Tint;
typedef struct {
    Tint tint;
    float value;
    int mode;
    int count;
    float decay;
    Vec4 *pos;
    int dark;
} Glow;
typedef struct {
    int unk_00[4];
    int r, g, b;
    char unk_1C[0x110];
    Glow glow;
} ColorSet;

extern System g_system;
extern GameState g_match;
extern Fighter g_fighters[2];
extern Model g_fighter_models[2];
extern Camera g_camera_state;
extern ColorSet g_scratch_work;
extern Glow g_flash_light;
extern volatile int g_hsv_result_r, g_hsv_result_g, g_hsv_result_b;
extern Vec4 g_flash_light_default_pos;
extern LightSet g_model_light_set;
extern Light g_fighter_lights[2];
extern Stage g_stage_data_table[];
extern Angle g_charge_light_angle_table[4];
extern Hue k_fade_initial_hue;
extern Scene *g_current_stage;
extern int g_stage_light_doubled, g_system_fade_kind, g_fade_last_kind;
extern float g_stage_light_backlight, g_stage_light_backlight_lift, g_stage_light_backlight_gain,
    g_stage_light_excess;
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

/* Computes the light of one frame from the key lights of the stage: three sets of four lights, for the stage
 * itself, for the fighters, and for a third group of models. It also adds the light of a hit and of Inferno's
 * flames, and finds the direction in which the shadows fall.
 *
 * A key light is a direction (Key 0 to 3 of a set) with a colour (Key 5 to 8); key 10 is the ambient colour. Bit
 * 15 of an angle means that it is relative to the view. */
void stage_light_update(KeySet *set)
{
    Light light;
    Fighter *fighter_1p;
    int pitch_angle[2];
    Matrix *directions;
    int i, key_index, j, cond;
    register int yaw_angle[2];
    Vec4 flash_color;
    float div, mul, inferno_level, scale, base;
    Matrix work[4];
    Matrix *colors;
    Fighter *fighter_2p;
    Glow *flash;
    float glow, pitch, yaw;

    /* With Inferno in the match the light fades with the distance of the fighters. */
    cond = g_match.inferno_side != -1 || g_match.inferno_forced != 0;
    if (cond) {
        float t = (g_match.fighter_distance - 1.0f < 0.0f ? 0.0f : g_match.fighter_distance - 1.0f);
        inferno_level = MAX(0.0f, 7.0f - t) * 0.75f / 7.0f + 0.25f;
        inferno_level = inferno_level * inferno_level;
    } else {
        inferno_level = 1.0f;
    }
    /* The brightness of the scene. */
    g_system.dim_level = MAX(g_fighters[0].dim_level, g_fighters[1].dim_level);
    fighter_1p = &g_fighters[0];
    fighter_2p = &g_fighters[1];
    {
        float t = g_system.brightness;
        t = t - g_system.dim_level;
        if (t < 0.0f)
            t = 0.0f;
        if (0) {
            pitch_angle[0] = div;
            pitch_angle[0] = div;
        } /* SHC regalloc barrier */
        if (0)
            cond = 0; /* SHC regalloc barrier */
        g_system.scene_brightness = scale = MIN(1.0f, t);
    }
    g_model_light_set.amb.r = g_model_light_set.amb.g = g_model_light_set.amb.b =
        (int)MIN(SC_COLOR_MAX_F, scale * g_system.stage_brightness * SC_COLOR_MAX_F);
    base = 0.0f;
    div = 1.0f;
    mul = 1.0f;
    g_fighter_models[0].color.r = g_fighter_models[1].color.r = (float)g_system.model_red * scale;
    g_fighter_models[0].color.g = g_fighter_models[1].color.g = (float)g_system.model_green * scale;
    g_fighter_models[0].color.b = g_fighter_models[1].color.b = (float)g_system.model_blue * scale;
    for (i = 0; i <= 2; i++, set++) {
        register Key *color_key;
        float lev, intensity, y;
        register Key *angle_key;
        lev = scale;
        directions = &light.dir;
        colors = &light.col;
        switch (i) {
        case 0:
            lev = lev * g_system.stage_brightness;
            break;
        }
        color_key = (Key *)set + 5;
        angle_key = (Key *)set;
        if (0)
            pitch_angle[0] = (int)colors; /* SHC regalloc barrier */
        for (j = 0; j < 4; j++, color_key++, angle_key++) {
            int hue, sat, value;
            int unused_index;
            float sin_pitch, cos_pitch, cos_yaw, sin_yaw, x;
            intensity = math_fixed12_to_float(color_key->level);
            if (0)
                directions->m[0][j] = intensity; /* SHC regalloc barrier */
            x = math_fixed12_to_float(angle_key->hue_or_pitch);
            y = math_fixed12_to_float(angle_key->sat_or_yaw);
            if (angle_key->hue_or_pitch & 0x8000)
                x = x + math_wrap_half_turn(g_camera_state.view_pitch);
            fsca((int)(x * SC_ANGLE_UNITS), &sin_pitch, &cos_pitch);
            if (0) {
                pitch_angle[0] = mul;
                pitch_angle[0] = mul;
            } /* SHC regalloc barrier */
            if (angle_key->sat_or_yaw & 0x8000)
                y -= 0.5f - math_wrap_half_turn(g_camera_state.view_yaw);
            fsca((int)(y * SC_ANGLE_UNITS), &sin_yaw, &cos_yaw);
            /* The fighters are lit more strongly when the camera looks against the main light. */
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
                    g_stage_light_backlight =
                        g_stage_light_backlight * (float)set->key[10].level / SC_FIXED_ONE;
                    g_stage_light_backlight_lift = g_stage_light_backlight - 0.33333334f < 0.0f
                                                       ? 0.0f
                                                       : g_stage_light_backlight - 0.33333334f;
                    g_stage_light_backlight_lift = g_stage_light_backlight_lift / 0.6666667f;
                    g_stage_light_backlight_gain = g_stage_light_backlight - 0.33333334f < 0.0f
                                                       ? 0.0f
                                                       : g_stage_light_backlight - 0.33333334f;
                    g_stage_light_backlight_gain = g_stage_light_backlight_gain * 2.0f / 0.6666667f;
                    g_stage_light_backlight_gain = MIN(1.0f, g_stage_light_backlight_gain);
                    g_stage_light_excess = g_stage_light_backlight - 0.277777765f;
                    g_stage_light_excess = g_stage_light_excess / 0.72222221f;
                    g_stage_light_backlight_gain =
                        g_stage_light_backlight * g_stage_light_backlight *
                        g_stage_light_backlight * g_stage_light_backlight *
                        g_stage_light_backlight * 0.5f;
                    g_stage_light_excess = 0.0f;
                    if (0)
                        pitch_angle[0] = i; /* SHC regalloc barrier */
                    if (0)
                        pitch_angle[0] = intensity; /* SHC regalloc barrier */
                    amt = -0.16666667f;
                    break;
                case 1:
                    amt = 0.16666667f;
                    break;
                }
                y += g_stage_light_backlight_lift * amt;
                intensity += intensity * g_stage_light_backlight_gain;
            } else {
                g_stage_light_excess = g_stage_light_backlight = 0.0f;
            }
            if (g_system.stage_light_on == 0)
                intensity = 0.0f;
            fsca((int)(y * SC_ANGLE_UNITS), &sin_yaw, &cos_yaw);
            /* The direction, scaled by the level, and the colour of this light. */
            directions->m[0][j] = intensity * cos_pitch * sin_yaw;
            directions->m[1][j] = intensity * sin_pitch;
            directions->m[2][j] = intensity * cos_pitch * cos_yaw;
            directions->m[3][j] = 0.0f;
            if (0) {
                pitch_angle[0] = unused_index;
                pitch_angle[0] = unused_index;
            } /* SHC regalloc barrier */
            hue = color_key->hue_or_pitch & 8191;
            sat = (int)((float)(color_key->sat_or_yaw & 8191) * mul / div);
            value = (int)((float)(color_key->value & 8191) * lev);
            value = value > 4096 ? 4096 : value;
            color_hsv_to_rgb(hue, sat >> 4, value);
            colors->m[j][0] = math_fixed12_to_float(g_hsv_result_r) * 256.0f;
            colors->m[j][1] = math_fixed12_to_float(g_hsv_result_g) * 256.0f;
            colors->m[j][2] = math_fixed12_to_float(g_hsv_result_b) * 256.0f;
            colors->m[j][3] = 0.0f;
        }
        /* The ambient colour. */
        intensity = math_fixed12_to_float(set->key[10].sat_or_yaw) * SC_COLOR_MAX_F;
        y = math_fixed12_to_float(set->key[10].value);
        {
            float t = g_stage_light_excess;
            float key_color = g_stage_light_excess > 0.0f ? 0.01f : 0.05f;
            y += key_color * t;
        }
        y += (1.0f - y) * base / div;
        y = lev * y;
        if (0)
            pitch_angle[0] = (int)color_key; /* SHC regalloc barrier */
        y = inferno_level * y;
        y = MIN(1.0f, y);
        lev = MAX(0.0f, y);
        if (g_system.stage_light_on) {
            color_hsv_to_rgb(set->key[10].hue_or_pitch, (int)intensity, (int)(lev * 256.0f));
            light.r = g_hsv_result_r;
            light.g = g_hsv_result_g;
            light.b = g_hsv_result_b;
        } else {
            light.r = light.g = light.b = SC_COLOR_MAX;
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
                g_model_light_set.light[3].dir.m[0][2] = g_model_light_set.light[3].dir.m[1][2] =
                    g_model_light_set.light[3].dir.m[2][2] = 0.0f;
            break;
        case 1:
            flash = &g_flash_light;
            /* The fighters: the flash of a hit is the fourth light. */
            glow = flash_light_update((float *)&flash_color);
            if (0) {
                int unused_pitch;
                unused_pitch = pitch_angle[0];
                pitch_angle[0] = unused_pitch;
            } /* SHC regalloc barrier */
            if (cond) {
                float dx, dy, dz;
                Body *inferno_body = g_match.inferno_fighter->root_matrix;
                Body *opponent_body = g_match.inferno_fighter->opponent->root_matrix;
                switch (g_match.inferno_forced) {
                case 0:
                    dx = opponent_body->x - inferno_body->x;
                    dy = 0.3f - inferno_body->y;
                    if (0)
                        pitch_angle[0] = lev; /* SHC regalloc barrier */
                    if (0) {
                        pitch_angle[0] = div;
                        pitch_angle[0] = div;
                    } /* SHC regalloc barrier */
                    dz = opponent_body->z - inferno_body->z;
                    break;
                case 1:
                    dx = inferno_body->x - g_match.inferno_x;
                    dy = inferno_body->y - g_match.inferno_y;
                    dz = inferno_body->z - g_match.inferno_z;
                    break;
                }
                pitch = math_atan2_turns(dy, sqrtf(dx * dx + dz * dz));
                yaw = math_atan2_turns(dx, dz);
            }
            if ((pitch_angle[0] = angle_key->hue_or_pitch) & 0x8000)
                pitch_angle[0] += g_camera_state.view_pitch * SC_FIXED_ONE;
            if ((yaw_angle[0] = angle_key->sat_or_yaw) & 0x8000)
                yaw_angle[0] -= 2048.0f - g_camera_state.view_yaw * SC_FIXED_ONE;
            {
                for (j = 0; j < 2; j++) {
                    Fighter *lit_fighter = &g_fighters[j];
                    Glow *flash_state;
                    int blend, shadow_yaw, shadow_pitch;
                    if (cond) {
                        Key *key_angle;
                        Key *key_color;
                        key_angle = &g_stage_data_table[14].set.key[0];
                        key_color = &g_stage_data_table[14].set.key[0];
                        key_color += 5;
                        for (key_index = 0; key_index < 1; key_index++, key_angle++, key_color++) {
                            float level = (float)key_color->level / SC_FIXED_ONE;
                            float flame_pitch = (float)key_angle->hue_or_pitch / SC_FIXED_ONE;
                            float flame_yaw =
                                key_index == 0 ? 0.0f : (float)key_angle->sat_or_yaw / SC_FIXED_ONE;
                            float pitch_sin, pitch_cos, yaw_sin, yaw_cos;
                            if (0)
                                pitch_angle[0] = key_index; /* SHC regalloc barrier */
                            if (lit_fighter->character == SC_CHAR_INFERNO) {
                                flame_yaw -= yaw;
                                flame_pitch = 0.0f;
                                pitch_angle[0] = 1024;
                                yaw_angle[0] = 0;
                                if (0)
                                    glow = 0; /* SHC regalloc barrier */
                                goto set;
                            } else {
                                flame_pitch += pitch;
                                flame_yaw += yaw;
                                if (key_index == 0) {
                                    float flicker, flash_pitch_sin, cosine, u;
                                    int t = g_system.game_frame;
                                    int flicker_angle = t;
                                    flicker_angle = flicker_angle << 13;
                                    t = (t << 10) * 4864 / 4096;
                                    fsca((unsigned short)flicker_angle, &flicker, &cosine);
                                    fsca((unsigned short)t, &flash_pitch_sin, &cosine);
                                    level += 0.27f * flicker + 0.15f * flash_pitch_sin;
                                    level = inferno_level * level;
                                    level = level * g_match.inferno_level;
                                    if (0)
                                        ; /* SHC regalloc barrier */
                                    pitch_angle[0] = flame_pitch * SC_FIXED_ONE;
                                    yaw_angle[0] = flame_yaw * SC_FIXED_ONE;
                                    if (0)
                                        pitch_angle[0] = base; /* SHC regalloc barrier */
                                    {
                                        int blend = -MIN(127.0f, level * 127.0f / 3.5f) + 160.0f;
                                        kmSetCheapShadowMode(blend);
                                    }
                                }
                            }
                        set:
                            fsca((int)(flame_pitch * SC_ANGLE_UNITS), &pitch_sin, &pitch_cos);
                            fsca((int)(flame_yaw * SC_ANGLE_UNITS), &yaw_sin, &yaw_cos);
                            directions->m[0][key_index] = level * pitch_cos * yaw_sin;
                            directions->m[1][key_index] = level * pitch_sin;
                            directions->m[2][key_index] = level * pitch_cos * yaw_cos;
                            directions->m[3][key_index] = 0.0f;
                        }
                    }
                    /* The flash, seen from this fighter. */
                    if (0) {
                        int unused_pitch0, unused_pitch1, unused_pitch2;
                        unused_pitch0 = pitch_angle[0];
                        unused_pitch1 = pitch_angle[1];
                        unused_pitch2 = pitch_angle[0];
                        replay_record_event(lit_fighter, j);
                        pitch_angle[0] = unused_pitch0;
                        pitch_angle[0] = unused_pitch1;
                        pitch_angle[0] = unused_pitch2;
                        pitch_angle[1] = unused_pitch0;
                        pitch_angle[1] = unused_pitch1;
                        pitch_angle[1] = unused_pitch2;
                    } /* SHC regalloc barrier */
                    if (glow > 0.0f) {
                        Body *body = lit_fighter->root_matrix;
                        Vec4 *flash_position = flash->pos;
                        float dx = flash_position->x - body->x;
                        float dy = flash_position->y - body->y;
                        float dz = flash_position->z - body->z;
                        float flat_distance = sqrtf(dx * dx + dz * dz);
                        float level;
                        register float t;
                        float flash_pitch_cos, flash_pitch_sin, flash_yaw_sin, flash_yaw_cos;
                        if (0)
                            flat_distance =
                                flat_distance + flat_distance; /* SHC regalloc barrier */
                        pitch_angle[1] =
                            -(int)(atan2f(dy, flat_distance) * SC_ANGLE_UNITS / 6.283184f);
                        yaw_angle[1] = (int)(atan2f(dx, dz) * SC_ANGLE_UNITS / 6.283184f) - 32768;
                        t = MAX(1.0f, sqrtf(flat_distance * flat_distance + dy * dy) * 0.8f);
                        t = t * t;
                        level = 1.6f / t;
                        glow /= t;
                        fsca(pitch_angle[1], &flash_pitch_sin, &flash_pitch_cos);
                        fsca(yaw_angle[1], &flash_yaw_sin, &flash_yaw_cos);
                        directions->m[0][3] = level * flash_pitch_cos * flash_yaw_sin;
                        directions->m[1][3] = level * flash_pitch_sin;
                        directions->m[2][3] = level * flash_pitch_cos * flash_yaw_cos;
                        directions->m[3][3] = 0.0f;
                        colors->m[3][0] = flash_color.x;
                        colors->m[3][1] = flash_color.y;
                        colors->m[3][2] = flash_color.z;
                        colors->m[3][3] = 0.0f;
                    } else {
                        colors->m[3][0] = colors->m[3][1] = colors->m[3][2] = colors->m[3][3] =
                            0.0f;
                    }
                    fighter_light_update(lit_fighter, &light, g_stage_light_doubled);
                    /* The shadow follows the main light, or the flash while that is brighter; it never lies
                     * flatter than 113 / 4096 of a turn. */
                    flash_state = &g_flash_light;
                    if (0)
                        flash_state->count = 0; /* SHC regalloc barrier */
                    shadow_pitch = flash_state->dark ? (int)(glow * SC_FIXED_ONE) : 0;
                    shadow_pitch -= 1024;
                    if (shadow_pitch < 0) {
                        blend = 512 - MIN(512, -shadow_pitch);
                        pitch_angle[0] = pitch_angle[0] << 20 >> 20;
                        shadow_pitch = pitch_angle[0] + (-pitch_angle[0] - 1024) * blend / 512;
                        shadow_yaw = yaw_angle[0];
                        if (blend == 0 && flash_state->count >= 8)
                            flash_state->dark = 0;
                    } else {
                        blend = 512 - (shadow_pitch > 512 ? 512 : shadow_pitch);
                        pitch_angle[1] = pitch_angle[1] >> 4 << 20 >> 20;
                        shadow_pitch = pitch_angle[1] + (-pitch_angle[1] - 1024) * blend / 512;
                        shadow_yaw = yaw_angle[1] >> 4;
                    }
                    if (g_match.inferno_forced == 1 && lit_fighter->character != SC_CHAR_INFERNO) {
                        shadow_yaw = g_match.inferno_value;
                        shadow_pitch = g_match.inferno_hue;
                    }
                    shadow_pitch = shadow_pitch << 20 >> 20;
                    shadow_pitch = shadow_pitch < 0 ? -shadow_pitch : shadow_pitch;
                    shadow_pitch = shadow_pitch < 113 ? 113 : shadow_pitch;
                    {
                        float shadow_pitch_sin, shadow_pitch_cos, shadow_yaw_sin, shadow_yaw_cos;
                        fsca(shadow_pitch << 4, &shadow_pitch_sin, &shadow_pitch_cos);
                        fsca(shadow_yaw << 4, &shadow_yaw_sin, &shadow_yaw_cos);
                        model_set_shadow_light(j, shadow_pitch_cos * shadow_yaw_sin,
                                               shadow_pitch_sin, shadow_pitch_cos * shadow_yaw_cos);
                    }
                    if (0)
                        fighter_2p->dim_level = fighter_1p->dim_level; /* SHC regalloc barrier */
                    if (0) {
                        pitch_angle[0] = (int)lit_fighter;
                    } /* SHC regalloc barrier */
                }
                if (0)
                    ; /* SHC regalloc barrier */
            }
            break;
        }
    }
}


void color_clamp_reset(void)
{
    System *sys = &g_system;

    sys->clamp_max_hue = 0;
    sys->clamp_max_sat = 0;
    sys->clamp_max_value = SC_COLOR_MAX;
    sys->clamp_min_hue = 0;
    sys->clamp_min_sat = 0;
    sys->clamp_min_value = 0;
}

void color_clamp_apply(void)
{
    System *sys = &g_system;

    color_hsv_to_rgb(sys->clamp_max_hue, sys->clamp_max_sat, sys->clamp_max_value);
    ((Bgra *)&sys->clamp_max)->a = SC_COLOR_MAX;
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
    g_system_fade_kind = SC_FADE_NONE;
}

void fade_start(int kind, int time)
{
    System *sys = &g_system;

    sys->fade_kind = g_fade_last_kind = kind;
    sys->fade_step = 1.2f / (float)time;
    sys->fade_level = -0.2f;
    color_clamp_reset();
    switch (kind) {
    case SC_FADE_NONE:
        break;
    case SC_FADE_CLAMP_FROM_BLACK:
        sys->clamp_max_hue = 0;
        sys->clamp_max_sat = 0;
        sys->clamp_max_value = 0;
        sys->clamp_min_hue = 0;
        sys->clamp_min_sat = 0;
        sys->clamp_min_value = 0;
        break;
    case SC_FADE_CLAMP_TO_BLACK:
        break;
    case SC_FADE_CLAMP_FROM_WHITE:
        sys->clamp_min_hue = 0;
        sys->clamp_min_sat = 0;
        sys->clamp_min_value = 255;
        sys->clamp_max_hue = 0;
        sys->clamp_max_sat = 0;
        sys->clamp_max_value = SC_COLOR_MAX;
        break;
    case SC_FADE_CLAMP_TO_WHITE:
        break;
    }
}

void fade_reverse(void)
{
    System *sys = &g_system;

    switch (g_fade_last_kind) {
    case SC_FADE_CLAMP_FROM_BLACK:
        sys->fade_kind = SC_FADE_CLAMP_TO_BLACK;
        break;
    case SC_FADE_FROM_BLACK:
        sys->fade_kind = SC_FADE_TO_BLACK;
        break;
    case SC_FADE_CLAMP_TO_BLACK:
        sys->fade_kind = SC_FADE_CLAMP_FROM_BLACK;
        break;
    case SC_FADE_TO_BLACK:
        sys->fade_kind = SC_FADE_FROM_BLACK;
        break;
    case SC_FADE_CLAMP_FROM_WHITE:
        sys->fade_kind = SC_FADE_CLAMP_TO_WHITE;
        break;
    case SC_FADE_FROM_WHITE:
        sys->fade_kind = SC_FADE_TO_WHITE;
        break;
    case SC_FADE_CLAMP_TO_WHITE:
        sys->fade_kind = SC_FADE_CLAMP_FROM_WHITE;
        break;
    case SC_FADE_TO_WHITE:
        sys->fade_kind = SC_FADE_FROM_WHITE;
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

/* Moves the running screen fade on by one frame and draws it. The CLAMP kinds change the colour clamp of the
 * hardware; the others lay a black or white box over the screen. Fades towards a colour stay until they are
 * replaced, those from a colour end by themselves. */
void fade_update(void)
{
    Hue hue;
    Box box;
    System *sys = &g_system;
    unsigned int alpha;
    int done;
    float level;

    hue = k_fade_initial_hue;
    if (sys->paused == 0)
        sys->fade_level += sys->fade_step;
    if (sys->fade_level >= 1.0f) {
        sys->fade_level = 1.0f;
        done = 1;
    } else
        done = 0;
    level = 0.0f > sys->fade_level ? 0.0f : sys->fade_level;
    switch (sys->fade_kind) {
    case SC_FADE_NONE:
        return;
    case SC_FADE_CLAMP_FROM_BLACK:
        sys->clamp_max_value = (int)(level * SC_COLOR_MAX_F);
        if (done)
            sys->fade_kind = SC_FADE_NONE;
        goto end;
    case SC_FADE_CLAMP_TO_BLACK:
        sys->clamp_max_value = (int)(SC_COLOR_MAX_F - level * SC_COLOR_MAX_F);
        done = 0;
        /* falls through */
    case SC_FADE_CLAMP_FROM_WHITE:
        sys->clamp_min_value = (int)(SC_COLOR_MAX_F - level * SC_COLOR_MAX_F);
        if (done)
            sys->fade_kind = SC_FADE_NONE;
        goto end;
    case SC_FADE_CLAMP_TO_WHITE:
        sys->clamp_min_value = (int)(level * SC_COLOR_MAX_F);
        done = 0;
        /* falls through */
    case SC_FADE_FROM_BLACK:
        hue.c = 0;
        alpha = (unsigned int)(SC_COLOR_MAX_F - level * SC_COLOR_MAX_F);
        if (done)
            sys->fade_kind = SC_FADE_NONE;
        break;
    case SC_FADE_TO_BLACK:
        hue.c = 0;
        alpha = (unsigned int)(level * SC_COLOR_MAX_F);
        done = 0;
        break;
    case SC_FADE_FROM_WHITE:
        hue.c = 255;
        alpha = (unsigned int)(SC_COLOR_MAX_F - level * SC_COLOR_MAX_F);
        if (done)
            sys->fade_kind = SC_FADE_NONE;
        break;
    case SC_FADE_TO_WHITE:
        hue.c = 255;
        alpha = (unsigned int)(level * SC_COLOR_MAX_F);
        done = 0;
        break;
    }
    box.x0 = 0.0f;
    box.y0 = 0.0f;
    box.x1 = SC_SCREEN_WIDTH_F;
    box.y1 = SC_SCREEN_HEIGHT_F;
    box.z = 3333.0f;
    color_hsv_to_rgb(hue.a, hue.b, hue.c);
    render_fill_box(
        &box, (alpha << 24) | (g_scratch_work.r << 16) | (g_scratch_work.g << 8) | g_scratch_work.b,
        SC_LIST_TRANSLUCENT);
end:
    if (done)
        sys->fade_kind = SC_FADE_NONE;
}

void stage_start_fade_in(void)
{
    switch (g_current_stage->fade_in_kind) {
    case FADE_IN_FROM_BLACK:
        fade_start(SC_FADE_FROM_BLACK, 64);
        break;
    case FADE_IN_FROM_WHITE:
        fade_start(SC_FADE_FROM_WHITE, 64);
        break;
    }
}

void flash_light_reset(void)
{
    Glow *glow = &g_flash_light;

    glow->value = 0.0f;
    glow->pos = &g_flash_light_default_pos;
}
void flash_light_start(Fighter *fighter, int packed)
{
    int i;
    short *tint;
    Glow *glow = &g_flash_light;

    i = ((packed >> 3) & 15) * 2;
    glow->tint.hue = (tint = &g_flash_light_color_table[i])[0];
    glow->tint.sat = tint[1];
    glow->value = 1.0f;
    glow->mode = (packed >> 1) & 3;
    glow->decay = math_fixed12_to_float(g_flash_light_decay_table[(packed >> 7) & 3]);
    switch (packed & 1) {
    case FLASH_AT_STAGE:
        glow->pos = &g_flash_light_default_pos;
        break;
    case FLASH_AT_WEAPON:
        glow->pos = &fighter->trail_points[fighter->trail_index];
        break;
    }
    glow->count = 0;
    if (g_system.scene_brightness < 1.0f)
        glow->dark = 1;
}

void flash_light_start_recorded(Fighter *fighter, int packed)
{
    flash_light_start(fighter, packed);
    replay_record_event(fighter, packed);
}

float flash_light_update(float *out)
{
    int hue, sat, lim;
    float value;
    Glow *glow = &g_scratch_work.glow;

    switch (glow->mode) {
    case FLASH_STEADY:
        hue = glow->tint.hue;
        sat = glow->tint.sat;
        value = glow->value;
        break;
    case FLASH_FLICKERS:
        hue = glow->tint.hue;
        if (g_system.game_frame & 2) {
            sat = 0;
            value = glow->value * 2.0f;
        } else {
            sat = glow->tint.sat;
            value = glow->value;
        }
        break;
    }
    color_hsv_to_rgb(hue, sat, (int)(value * 256.0f));
    out[0] = g_scratch_work.r;
    out[1] = g_scratch_work.g;
    out[2] = g_scratch_work.b;
    lim = 8;
    if (g_match.paused == 0) {
        glow->count++;
        if (glow->count >= lim) {
            glow->value = 0.0f > glow->value * glow->decay ? 0.0f : glow->value * glow->decay;
        }
    }
    if (glow->count < lim) {
        int level = (glow->count << 9) / lim + 768;
        value = math_fixed12_to_float(level);
    } else
        value = glow->value;
    return value;
}

/* Makes the light of one fighter from the common one: the glow that a mission gives, less light near the camera
 * when it looks against the light, and the glow of a charged attack. */
void fighter_light_update(Fighter *fighter, Light *source, int near)
{
    float charge = fighter->glow_level;
    Color *out = &fighter->model->color;
    Light light;
    int red, green, blue;
    int hue, sat, value;
    float amount, level;
    float sine, cosine;

    light = *source;
    if (g_system.skin_override[fighter->side] && (unsigned)fighter->side) {
        red = SC_COLOR_MAX;
        green = 200;
        blue = 96;
    } else {
        red = green = blue = SC_COLOR_MAX;
    }
    hue = 150;
    level = 0.5f;
    value = 4096;
    sat = 224;
    /* The mission glow. */
    switch (fighter->mission_glow) {
    case GLOW_NONE:
        goto skip;
    case GLOW_SPEED:
        hue = 16;
        sat = 256;
        level = (fighter->motion_rate - 1.0f) / level;
        fsca((int)((float)g_system.game_frame * (800.0f + level * 1200.0f)), &sine, &cosine);
        amount = MIN(1.0f, level * 2.0f) * (sine * 0.3f + (0.8f - 0.3f));
        break;
    case GLOW_POISON:
        value = 6144;
        amount = (1.0f - fighter->life / SC_MAX_LIFE) * 0.75f + 0.25f;
        break;
    case GLOW_REGEN:
        fsca(g_system.game_frame * 600, &sine, &cosine);
        hue = 80;
        level += sine * 0.13f;
        amount = level;
        break;
    case GLOW_SINKING:
        level = -fighter->height_offset / level;
        value = 6144;
        amount = level / 2.0f + 0.4f;
        break;
    }
    color_hsv_to_rgb(hue, sat, value);
    light.r += (int)((float)g_scratch_work.r / 16.0f - (float)light.r) * amount;
    light.g += (int)((float)g_scratch_work.g / 16.0f - (float)light.g) * amount;
    light.b += (int)((float)g_scratch_work.b / 16.0f - (float)light.b) * amount;
    {
        int take_red, take_green, take_blue;
        amount = MIN(1.0f, amount);
        take_red = (red - MIN(g_scratch_work.r >> 4, red)) * amount;
        take_green = (green - MIN(g_scratch_work.g >> 4, green)) * amount;
        take_blue = (blue - MIN(g_scratch_work.b >> 4, blue)) * amount;
        red -= MIN(red, take_red);
        green -= MIN(green, take_green);
        blue -= MIN(blue, take_blue);
    }
skip:
    /* Against the light, darker the nearer the fighter is (2 to 5 metres). */
    if (near) {
        Vec4 *directions = (Vec4 *)&light;
        float dx = fighter->root_matrix->x - g_camera_state.x;
        float dy = fighter->root_matrix->y - g_camera_state.y;
        float dz = fighter->root_matrix->z - g_camera_state.z;
        float backlight;
        float distance = sqrtf(dx * dx + dy * dy + dz * dz);
        if (distance < 2.0f)
            distance = 2.0f;
        if (distance > 5.0f)
            distance = 5.0f;
        if (0)
            distance = distance / 3.0f * 3.0f; /* SHC regalloc barrier */
        distance = (distance - 2.0f) / 3.0f;
        backlight = g_stage_light_backlight;
        distance = 1.0f - distance;
        backlight *= 3.0f;
        distance = MIN(1.0f, backlight) * distance;
        if (0)
            distance = 0; /* SHC regalloc barrier */
        if (0)
            directions++; /* SHC regalloc barrier */
        distance += 0.1f;
        if (distance > 1.0f)
            distance = 1.0f;
        directions[0].z *= distance;
        directions[1].z *= distance;
        directions[2].z *= distance;
    }
    /* The charge: all four lights turn to its colour and to fixed angles round the view. */
    if (charge > 0.0f) {
        int i;
        Angle *angle;
        Matrix *dir;
        Matrix *colors;
        float glow_r, glow_g, glow_b;
        int take_red, take_green, take_blue;
        color_hsv_to_rgb(fighter->glow_hue, fighter->glow_sat, fighter->glow_value);
        glow_r = g_scratch_work.r;
        glow_g = g_scratch_work.g;
        glow_b = g_scratch_work.b;
        dir = (Matrix *)&light;
        angle = g_charge_light_angle_table;
        colors = &light.col;
        for (i = 0; i < 4; i++) {
            float pitch_sin, pitch_cos, yaw_sin, yaw_cos;
            LERP(colors->m[i][0], glow_r, charge);
            LERP(colors->m[i][1], glow_g, charge);
            LERP(colors->m[i][2], glow_b, charge);
            fsca((int)((angle->x + g_camera_state.view_pitch) * SC_ANGLE_UNITS), &pitch_sin,
                 &pitch_cos);
            fsca((int)((angle->y + g_camera_state.view_yaw - 0.5f) * SC_ANGLE_UNITS), &yaw_sin,
                 &yaw_cos);
            LERP(dir->m[0][i], pitch_cos * yaw_sin * 2.0f, charge);
            LERP(dir->m[1][i], pitch_sin * 2.0f, charge);
            LERP(dir->m[2][i], pitch_cos * yaw_cos * 2.0f, charge);
            angle++;
        }
        light.r += (int)(glow_r * 4.0f - (float)light.r) * charge;
        light.g += (int)(glow_g * 4.0f - (float)light.g) * charge;
        light.b += (int)(glow_b * 4.0f - (float)light.b) * charge;
        take_red = ((float)red - glow_r) * charge;
        take_green = ((float)green - glow_g) * charge;
        take_blue = ((float)blue - glow_b) * charge;
        red -= MIN(red, take_red);
        green -= MIN(green, take_green);
        blue -= MIN(blue, take_blue);
    }
    /* Store the result. */
    light.shade_bytes[3] = g_system.fighter_alpha[fighter->side];
    light.shade_bytes[2] = g_system.fighter_shade[fighter->side];
    g_fighter_lights[fighter->side] = light;
    if (0)
        blue = 0; /* SHC regalloc barrier */
    out->r = red;
    out->g = green;
    out->b = blue;
}

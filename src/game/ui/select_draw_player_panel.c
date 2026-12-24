/* @unit 8c0e9700-8c0eac40 -round=zero -speed */
/* Character select: the panel of each player, and the simple screens. */
#include "game/raw_access.h"
#include "game/sc_ui_defs.h"

typedef struct {
    float x, y, z, w;
    float sx, sy, sz;
    float u, v;
    unsigned int color;
} MeshVertex;

typedef struct {
    float rx, ry, rz;
    float tx, ty, tz;
    float shift;
    MeshVertex *v;
    float m[4][4];
} Mesh;

typedef struct {
    float x, y, z;
    float dx, dy, dz;
    float power;
    int a, b, c;
    int da, db, dc;
} Light;

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef struct {
    unsigned int c[4];
} Colors;

typedef struct {
    float x, y, z;
    float w, h;
    float scale;
    float light;
    float alpha;
    int tex;
} Portrait;

typedef struct {
    char *name;
    char unk_04[0x6C - 0x04];
} FighterInfo;

typedef struct {
    void *pad;
    int side;
    int flags;
    int state;
    void (*func)(void);
    short fighter;
    short costume;
    short weapon;
    short last_fighter;
    short last_costume;
    char unk_1E[0x40 - 0x1E];
    unsigned int blink;
    char unk_44[0x88 - 0x44];
    int panel_state;
    char unk_8C[0x98 - 0x8C];
    int count;
} Pick;

typedef struct {
    char unk_000[8];
    char models[30][3];
    char unk_062[2];
    Pick pick[2];
    char unk_19C[0x224 - 0x19C];
    int textures[2][2];
    int images[88];
    int flip[2];
    char unk_39C[0x704 - 0x39C];
    Mesh mesh[2];
    Light lights[3];
    char unk_860[0x8C4 - 0x860];
    short fade[2][22];
    char unk_91C[0x9CC - 0x91C];
    int panel_mode;
} SelectScene;

typedef struct {
    int unk_000[70];
    int paused;
} SelectWork;

typedef struct {
    int unk_0[2];
    int arg;
} StageColor;

typedef struct {
    int v[5];
} Rect5;
typedef struct {
    char c[7];
} Name;
typedef struct {
    char c[64];
} Texture;

typedef struct {
    char unk_0000[0x5C14];
    int control_type;
    char unk_5C18[0x7878 - 0x5C18];
    int pad;
    char unk_787C[0x86DC - 0x787C];
} Player;

extern Name g_select_random_name;
extern Texture g_texture_table[];
extern float g_select_message_x[], g_select_portrait_x[];
extern Rect5 g_select_panel_boxes[][4];
extern int g_select_panel_colors[][4];
extern Player g_fighters[];
extern unsigned char g_system_port_types[];
extern char g_select_third_model_hint_style[], g_select_third_model_press_text_alternate_pad[],
    g_select_third_model_press_text_standard_pad[], g_select_third_model_press_shadow_fmt[],
    g_select_third_model_label_fmt[];
extern char g_select_third_model_label_shadow_fmt[], g_select_text_argb_fmt[],
    g_select_panel_name_style[], g_select_panel_name_fmt[], g_select_panel_name_fade_style[],
    g_select_weapon_name_measure_fmt[];
extern void kmLoadTexture(Texture *, int, int, int);
extern void palette_load(int, int, int, int);
extern void select_draw_portrait(float x, float y, float scale, int tex, int side);
extern void hud_draw_icon(float x, float y, float z, float size, int number);
extern int input_get_player_port(int n);
extern void text_set_position(float x, float y);
extern float text_measure(char *fmt, ...);

extern SelectScene g_mode_work;
extern SelectWork g_system;
extern int g_match_rule;
extern StageColor g_select_mode_colors[];
extern Rect5 g_select_background_rect;
extern int g_system_paused;
extern int g_select_icon_texture_ids[];
extern FighterInfo g_character_profile_table[];
extern char *g_select_weapon_labels[];
extern char g_select_random_label[];
extern Colors g_select_versus_bar_colors;
extern char g_select_font_medium_code[], g_select_panel_scale_style[], g_select_panel_color_style[];
extern char g_select_title_style[], g_select_scale_fmt[], g_select_third_costume_shadow_fmt[],
    g_select_color_fmt[];
extern char g_select_third_costume_fmt[], g_select_character_name_shadow_fmt[],
    g_select_character_name_fmt[], g_select_weapon_name_style[], g_select_weapon_name_fmt[];
extern char g_select_character_title[], g_select_versus_mark_text[];
extern void text_printf(char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void text_set_proportional(int n);
extern void menu_draw_rounded_outline(Box *b, float r, unsigned int color);
extern void menu_draw_rounded_box(Box *b, float r, unsigned int color);
extern void menu_draw_slanted_bar(Box *p, float slant, unsigned int *color);
extern void menu_draw_character_icon(Portrait *p);

extern void render_gradient_box(Rect5 *, int *, int, int);
extern void select_transform_background_mesh(Mesh *);
extern void select_draw_background_mesh(MeshVertex *, float);
extern void select_draw_light_flare(Light *, unsigned char);
extern float math_sin_turns(float), math_cos_turns(float);

/* Draws one player's side of the character select: the large portrait slides in for 20 frames, then come the name,
 * the weapon and the hint that a third costume can be chosen.
 *
 * When the character or costume changes, the new portrait goes into the texture that is not shown, and the two are
 * swapped. Names fade into each other: each character has its own brightness. */
void select_draw_player_panel(int side, int mode)
{
    Name random;
    int one = 1;
    int this_side = side;
    Pick *base = g_mode_work.pick;
    Pick *pick = &base[this_side];
    Pick *other = &(base += one - this_side)[0];
    float x;
    char *name;
    int i;

    if (0) /* SHC regalloc barrier */
        base->side = 61;
    if (0) {
        one++;
        one++;
        one++;
    } /* SHC regalloc barrier */
    random = g_select_random_name;
    if (pick->panel_state == 0)
        return;
    if (0) /* SHC regalloc barrier */
        pick += one;
    pick->count++;
    if (pick->count > 20)
        pick->count = 20;
    if (0) /* SHC regalloc barrier */ {
        one++;
        one++;
        one++;
        one++;
        one++;
        one++;
        one++;
        one++;
        one++;
        one++;
    }
    if (side == 0)
        x = pick->count * 16.0f - 320.0f;
    else
        x = -(pick->count * 16.0f) + 320.0f;
    if (pick->flags & 4) {
        /* Another character or costume: load the portrait. */
        if (pick->fighter != pick->last_fighter || pick->costume != pick->last_costume) {
            int image = pick->fighter * 4 + (pick->costume & one);

            if (g_mode_work.images[image] != 0) {
                g_mode_work.flip[side]++;
                g_mode_work.flip[side] %= 2;
                kmLoadTexture(&g_texture_table[g_mode_work.textures[side][g_mode_work.flip[side]]],
                              g_mode_work.images[image] + 0x220, 0, 0);
                if (0) /* SHC regalloc barrier */
                    if (0)
                        g_fighters[pick->side].control_type = g_fighters[pick->side].control_type;
                palette_load(g_mode_work.images[image] + 0x14, side * 256 + 256, 256, 0);
                if (0) /* SHC regalloc barrier */ {
                    g_mode_work.flip[side] = 73;
                    g_mode_work.flip[side] = 74;
                    g_mode_work.flip[side] = 75;
                    g_mode_work.flip[side] = 76;
                    g_mode_work.flip[side] = 77;
                    g_mode_work.flip[side] = 78;
                    g_mode_work.flip[side] = 79;
                    g_mode_work.flip[side] = 80;
                    g_mode_work.flip[side] = 81;
                    g_mode_work.flip[side] = 82;
                    g_mode_work.textures[side][0] = 83;
                    g_mode_work.textures[side][0] = 84;
                    g_mode_work.textures[side][0] = 85;
                    g_mode_work.textures[side][0] = 86;
                    g_mode_work.textures[side][0] = 87;
                    g_mode_work.textures[side][0] = 88;
                    g_mode_work.textures[side][0] = 89;
                    g_mode_work.textures[side][0] = 90;
                    g_mode_work.textures[side][0] = 91;
                    g_mode_work.textures[side][0] = 92;
                    g_mode_work.textures[side][0] = 93;
                    g_match_rule = 20;
                    g_match_rule = 20;
                    g_match_rule = 20;
                    g_match_rule = 20;
                    g_match_rule = 20;
                    g_match_rule = 20;
                    g_match_rule = 20;
                    g_match_rule = 20;
                    g_match_rule = 20;
                    g_match_rule = 20;
                    g_match_rule = 20;
                    g_match_rule = 20;
                    g_match_rule = 20;
                    g_match_rule = 20;
                    g_match_rule = 20;
                    g_match_rule = 20;
                    g_match_rule = 20;
                    g_match_rule = 20;
                }
                if (0) /* SHC regalloc barrier */ {
                    g_mode_work.images[image] = 94;
                    g_mode_work.images[image] = 95;
                    g_mode_work.images[image] = 96;
                    g_mode_work.images[image] = 97;
                    g_mode_work.images[image] = 98;
                    g_mode_work.images[image] = 99;
                    g_mode_work.images[image] = 100;
                    g_mode_work.images[image] = 101;
                    g_mode_work.images[image] = 102;
                    g_mode_work.images[image] = 103;
                }
                pick->last_fighter = pick->fighter;
                pick->last_costume = pick->costume;
            }
        }
    }
    select_draw_portrait(g_select_portrait_x[mode] + x, 170.0f, 1.0f,
                         g_mode_work.textures[side][g_mode_work.flip[side]], side + 1);
    if (pick->fighter == SC_CHAR_MAXI_TWO_NUNCHAKU) {
        hud_draw_icon(g_select_portrait_x[mode] + x + 12.0f, 225.0f, 1.2f, 24.0f, 4);
        hud_draw_icon(g_select_portrait_x[mode] + x - 12.0f, 225.0f, 1.3f, 24.0f, 4);
    }
    if (0) /* SHC regalloc barrier */
        other->fighter = 131;
    if (0)
        other->fighter = 132; /* SHC regalloc barrier */
    if (0)
        other->fighter = 133; /* SHC regalloc barrier */
    if (pick->count >= 20) {
        render_gradient_box(&g_select_panel_boxes[mode][0], g_select_panel_colors[0],
                            SC_LIST_TRANSLUCENT, SC_BLEND_SHADE);
        render_gradient_box(&g_select_panel_boxes[mode][1], g_select_panel_colors[1],
                            SC_LIST_TRANSLUCENT, SC_BLEND_SHADE);
        render_gradient_box(&g_select_panel_boxes[mode][2], g_select_panel_colors[2],
                            SC_LIST_TRANSLUCENT, SC_BLEND_SHADE);
        render_gradient_box(&g_select_panel_boxes[mode][3], g_select_panel_colors[3],
                            SC_LIST_TRANSLUCENT, SC_BLEND_SHADE);
        if (0) /* SHC regalloc barrier */
            ((void (*)())text_printf_centered)();
        if (0)
            g_select_message_x[mode] = 301.0f; /* SHC regalloc barrier */
        /* The hint, with the button's name for this kind of controller. */
        if (0)
            g_select_message_x[mode] = 302.0f; /* SHC regalloc barrier */
        x = 150.0f;
        if (g_mode_work.models[pick->fighter][2] != 0 && pick->panel_state != 2 &&
            (!(other->flags & 4) || other->fighter != pick->fighter ||
             other->costume != SC_COSTUME_EXTRA) &&
            pick->weapon == -1 && g_system_paused == 0) {
            int image;

            if ((i = g_match_rule) == SC_RULE_EXHIBITION_THEATER ||
                i == SC_RULE_CHARACTER_PROFILES) {
                if (pick->pad == &g_fighters[0].pad)
                    image = 0;
                else
                    image = one;
            } else if (g_fighters[pick->side].control_type != SC_CONTROL_HUMAN)
                image = 1 - pick->side;
            else
                image = pick->side;
            text_printf(g_select_third_model_hint_style, x, 0, 255, 255, 0xFF40FF40);
            if (g_system_port_types[input_get_player_port(image)] & 128) {
                text_printf_centered(g_select_message_x[mode], 205.0f,
                                     g_select_third_model_press_text_alternate_pad);
                text_printf_centered(g_select_message_x[mode] + 2.0f, 207.0f,
                                     g_select_third_model_press_shadow_fmt, 140.0f, 0);
            } else {
                text_printf_centered(g_select_message_x[mode], 205.0f,
                                     g_select_third_model_press_text_standard_pad);
                text_printf_centered(g_select_message_x[mode] + 2.0f, 207.0f,
                                     g_select_third_model_press_shadow_fmt, 140.0f, 0);
            }
            text_set_position(g_select_message_x[mode], 225.0f);
            text_printf(g_select_third_model_label_fmt, x, 255, 0xFF80FFFF, 0xFF40FF40);
            text_set_position(g_select_message_x[mode] + 2.0f, 227.0f);
            text_printf(g_select_third_model_label_shadow_fmt, 140.0f, 0);
            text_printf(g_select_text_argb_fmt, -1);
        }
        if (pick->panel_state == 2) {

            if (pick->fighter)
                name = g_character_profile_table[pick->fighter].name;
            else
                name = random.c;
            if (g_system_paused == 0) {
                /* Chosen: the name blinks. */
                pick->blink++;
                pick->blink %= 10;
            }
            if (pick->blink >= 5)
                text_printf(g_select_color_fmt, 2);
            else
                text_printf((char *)&g_select_color_fmt, 7);
            if (0) /* SHC regalloc barrier */
                render_gradient_box(&g_select_panel_boxes[mode][2], g_select_panel_colors[2], 2,
                                    0x0C000000);
            text_printf(g_select_panel_name_style, 1, 2, 255, 255);
            text_printf_centered(g_select_message_x[mode], 245.0f, g_select_panel_name_fmt, x,
                                 name);
            g_mode_work.fade[side][pick->fighter] = 255;
            if (0) /* SHC regalloc barrier */
                g_select_message_x[mode] = 311.0f;
        } else {
            float z = 100.0f;

            for (i = 0; i < 22; i++) {
                char *name;
                float depth;

                if (i)
                    name = g_character_profile_table[i].name;
                else
                    name = random.c;
                depth = z;
                if (0) /* SHC regalloc barrier */
                    x++;
                if (0)
                    if (0)
                        x++; /* SHC regalloc barrier */
                if (i == pick->fighter)
                    depth = x;
                if (g_mode_work.fade[side][i] > 0) {
                    text_printf(g_select_panel_name_fade_style, 1, 2, 7, g_mode_work.fade[side][i]);
                    text_printf_centered(g_select_message_x[mode], 245.0f, g_select_panel_name_fmt,
                                         depth, name);
                    z += 1.0f;
                }
            }
        }
        if (pick->weapon != -1) {
            /* The weapon, flush right. */
            float w, text_x;

            text_printf(g_select_weapon_name_style, 1, 255);
            w = text_measure(g_select_weapon_name_measure_fmt,
                             g_select_weapon_labels[pick->weapon]);
            if (0) /* SHC regalloc barrier */
                other = other;
            text_x = side * 320 - w;
            text_set_position(text_x + 270.0f, 225.0f);
            if (0) /* SHC regalloc barrier */
                text_x = w;
            text_printf(g_select_weapon_name_fmt, x, 16, g_select_weapon_labels[pick->weapon]);
            text_set_position(text_x + 268.0f, 223.0f);
            text_printf(g_select_weapon_name_fmt, 151.0f, 255,
                        g_select_weapon_labels[pick->weapon]);
        }
    }
    for (i = 0; i < 22; i++) {
        /* Fade all names out, the current one in. */
        g_mode_work.fade[side][i] -= 20;
        if (g_mode_work.fade[side][i] < 0)
            g_mode_work.fade[side][i] = 0;
    }
    g_mode_work.fade[side][pick->fighter] += 60;
    if (g_mode_work.fade[side][pick->fighter] > 255)
        g_mode_work.fade[side][pick->fighter] = 255;
}

void select_draw_player_panels(void)
{
    if (g_mode_work.panel_mode == 0)
        return;
    text_printf(g_select_font_medium_code);
    text_printf(g_select_panel_scale_style, 1.0f, 0);
    text_printf(g_select_panel_color_style, 240, 4);
    text_set_proportional(1);
    if (g_mode_work.panel_mode == 1) {
        int i;

        for (i = 0; i < 2; i++)
            select_draw_player_panel(i, i);
    } else {
        if (g_mode_work.pick[0].flags & 4)
            select_draw_player_panel(0, 2);
        else
            select_draw_player_panel(1, 2);
    }
    text_set_proportional(0);
}

/* Draws the plain character select, used when the large portraits are not loaded: the title, VS in the middle, and
 * for each player an icon in a coloured box, the name and the weapon. */
void select_draw_simple_screen(void)
{
    float top;
    char *name;
    int i;

    text_set_proportional(1);
    {
        Box box;
        box.x = 70.0f;
        box.y = 47.0f;
        box.w = 500.0f;
        box.h = 40.0f;
        box.z = 100.0f;
        menu_draw_rounded_outline(&box, 15.0f, SC_COLOR_BLACK);
        --box.x;
        --box.y;
        box.z = box.z + 1.0f;
        menu_draw_rounded_box(&box, 15.0f, 0xB0000080);
    }
    text_printf(g_select_title_style, 255, 11, 0.6f);
    text_printf_centered(SC_SCREEN_CENTER_X, 58.0f, g_select_character_title, 150.0f);
    text_printf(g_select_scale_fmt, 1.0f);
    {
        Box box;
        Colors colors;
        colors = g_select_versus_bar_colors;
        top = 200.0f;
        if (g_match_rule == SC_RULE_ARCADE)
            top = 160.0f;
        box.w = 80.0f;
        box.x = SC_SCREEN_CENTER_X - box.w / 2.0f;
        box.y = top + 20.0f;
        box.z = 120.0f;
        box.h = 20.0f;
        text_printf_centered(SC_SCREEN_CENTER_X, top, g_select_versus_mark_text, 150.0f);
        menu_draw_slanted_bar(&box, 8.0f, colors.c);
    }
    for (i = 0; i < 2; i++) {
        Pick *pick = &g_mode_work.pick[i];
        Portrait portrait;
        Box box;
        float left;
        float x, y;

        if (pick->panel_state == 0)
            continue;
        portrait.w = 62.0f;
        portrait.h = 88.0f;
        portrait.x = i * 320.0f + 160.0f;
        left = i * 320.0f;
        portrait.y = 170.0f;
        portrait.z = 200.0f;
        portrait.tex = g_select_icon_texture_ids[pick->fighter * 2 + (pick->costume & 1)];
        portrait.scale = 1.3f;
        portrait.alpha = 1.0f;
        portrait.light = 0.9f;
        menu_draw_character_icon(&portrait);
        if (pick->costume == SC_COSTUME_EXTRA && pick->fighter != 0) {
            text_printf_centered(portrait.x + 2.0f, portrait.y + 32.0f,
                                 g_select_third_costume_shadow_fmt, 6, 32, 210.0f);
            text_printf_centered(portrait.x, portrait.y + 30.0f, g_select_third_costume_fmt, 255,
                                 215.0f);
        }
        box.x = portrait.x - portrait.w * portrait.scale / 2.0f + -10.0f;
        box.y = portrait.y - portrait.h * portrait.scale / 2.0f + -10.0f;
        box.w = portrait.w * portrait.scale + 20.0f;
        box.h = portrait.h * portrait.scale + 20.0f;
        box.z = portrait.z + -10.0f;
        menu_draw_rounded_box(&box, 10.0f, i != 0 ? 0x8000E000 : 0x80E0E000);
        x = i * 320 + 160;
        y = portrait.h * portrait.scale / 2.0f + 186.0f;
        if (pick->fighter)
            name = g_character_profile_table[pick->fighter].name;
        else
            name = g_select_random_label;
        text_printf_centered(x, y, g_select_character_name_shadow_fmt, 100.0f, 16, name);
        if (pick->panel_state == 2) {
            if (g_system_paused == 0) {
                pick->blink++;
                pick->blink %= 10;
            }
            if (pick->blink >= 5)
                text_printf(g_select_color_fmt, 2);
            else
                text_printf(g_select_color_fmt, 7);
        } else {
            text_printf(g_select_color_fmt, 7);
        }
        text_printf_centered(x - 2.0f, y - 2.0f, g_select_character_name_fmt, 150.0f, 255, name);
        if (pick->weapon != -1) {
            text_printf(g_select_weapon_name_style, 1, 255);
            if (0) /* SHC regalloc barrier */
                text_printf(g_select_scale_fmt, -2.0f);
            text_printf_centered(left + 160.0f, portrait.y + portrait.h * portrait.scale / 2.0f,
                                 g_select_weapon_name_fmt, 300.0f, 16,
                                 g_select_weapon_labels[pick->weapon]);
            text_printf_centered(
                left + 158.0f, portrait.y + portrait.h * portrait.scale / 2.0f - 2.0f,
                g_select_weapon_name_fmt, 302.0f, 255, g_select_weapon_labels[pick->weapon]);
        }
    }
}

void select_draw_background(void)
{
    Rect5 rect;
    int colors[4];
    Mesh *mesh;
    unsigned int i;
    int j;

    rect = g_select_background_rect;
    {
        int *mode_colors = (int *)(g_select_mode_colors + g_match_rule);
        colors[0] = colors[1] = colors[2] = colors[3] = mode_colors[2];
    }
    render_gradient_box(&rect, colors, SC_LIST_OPAQUE, 0);
    mesh = &g_mode_work.mesh[0];
    select_transform_background_mesh(mesh);
    select_draw_background_mesh(mesh->v, mesh->shift);
    if (g_system.paused != -1) {
        mesh->ry += 0.0001f;
        mesh->shift += 0.01f;
    }
    if (mesh->shift > 1.0f) {
        mesh->shift -= 1.0f;
    }
    mesh = &g_mode_work.mesh[1];
    select_transform_background_mesh(mesh);
    select_draw_background_mesh(mesh->v, mesh->shift);
    if (g_system.paused != -1) {
        mesh->ry -= 0.0001f;
        mesh->shift += 0.01f;
        if (0) /* SHC regalloc barrier */
            mesh = 0;
    }
    if (mesh->shift > 1.0f) {
        mesh->shift -= 1.0f;
    }
    for (i = 0; i < 3; i++) {
        Light *light = &g_mode_work.lights[i];
        float phase_a = light->a;
        float phase_b = light->b;
        float phase_c = light->c;

        for (j = 0; j < 10; j++) {
            light->y = 50.0f * math_sin_turns(phase_b / light->db) +
                       15.0f * math_cos_turns(phase_a / light->db);
            light->x = 50.0f * math_sin_turns(phase_a / light->da) +
                       15.0f * math_cos_turns(phase_b / light->da);
            light->z = 50.0f * math_sin_turns(phase_c / light->dc) + 330.0f;
            select_draw_light_flare(light, j * 10 + 10);
            phase_a += 0.3f;
            phase_b += 0.3f;
            phase_c += 0.3f;
        }
        if (g_system.paused != -1) {
            light->a++;
            light->b++;
            light->c++;
        }
    }
}

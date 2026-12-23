/* @unit 8c0e9700-8c0eac40 -round=zero -speed */
#include "game/raw_access.h"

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

typedef struct { int v[5]; } Rect5;
typedef struct { char c[7]; } Name;
typedef struct { char c[64]; } Texture;

typedef struct {
    char unk_0000[0x5C14];
    int cpu;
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
extern char g_select_third_model_hint_style[], g_select_third_model_press_text_alternate_pad[], g_select_third_model_press_text_standard_pad[], g_select_third_model_press_shadow_fmt[], g_select_third_model_label_fmt[];
extern char g_select_third_model_label_shadow_fmt[], g_select_text_argb_fmt[], g_select_panel_name_style[], g_select_panel_name_fmt[], g_select_panel_name_fade_style[], g_select_weapon_name_measure_fmt[];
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
extern char g_select_title_style[], g_select_scale_fmt[], g_select_third_costume_shadow_fmt[], g_select_color_fmt[];
extern char g_select_third_costume_fmt[], g_select_character_name_shadow_fmt[], g_select_character_name_fmt[], g_select_weapon_name_style[], g_select_weapon_name_fmt[];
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

void select_draw_player_panel(int side, int mode)
{
    Name random;
    int one = 1;
    int s = side;
    Pick *base = g_mode_work.pick;
    Pick *p = &base[s];
    Pick *q = &(base += one - s)[0];
    float x;
            char *name;
    int i;

    if (0) /* SHC regalloc barrier */ base->side = 61;
    if (0) { one++; one++; one++; }
    random = g_select_random_name;
    if (p->panel_state == 0)
        return;
    if (0) /* SHC regalloc barrier */ p += one;
    p->count++;
    if (p->count > 20)
        p->count = 20;
    if (0) /* SHC regalloc barrier */ { one++; one++; one++; one++; one++; one++; one++; one++; one++; one++; }
    if (side == 0)
        x = p->count * 16.0f - 320.0f;
    else
        x = -(p->count * 16.0f) + 320.0f;
    if (p->flags & 4) {
        if (p->fighter != p->last_fighter || p->costume != p->last_costume) {
            int n = p->fighter * 4 + (p->costume & one);

            if (g_mode_work.images[n] != 0) {
                g_mode_work.flip[side]++;
                g_mode_work.flip[side] %= 2;
                kmLoadTexture(&g_texture_table[g_mode_work.textures[side][g_mode_work.flip[side]]], g_mode_work.images[n] + 0x220, 0, 0);
                if (0) /* SHC regalloc barrier */ if (0) g_fighters[p->side].cpu = g_fighters[p->side].cpu;
                palette_load(g_mode_work.images[n] + 0x14, side * 256 + 256, 256, 0);
                if (0) /* SHC regalloc barrier */ {
                    g_mode_work.flip[side] = 73;
                    g_mode_work.flip[side] = 74; g_mode_work.flip[side] = 75; g_mode_work.flip[side] = 76;
                    g_mode_work.flip[side] = 77; g_mode_work.flip[side] = 78; g_mode_work.flip[side] = 79;
                    g_mode_work.flip[side] = 80; g_mode_work.flip[side] = 81; g_mode_work.flip[side] = 82;
                    g_mode_work.textures[side][0] = 83; g_mode_work.textures[side][0] = 84;
                    g_mode_work.textures[side][0] = 85; g_mode_work.textures[side][0] = 86;
                    g_mode_work.textures[side][0] = 87; g_mode_work.textures[side][0] = 88;
                    g_mode_work.textures[side][0] = 89; g_mode_work.textures[side][0] = 90;
                    g_mode_work.textures[side][0] = 91; g_mode_work.textures[side][0] = 92;
                    g_mode_work.textures[side][0] = 93; g_match_rule = 20; g_match_rule = 20;
                    g_match_rule = 20; g_match_rule = 20; g_match_rule = 20; g_match_rule = 20;
                    g_match_rule = 20; g_match_rule = 20; g_match_rule = 20; g_match_rule = 20;
                    g_match_rule = 20; g_match_rule = 20; g_match_rule = 20; g_match_rule = 20;
                    g_match_rule = 20; g_match_rule = 20; g_match_rule = 20; g_match_rule = 20;
                }
                if (0) /* SHC regalloc barrier */ {
                    g_mode_work.images[n] = 94; g_mode_work.images[n] = 95; g_mode_work.images[n] = 96;
                    g_mode_work.images[n] = 97; g_mode_work.images[n] = 98; g_mode_work.images[n] = 99;
                    g_mode_work.images[n] = 100; g_mode_work.images[n] = 101; g_mode_work.images[n] = 102;
                    g_mode_work.images[n] = 103;
                }
                p->last_fighter = p->fighter;
                p->last_costume = p->costume;
            }
        }
    }
    select_draw_portrait(g_select_portrait_x[mode] + x, 170.0f, 1.0f, g_mode_work.textures[side][g_mode_work.flip[side]], side + 1);
    if (p->fighter == 21) {
        hud_draw_icon(g_select_portrait_x[mode] + x + 12.0f, 225.0f, 1.2f, 24.0f, 4);
        hud_draw_icon(g_select_portrait_x[mode] + x - 12.0f, 225.0f, 1.3f, 24.0f, 4);
    }
    if (0) /* SHC regalloc barrier */ q->fighter = 131;
    if (0) q->fighter = 132;
    if (0) q->fighter = 133;
    if (p->count >= 20) {
        render_gradient_box(&g_select_panel_boxes[mode][0], g_select_panel_colors[0], 2, 0x0C000000);
        render_gradient_box(&g_select_panel_boxes[mode][1], g_select_panel_colors[1], 2, 0x0C000000);
        render_gradient_box(&g_select_panel_boxes[mode][2], g_select_panel_colors[2], 2, 0x0C000000);
        render_gradient_box(&g_select_panel_boxes[mode][3], g_select_panel_colors[3], 2, 0x0C000000);
        if (0) /* SHC regalloc barrier */ ((void (*)())text_printf_centered)();
        if (0) g_select_message_x[mode] = 301.0f;
        if (0) g_select_message_x[mode] = 302.0f;
        x = 150.0f;
        if (g_mode_work.models[p->fighter][2] != 0 && p->panel_state != 2
            && (!(q->flags & 4) || q->fighter != p->fighter || q->costume != 2)
            && p->weapon == -1 && g_system_paused == 0) {
            int n;

            if ((i = g_match_rule) == 11 || i == 13) {
                if (p->pad == &g_fighters[0].pad)
                    n = 0;
                else
                    n = one;
            } else if (g_fighters[p->side].cpu != 0)
                n = 1 - p->side;
            else
                n = p->side;
            text_printf(g_select_third_model_hint_style, x, 0, 255, 255, 0xFF40FF40);
            if (g_system_port_types[input_get_player_port(n)] & 128) {
                text_printf_centered(g_select_message_x[mode], 205.0f, g_select_third_model_press_text_alternate_pad);
                text_printf_centered(g_select_message_x[mode] + 2.0f, 207.0f, g_select_third_model_press_shadow_fmt, 140.0f, 0);
            } else {
                text_printf_centered(g_select_message_x[mode], 205.0f, g_select_third_model_press_text_standard_pad);
                text_printf_centered(g_select_message_x[mode] + 2.0f, 207.0f, g_select_third_model_press_shadow_fmt, 140.0f, 0);
            }
            text_set_position(g_select_message_x[mode], 225.0f);
            text_printf(g_select_third_model_label_fmt, x, 255, 0xFF80FFFF, 0xFF40FF40);
            text_set_position(g_select_message_x[mode] + 2.0f, 227.0f);
            text_printf(g_select_third_model_label_shadow_fmt, 140.0f, 0);
            text_printf(g_select_text_argb_fmt, -1);
        }
        if (p->panel_state == 2) {

            if (p->fighter)
                name = g_character_profile_table[p->fighter].name;
            else
                name = random.c;
            if (g_system_paused == 0) {
                p->blink++;
                p->blink %= 10;
            }
            if (p->blink >= 5)
                text_printf(g_select_color_fmt, 2);
            else
                text_printf((char *)&g_select_color_fmt, 7);
            if (0) /* SHC regalloc barrier */ render_gradient_box(&g_select_panel_boxes[mode][2], g_select_panel_colors[2], 2, 0x0C000000);
            text_printf(g_select_panel_name_style, 1, 2, 255, 255);
            text_printf_centered(g_select_message_x[mode], 245.0f, g_select_panel_name_fmt, x, name);
            g_mode_work.fade[side][p->fighter] = 255;
            if (0) /* SHC regalloc barrier */ g_select_message_x[mode] = 311.0f;
        } else {
            float z = 100.0f;

            for (i = 0; i < 22; i++) {
                char *name;
                float d;

                if (i)
                    name = g_character_profile_table[i].name;
                else
                    name = random.c;
                d = z;
                if (0) /* SHC regalloc barrier */ x++;
                if (0) if (0) x++;
                if (i == p->fighter)
                    d = x;
                if (g_mode_work.fade[side][i] > 0) {
                    text_printf(g_select_panel_name_fade_style, 1, 2, 7, g_mode_work.fade[side][i]);
                    text_printf_centered(g_select_message_x[mode], 245.0f, g_select_panel_name_fmt, d, name);
                    z += 1.0f;
                }
            }
        }
        if (p->weapon != -1) {
            float w, xx;

            text_printf(g_select_weapon_name_style, 1, 255);
            w = text_measure(g_select_weapon_name_measure_fmt, g_select_weapon_labels[p->weapon]);
            if (0) /* SHC regalloc barrier */ q = q;
            xx = side * 320 - w;
            text_set_position(xx + 270.0f, 225.0f);
            if (0) /* SHC regalloc barrier */ xx = w;
            text_printf(g_select_weapon_name_fmt, x, 16, g_select_weapon_labels[p->weapon]);
            text_set_position(xx + 268.0f, 223.0f);
            text_printf(g_select_weapon_name_fmt, 151.0f, 255, g_select_weapon_labels[p->weapon]);
        }
    }
    for (i = 0; i < 22; i++) {
        g_mode_work.fade[side][i] -= 20;
        if (g_mode_work.fade[side][i] < 0)
            g_mode_work.fade[side][i] = 0;
    }
    g_mode_work.fade[side][p->fighter] += 60;
    if (g_mode_work.fade[side][p->fighter] > 255)
        g_mode_work.fade[side][p->fighter] = 255;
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

void select_draw_simple_screen(void)
{
    float y0;
    char *name;
    int i;

    text_set_proportional(1);
    {
        Box b;
        b.x = 70.0f;
        b.y = 47.0f;
        b.w = 500.0f;
        b.h = 40.0f;
        b.z = 100.0f;
        menu_draw_rounded_outline(&b, 15.0f, 0xFF000000);
        --b.x;
        --b.y;
        b.z = b.z + 1.0f;
        menu_draw_rounded_box(&b, 15.0f, 0xB0000080);
    }
    text_printf(g_select_title_style, 255, 11, 0.6f);
    text_printf_centered(320.0f, 58.0f, g_select_character_title, 150.0f);
    text_printf(g_select_scale_fmt, 1.0f);
    {
        Box b;
        Colors c;
        c = g_select_versus_bar_colors;
        y0 = 200.0f;
        if (g_match_rule == 1)
            y0 = 160.0f;
        b.w = 80.0f;
        b.x = 320.0f - b.w / 2.0f;
        b.y = y0 + 20.0f;
        b.z = 120.0f;
        b.h = 20.0f;
        text_printf_centered(320.0f, y0, g_select_versus_mark_text, 150.0f);
        menu_draw_slanted_bar(&b, 8.0f, c.c);
    }
    for (i = 0; i < 2; i++) {
        Pick *p = &g_mode_work.pick[i];
        Portrait s;
        Box b;
        float x0;
        float x, y;

        if (p->panel_state == 0)
            continue;
        s.w = 62.0f;
        s.h = 88.0f;
        s.x = i * 320.0f + 160.0f; x0 = i * 320.0f;
        s.y = 170.0f;
        s.z = 200.0f;
        s.tex = g_select_icon_texture_ids[p->fighter * 2 + (p->costume & 1)];
        s.scale = 1.3f;
        s.alpha = 1.0f;
        s.light = 0.9f;
        menu_draw_character_icon(&s);
        if (p->costume == 2 && p->fighter != 0) {
            text_printf_centered(s.x + 2.0f, s.y + 32.0f, g_select_third_costume_shadow_fmt, 6, 32, 210.0f);
            text_printf_centered(s.x, s.y + 30.0f, g_select_third_costume_fmt, 255, 215.0f);
        }
        b.x = s.x - s.w * s.scale / 2.0f + -10.0f;
        b.y = s.y - s.h * s.scale / 2.0f + -10.0f;
        b.w = s.w * s.scale + 20.0f;
        b.h = s.h * s.scale + 20.0f;
        b.z = s.z + -10.0f;
        menu_draw_rounded_box(&b, 10.0f, i != 0 ? 0x8000E000 : 0x80E0E000);
        x = i * 320 + 160;
        y = s.h * s.scale / 2.0f + 186.0f;
        if (p->fighter)
            name = g_character_profile_table[p->fighter].name;
        else
            name = g_select_random_label;
        text_printf_centered(x, y, g_select_character_name_shadow_fmt, 100.0f, 16, name);
        if (p->panel_state == 2) {
            if (g_system_paused == 0) {
                p->blink++;
                p->blink %= 10;
            }
            if (p->blink >= 5)
                text_printf(g_select_color_fmt, 2);
            else
                text_printf(g_select_color_fmt, 7);
        } else {
            text_printf(g_select_color_fmt, 7);
        }
        text_printf_centered(x - 2.0f, y - 2.0f, g_select_character_name_fmt, 150.0f, 255, name);
        if (p->weapon != -1) {
            text_printf(g_select_weapon_name_style, 1, 255);
            if (0) /* SHC regalloc barrier */ text_printf(g_select_scale_fmt, -2.0f);
            text_printf_centered(x0 + 160.0f, s.y + s.h * s.scale / 2.0f, g_select_weapon_name_fmt, 300.0f, 16, g_select_weapon_labels[p->weapon]);
            text_printf_centered(x0 + 158.0f, s.y + s.h * s.scale / 2.0f - 2.0f, g_select_weapon_name_fmt, 302.0f, 255, g_select_weapon_labels[p->weapon]);
        }
    }
}

void select_draw_background(void)
{
    Rect5 r;
    int col[4];
    Mesh *m;
    unsigned int i;
    int j;

    r = g_select_background_rect;
    {
    int *t = (int *)(g_select_mode_colors + g_match_rule);
    col[0] = col[1] = col[2] = col[3] = t[2];
    }
    render_gradient_box(&r, col, 0, 0);
    m = &g_mode_work.mesh[0];
    select_transform_background_mesh(m);
    select_draw_background_mesh(m->v, m->shift);
    if (g_system.paused != -1) {
        m->ry += 0.0001f;
        m->shift += 0.01f;
    }
    if (m->shift > 1.0f) {
        m->shift -= 1.0f;
    }
    m = &g_mode_work.mesh[1];
    select_transform_background_mesh(m);
    select_draw_background_mesh(m->v, m->shift);
    if (g_system.paused != -1) {
        m->ry -= 0.0001f;
        m->shift += 0.01f;
        if (0) /* SHC regalloc barrier */ m = 0;
    }
    if (m->shift > 1.0f) {
        m->shift -= 1.0f;
    }
    for (i = 0; i < 3; i++) {
        Light *l = &g_mode_work.lights[i];
        float a = l->a;
        float b = l->b;
        float c = l->c;

        for (j = 0; j < 10; j++) {
            l->y = 50.0f * math_sin_turns(b / l->db) + 15.0f * math_cos_turns(a / l->db);
            l->x = 50.0f * math_sin_turns(a / l->da) + 15.0f * math_cos_turns(b / l->da);
            l->z = 50.0f * math_sin_turns(c / l->dc) + 330.0f;
            select_draw_light_flare(l, j * 10 + 10);
            a += 0.3f;
            b += 0.3f;
            c += 0.3f;
        }
        if (g_system.paused != -1) {
            l->a++;
            l->b++;
            l->c++;
        }
    }
}

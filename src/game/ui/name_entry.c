/* @unit 8c0f99e0-8c0fb7a0 @data 8c137b0c-8c137b4c @fill NOP:00 -round=zero -speed */
#include "game/opening_setup.h"

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef struct {
    short letter, cursor;
    char name[4];
    short length, pressed, finish_timer, fly_frame, just_filled, skip_fly;
    float ring_radius;
    short press_frame;
    int score;
    int ranking_kind;
    int rank;
} NameEntry;

typedef struct {
    int character, costume;
    int wins[22];
} SurvivalWork;

typedef struct {
    char unk_00[6];
    unsigned short repeat;
} Pad;

typedef struct {
    int time;
    short h, m, s;
} Clock;

typedef union { unsigned int u; unsigned char b[4]; } Color;

typedef struct {
    Pad *pad[25];
    int rule;
    char unk_68[0x98 - 0x68];
    int game_time;
} MatchState;

extern MatchState g_match;
extern SurvivalWork g_battle_mode_work;
extern char s_name_entry_fmt_letter_font[];
extern int g_font_texture_word;
extern float g_font_large_glyph_uvs[][4];
extern NameEntry *g_name_entry_work;

extern void text_printf(char *fmt, ...);
extern void render_unpack_uv16(float *src, Vec4 *dst);
extern void render_submit_color_strip(Vec4 *v, int *colors, int n, int a, int b, int c, int d);
extern void render_submit_texture_strip(Vec4 *v, Vec4 *uv, int *colors, int n, int a, int b, int c, int d, int e);
extern int ranking_find_rank(int id, int score, int mode);

extern Mtx g_view_matrix;
extern signed char g_name_entry_letters[48];
extern char s_name_entry_fmt_scale_alpha[], s_name_entry_fmt_alpha[], s_name_entry_enter_your_name[], s_name_entry_fmt_survival_rank[], s_name_entry_fmt_extra_survival_rank[], s_name_entry_fmt_wins[], s_name_entry_fmt_time_attack_rank[], s_name_entry_fmt_clear_time[];
extern float g_camera_distance, g_camera_yaw, g_camera_blend_rate, g_camera_smoothed_yaw;
extern int g_system_tick;
extern char *g_ranking_ordinals[];
extern void math_mtx_rot_zyx_inverse(Mtx *m, float x, float y, float z);
extern void math_mtx_mul(Mtx *to, Mtx *by, Mtx *from);
extern void sound_play_se(int a, int b, int c, int d);
extern void fighter_play_sound(Fighter *f, int n);
extern float math_cos_turns(float x);
extern void fighter_set_position(Fighter *f, float x, float y, float z, float angle);
extern void effect_spawn_drift_picture(Fighter *f, Vec4 *pos, int n);
extern void effect_start_metal_sparks(Fighter *f, Vec4 *pos, int n);
extern void text_set_proportional(int n);
extern void text_set_alpha(int a, int b);
extern int text_printf_centered(float x, float y, char *fmt, ...);
extern void game_time_advance(Clock *c, int n);
extern void ranking_filter_name(char *name);
extern void ranking_insert_score(char *name, int id, int score, int kind);

void name_entry_draw_ring_letter(Vec4 *pos, Vec4 *rot, int n, unsigned int color, float scale, float z, int mode)
{
    Vec4 t[4];
    Vec4 uv[4];
    Vec4 out[4];
    Vec4 v[4] = { { -0.12f, 0.16f, 0.0f, 1.0f }, { 0.12f, 0.16f, 0.0f, 1.0f }, { -0.12f, -0.16f, 0.0f, 1.0f }, { 0.12f, -0.16f, 0.0f, 1.0f } };
    int c[4];
    Mtx m2;
    Mtx m;
    Color col;
    int attr;
    int tex;
    unsigned int inf;
    float *big;
    float k;
    int i;

    text_printf(s_name_entry_fmt_letter_font);
    attr = mode | 0xB020F6;
    tex = g_font_texture_word | 0x1400000;
    render_unpack_uv16(g_font_large_glyph_uvs[n], &uv[0]);
    render_unpack_uv16(g_font_large_glyph_uvs[n] + 1, &uv[1]);
    render_unpack_uv16(g_font_large_glyph_uvs[n] + 3, &uv[2]);
    render_unpack_uv16(g_font_large_glyph_uvs[n] + 2, &uv[3]);
    math_mtx_rot_zyx_inverse(&m, rot->x, rot->y, rot->z);
    m.m30 = pos->x;
    m.m31 = pos->y;
    m.m32 = pos->z;
    math_mtx_mul(&m2, &g_view_matrix, &m);
    ld_ext((float (*)[4])&m2);
    inf = 0x7F800000;
    big = (float *)&inf;
    for (i = 0; i < 4; i++) {
        v[i].x *= scale;
        v[i].y *= scale;
        ftrv((float *)&v[i], (float *)&t[i]);
        if (t[i].z > 0.0f) {
            out[i].z = 1.0f / t[i].z;
            out[i].x = 320.0f + t[i].x * out[i].z;
            out[i].y = 240.0f + t[i].y * out[i].z;
            out[i].z += z;
        } else {
            out[i].x = *big;
            out[i].y = *big;
            out[i].z = *big;
        }
    }
    col.u = color;
    k = 1.2f + (out[0].z - 0.411f) * 3.5294116f;
    if (k < 0.0f)
        k = 0.0f;
    if (k > 1.0f)
        k = 1.0f;
    col.b[3] = k * 255.0f;
    c[0] = c[1] = c[2] = c[3] = col.u;
    if (n == 32)
        render_submit_color_strip(out, c, 4, 2, 0x80880002, 0xC8000000, 0x949000C0);
    else
        render_submit_texture_strip(out, uv, c, 4, 2, 0x8288000A, 0xC8000000, attr, tex);
}

void name_entry_draw_flat_letter(Box *p, int n, int color, int mode)
{
    Vec4 uv[4];
    Vec4 v[4];
    int c[4];
    int attr;
    int tex;

    text_printf(s_name_entry_fmt_letter_font);
    c[0] = c[1] = c[2] = c[3] = color;
    attr = mode | 0xB020F6;
    tex = g_font_texture_word | 0x1400000;
    render_unpack_uv16(g_font_large_glyph_uvs[n], &uv[0]);
    render_unpack_uv16(g_font_large_glyph_uvs[n] + 1, &uv[1]);
    render_unpack_uv16(g_font_large_glyph_uvs[n] + 3, &uv[2]);
    render_unpack_uv16(g_font_large_glyph_uvs[n] + 2, &uv[3]);
    v[0].z = v[1].z = v[2].z = v[3].z = p->z;
    v[0].x = p->x;
    v[0].y = p->y;
    v[1].x = p->x + p->w;
    v[1].y = p->y;
    v[2].x = p->x;
    v[2].y = p->y + p->h;
    v[3].x = p->x + p->w;
    v[3].y = p->y + p->h;
    if (n == 32)
        render_submit_color_strip(v, c, 4, 2, 0x80880002, 0xC8000000, 0x949000C0);
    else
        render_submit_texture_strip(v, uv, c, 4, 2, 0x8288000A, 0xC8000000, attr, tex);
}

int name_entry_init(Fighter *f)
{
    int i;
    int score, kind;
    SurvivalWork *ct;
    int mode;
    MatchState *g;

    g_name_entry_work->letter = 0;
    g_name_entry_work->cursor = 0;
    g_name_entry_work->length = 0;
    for (i = 0; i < 4; i++) {
        g_name_entry_work->name[i] = 0;
    }
    g_name_entry_work->length = 0;
    g_name_entry_work->pressed = 0;
    g_name_entry_work->finish_timer = 0;
    g_name_entry_work->fly_frame = 0;
    g_name_entry_work->just_filled = 0;
    g_name_entry_work->skip_fly = 0;
    g_name_entry_work->ring_radius = 2.0f;
    g_name_entry_work->press_frame = 0;
    if (0) /* SHC regalloc barrier */ g_name_entry_work->name[i] = 0;
    if (0) g_name_entry_work->name[i] = 0;
    if (0) g_name_entry_work->name[i] = 0;
    if (0) g_name_entry_work->name[i] = 0;
    if (0) g_name_entry_work->name[i] = 0;
    if (0) g_name_entry_work->name[i] = 0;
    if (0) g_name_entry_work->name[i] = 0;
    if (0) g_name_entry_work->name[i] = 0;
    g = &g_match;
    mode = g->rule;
    switch (mode) {
    case 1:
        kind = 0;
        score = g->game_time;
        break;
    case 2:
        kind = 2;
        if (0) /* SHC regalloc barrier */ g_name_entry_work->just_filled = 0;
        score = g->game_time;
        break;
    case 4:
    case 5:
        kind = 0; g_battle_mode_work.character; score = 0; for (i = 0; i < 22; i++) { if (g_battle_mode_work.wins[i] > 0) score += g_battle_mode_work.wins[i]; }
        if (4 == mode)
            kind = 3;
        else
            kind = 4;
        break;
    }
    g_name_entry_work->ranking_kind = kind;
    g_name_entry_work->score = score;
    g_name_entry_work->rank = ranking_find_rank(f->character, score, kind);
    return g_name_entry_work->rank == -1;
}

#define D g_name_entry_work

int name_entry_update(Fighter *f, int on)
{
    Vec4 pos;
    Vec4 rot;
    int i;
    int moved = 0;
    int key = 0;
    float gap;
    Pad *pad = g_match.pad[f->side];

    if (D->finish_timer == 0 && D->fly_frame == 0 && D->pressed == 0) {
        int dir = ((pad->repeat & 0x400) != 0) - ((pad->repeat & 0x800) != 0);

        if (dir) {
            D->cursor += dir;
            if (D->length == 3) {
                if (D->cursor < sizeof(g_name_entry_letters) - 3)
                    D->cursor = sizeof(g_name_entry_letters) - 3;
                else if (D->cursor >= sizeof(g_name_entry_letters) - 1)
                    D->cursor = sizeof(g_name_entry_letters) - 2;
                else if (D->finish_timer == 0)
                    sound_play_se(3, f->side + 35, 0, f->side + 3);
            } else {
                if (D->cursor < 0)
                    D->cursor = sizeof(g_name_entry_letters) - 1;
                if (D->cursor >= sizeof(g_name_entry_letters))
                    D->cursor = 0;
                if (D->finish_timer == 0)
                    sound_play_se(3, f->side + 35, 0, f->side + 3);
            }
            moved = 1;
        }
        D->letter = g_name_entry_letters[D->cursor];
        if (on) {
            D->pressed = 1;
            D->press_frame = 0;
        }
    }
    if (D->pressed)
        D->press_frame++;
    if (D->press_frame > 40)
        D->pressed = 0;
    if (D->finish_timer == 0 && D->pressed != 0 && f->attack_phase == 2) {
        D->fly_frame = 1;
        if (D->letter == 101) {
            D->finish_timer = 1;
            D->pressed = 0;
            D->skip_fly = 1;
            fighter_play_sound(f, 162);
            return 0;
        } else if (D->letter == 95) {
            if (D->length > 0) {
                D->length--;
                if (0) /* SHC regalloc barrier */ g_name_entry_letters[i] = 0;
                D->name[D->length] = 0;
                key = 1;
                D->skip_fly = 1;
                fighter_play_sound(f, 162);
            } else
                D->fly_frame = 0;
            D->pressed = 0;
        } else {
            D->name[D->length] = D->letter;
            D->length++;
            key = 1;
            fighter_play_sound(f, 162);
            if (D->length == 3)
                D->just_filled = 1;
        }
        D->pressed = 0;
    }
    g_camera_distance = 4.4f;
    g_camera_state.mode = 17;
    g_camera_blend_rate = 0.2f;
    if (moved)
        g_camera_yaw = D->cursor / 48.0f;
    *(float *)((char *)f + 0x78F8) = g_camera_smoothed_yaw;
    for (i = 0; i < sizeof(g_name_entry_letters); i++) {
        float a;

        pos.x = D->ring_radius * math_cos_turns(a = i / 48.0f - 0.25f);
        pos.z = -(D->ring_radius * math_sin_turns(a));
        pos.y = 1.0f + 0.05f * math_sin_turns((g_system_tick / 2 + i) % sizeof(g_name_entry_letters) / 48.0f * 0.5f);
        rot.x = 0.0f;
        rot.z = 0.0f;
        rot.y = -i / 48.0f;
        if (i == D->cursor) {
            if (D->fly_frame == 0) {
                if (D->letter == 32)
                    name_entry_draw_ring_letter(&pos, &rot, g_name_entry_letters[i], 0x80F0F0F0, 1.8f, 10.0f, 0x94000000);
                else
                    name_entry_draw_ring_letter(&pos, &rot, g_name_entry_letters[i], 0xFFF0F0F0, 1.8f, 10.0f, 0x94000000);
                fighter_set_position(f->opponent, pos.x, pos.y, pos.z, 0.0f);
            } else {
                if (key) {
                    effect_spawn_drift_picture(f, &pos, 130);
                    effect_start_metal_sparks(f, &pos, 64);
                }
                if (D->fly_frame < 10) {
                    float s = D->fly_frame / 10.0f + 1.0f;

                    pos.x *= s;
                    pos.z *= s;
                    if (D->letter == 32)
                        name_entry_draw_ring_letter(&pos, &rot, g_name_entry_letters[i], 0x80F0F0F0, 1.8f, 10.0f, 0x84000000);
                    else
                        name_entry_draw_ring_letter(&pos, &rot, g_name_entry_letters[i], 0xFFF0F0F0, 1.8f, 10.0f, 0x84000000);
                    fighter_set_position(f->opponent, pos.x, pos.y, pos.z, 0.0f);
                    D->fly_frame++;
                } else if (D->fly_frame > 20) {
                    D->fly_frame = 0;
                    if (D->just_filled) {
                        D->just_filled = 0;
                        D->cursor = 46;
                        D->letter = g_name_entry_letters[D->cursor];
                        g_camera_yaw = D->cursor / 48.0f;
                    }
                } else {
                    Box b;
                    float x, w;
                    float t = (D->fly_frame - 10) / 10.0f;
                    float u = 2.0f - t;

                    if (D->skip_fly) {
                        D->skip_fly = 0;
                        D->fly_frame = 21;
                    } else {
                        b.w = w = u * u * 80.0f;
                        b.h = w;
                        x = (D->length - 1) * 110.0f + 210.0f;
                        b.x = (x - 320.0f) * t - b.w / 2.0f + 320.0f;
                        b.y = (1.0f - t) * 240.0f + 80.0f;
                        b.z = 1100.0f;
                        D->fly_frame++;
                        name_entry_draw_flat_letter(&b, g_name_entry_letters[i], 0xFFE8E8E8, 0x84000000);
                    }
                }
            }
        } else
            name_entry_draw_ring_letter(&pos, &rot, g_name_entry_letters[i], 0xE0F0F0F0, 1.0f, 0.0f, 0x94000000);
    }
    gap = 30.0f;
    for (i = 0; i < 3; i++) {
        Box b;

        if (D->name[i] == 0)
            continue;
        if (D->length != i + 1 || D->fly_frame == 0 || D->letter == 95 || D->finish_timer != 0) {
            b.w = 80.0f;
            b.h = 80.0f;
            if (0) /* SHC regalloc barrier */ D->length = 3;
            b.x = -(b.w / 2.0f) - gap - b.w + (b.w + gap) * i + 320.0f;
            b.y = 80.0f;
            b.z = 1000.0f;
            if (D->name[i] == 32) {
                b.w *= 0.8f;
                b.h *= 0.8f;
                name_entry_draw_flat_letter(&b, D->name[i], 0xA0F0F0F0, 0x94000000);
            } else
                name_entry_draw_flat_letter(&b, D->name[i], 0xFFE8E8E8, 0x94000000);
        }
    }
    {
        int t = g_system_tick;

        text_printf(s_name_entry_fmt_scale_alpha, 1.0f, 240);
        text_set_proportional(1);
        text_set_alpha(0x94000000, 240);
        text_printf(s_name_entry_fmt_alpha, (unsigned char)(math_sin_turns(t % 60 / 60.0f) * 40.0f + 200.0f));
    }
    text_printf_centered(320.0f, 350.0f, s_name_entry_enter_your_name, 1001.0f, 5);
    text_printf_centered(322.0f, 352.0f, s_name_entry_enter_your_name, 1000.0f, 1);
    text_printf(s_name_entry_fmt_alpha, 240);
    if (D->ranking_kind == 3 || D->ranking_kind == 4) {
        if (D->ranking_kind == 3) {
            text_printf_centered(320.0f, 50.0f, s_name_entry_fmt_survival_rank, 1001.0f, 7, 6, g_ranking_ordinals[D->rank]);
            text_printf_centered(322.0f, 52.0f, s_name_entry_fmt_survival_rank, 1000.0f, 1, 1, g_ranking_ordinals[D->rank]);
        } else {
            text_printf_centered(320.0f, 50.0f, s_name_entry_fmt_extra_survival_rank, 1001.0f, 7, 6, g_ranking_ordinals[D->rank]);
            text_printf_centered(322.0f, 52.0f, s_name_entry_fmt_extra_survival_rank, 1000.0f, 1, 1, g_ranking_ordinals[D->rank]);
        }
        text_set_proportional(0);
        text_printf_centered(320.0f, 390.0f, s_name_entry_fmt_wins, 1001.0f, 7, 4, D->score);
        text_printf_centered(322.0f, 392.0f, s_name_entry_fmt_wins, 1000.0f, 1, 1, D->score);
    } else {
        Clock ck;

        ck.time = D->score;
        game_time_advance(&ck, 0);
        text_printf_centered(320.0f, 50.0f, s_name_entry_fmt_time_attack_rank, 1001.0f, 7, 6, g_ranking_ordinals[D->rank]);
        text_printf_centered(322.0f, 52.0f, s_name_entry_fmt_time_attack_rank, 1000.0f, 1, 1, g_ranking_ordinals[D->rank]);
        text_printf_centered(320.0f, 390.0f, s_name_entry_fmt_clear_time, 1001.0f, 7, 1, 0, 4, 1, ck.h, ck.m, ck.s);
        text_printf_centered(322.0f, 392.0f, s_name_entry_fmt_clear_time, 1000.0f, 1, 1, 0, 1, 1, ck.h, ck.m, ck.s);
    }
    if (D->finish_timer) {
        D->finish_timer++;
        D->ring_radius += 0.1f;
        ranking_filter_name(D->name);
    }
    if (D->finish_timer > 80) {
        ranking_insert_score(D->name, f->character, D->score, D->ranking_kind);
        return 1;
    }
    return 0;
}

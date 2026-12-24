/* @unit 8c0f99e0-8c0fb7a0 @data 8c137b0c-8c137b4c @fill NOP:00 -round=zero -speed */
/* Entry of the player's initials, with letters on a turning ring. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

/* The letters stand on a ring around the fighter; the camera turns with the cursor. */
#define LETTERS_ON_RING 48.0f
#define LETTER_SPACE 32
#define LETTER_END 95 /* the END mark */
#define LETTER_DELETE 101 /* the delete mark */
#define NAME_LENGTH 3
#define LETTER_COLOR 0xFFF0F0F0
#define LETTER_COLOR_DIM 0x80F0F0F0 /* the empty letter */
#define LETTER_SCALE 1.8f
#define LETTER_LEAN 10.0f
#define LETTER_TCW 0x1400000 /* large font texture bits */
#define LETTER_TSP 0xB020F6
#define TEXT_DEPTH 1001.0f
#define SHADOW_DEPTH 1000.0f
#define SHADOW_X 322.0f /* text shadows stand 2 pixels right and below */
#define TITLE_Y 50.0f
#define RESULT_Y 390.0f
#define LETTER_SOUND 162
#define HOLD_REPEAT_FRAMES 40
#define CELL_SIZE 80.0f
#define FINISH_FRAMES 80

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

typedef union {
    unsigned int u;
    unsigned char b[4];
} Color;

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
extern void render_submit_texture_strip(Vec4 *v, Vec4 *uv, int *colors, int n, int a, int b, int c,
                                        int d, int e);
extern int ranking_find_rank(int id, int score, int mode);

extern Mtx g_view_matrix;
extern signed char g_name_entry_letters[48];
extern char s_name_entry_fmt_scale_alpha[], s_name_entry_fmt_alpha[],
    s_name_entry_enter_your_name[], s_name_entry_fmt_survival_rank[],
    s_name_entry_fmt_extra_survival_rank[], s_name_entry_fmt_wins[],
    s_name_entry_fmt_time_attack_rank[], s_name_entry_fmt_clear_time[];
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

/* Draws one letter of the turning ring: a quad with the picture of letter n, turned by rot, moved to position and put
 * into perspective. The further back the letter is, the more transparent. Letter 32, the space, is drawn as a
 * plain quad. */
void name_entry_draw_ring_letter(Vec4 *position, Vec4 *rotation, int letter, unsigned int color,
                                 float scale, float depth_bias, int mode)
{
    Vec4 view[4];
    Vec4 uv[4];
    Vec4 out[4];
    Vec4 corner[4] = {{-0.12f, 0.16f, 0.0f, 1.0f},
                      {0.12f, 0.16f, 0.0f, 1.0f},
                      {-0.12f, -0.16f, 0.0f, 1.0f},
                      {0.12f, -0.16f, 0.0f, 1.0f}};
    int colors[4];
    Mtx to_view;
    Mtx placed;
    Color tint;
    int attr;
    int texture;
    unsigned int infinity_bits;
    float *infinity;
    float alpha;
    int i;

    text_printf(s_name_entry_fmt_letter_font);
    attr = mode | LETTER_TSP;
    texture = g_font_texture_word | LETTER_TCW;
    /* The letter's place in the font texture. */
    render_unpack_uv16(g_font_large_glyph_uvs[letter], &uv[0]);
    render_unpack_uv16(g_font_large_glyph_uvs[letter] + 1, &uv[1]);
    render_unpack_uv16(g_font_large_glyph_uvs[letter] + 3, &uv[2]);
    render_unpack_uv16(g_font_large_glyph_uvs[letter] + 2, &uv[3]);
    math_mtx_rot_zyx_inverse(&placed, rotation->x, rotation->y, rotation->z);
    placed.m30 = position->x;
    placed.m31 = position->y;
    placed.m32 = position->z;
    math_mtx_mul(&to_view, &g_view_matrix, &placed);
    ld_ext((float(*)[4]) & to_view);
    infinity_bits = 0x7F800000;
    infinity = (float *)&infinity_bits;
    /* Project the corners; one behind the camera goes to infinity. */
    for (i = 0; i < 4; i++) {
        corner[i].x *= scale;
        corner[i].y *= scale;
        ftrv((float *)&corner[i], (float *)&view[i]);
        if (view[i].z > 0.0f) {
            out[i].z = 1.0f / view[i].z;
            out[i].x = SC_SCREEN_CENTER_X + view[i].x * out[i].z;
            out[i].y = SC_SCREEN_CENTER_Y + view[i].y * out[i].z;
            out[i].z += depth_bias;
        } else {
            out[i].x = *infinity;
            out[i].y = *infinity;
            out[i].z = *infinity;
        }
    }
    /* Fade with distance. */
    tint.u = color;
    alpha = 1.2f + (out[0].z - 0.411f) * 3.5294116f;
    if (alpha < 0.0f)
        alpha = 0.0f;
    if (alpha > 1.0f)
        alpha = 1.0f;
    tint.b[3] = alpha * SC_COLOR_MAX_F;
    colors[0] = colors[1] = colors[2] = colors[3] = tint.u;
    if (letter == LETTER_SPACE)
        render_submit_color_strip(out, colors, 4, 2, SC_PCW_COLOR_STRIP, SC_ISP_DEPTH_GEQUAL,
                                  SC_TSP_ALPHA_COLOR);
    else
        render_submit_texture_strip(out, uv, colors, 4, 2, SC_PCW_TEXTURE_STRIP,
                                    SC_ISP_DEPTH_GEQUAL, attr, texture);
}

void name_entry_draw_flat_letter(Box *box, int letter, int color, int mode)
{
    Vec4 uv[4];
    Vec4 v[4];
    int colors[4];
    int attr;
    int texture;

    text_printf(s_name_entry_fmt_letter_font);
    colors[0] = colors[1] = colors[2] = colors[3] = color;
    attr = mode | LETTER_TSP;
    texture = g_font_texture_word | LETTER_TCW;
    render_unpack_uv16(g_font_large_glyph_uvs[letter], &uv[0]);
    render_unpack_uv16(g_font_large_glyph_uvs[letter] + 1, &uv[1]);
    render_unpack_uv16(g_font_large_glyph_uvs[letter] + 3, &uv[2]);
    render_unpack_uv16(g_font_large_glyph_uvs[letter] + 2, &uv[3]);
    v[0].z = v[1].z = v[2].z = v[3].z = box->z;
    v[0].x = box->x;
    v[0].y = box->y;
    v[1].x = box->x + box->w;
    v[1].y = box->y;
    v[2].x = box->x;
    v[2].y = box->y + box->h;
    v[3].x = box->x + box->w;
    v[3].y = box->y + box->h;
    if (letter == LETTER_SPACE)
        render_submit_color_strip(v, colors, 4, 2, SC_PCW_COLOR_STRIP, SC_ISP_DEPTH_GEQUAL,
                                  SC_TSP_ALPHA_COLOR);
    else
        render_submit_texture_strip(v, uv, colors, 4, 2, SC_PCW_TEXTURE_STRIP, SC_ISP_DEPTH_GEQUAL,
                                    attr, texture);
}

/* Clears the name entry and works out the score of the finished mode: a time, or in survival the number of wins.
 * Returns 1 if the score has no place in the ranking, so that no name is needed. */
int name_entry_init(Fighter *fighter)
{
    int i;
    int score, kind;
    SurvivalWork *survival_work;
    int mode;
    MatchState *match;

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
    if (0) /* SHC regalloc barrier */
        g_name_entry_work->name[i] = 0;
    if (0)
        g_name_entry_work->name[i] = 0; /* SHC regalloc barrier */
    if (0)
        g_name_entry_work->name[i] = 0; /* SHC regalloc barrier */
    if (0)
        g_name_entry_work->name[i] = 0; /* SHC regalloc barrier */
    if (0)
        g_name_entry_work->name[i] = 0; /* SHC regalloc barrier */
    if (0)
        g_name_entry_work->name[i] = 0; /* SHC regalloc barrier */
    if (0)
        g_name_entry_work->name[i] = 0; /* SHC regalloc barrier */
    if (0)
        g_name_entry_work->name[i] = 0; /* SHC regalloc barrier */
    match = &g_match;
    mode = match->rule;
    switch (mode) {
    case SC_RULE_ARCADE:
        kind = SC_RANKING_ARCADE;
        score = match->game_time;
        break;
    case SC_RULE_TIME_ATTACK:
        kind = SC_RANKING_TIME_ATTACK;
        if (0) /* SHC regalloc barrier */
            g_name_entry_work->just_filled = 0;
        score = match->game_time;
        break;
    case SC_RULE_SURVIVAL:
    case SC_RULE_EXTRA_SURVIVAL:
        kind = SC_RANKING_ARCADE;
        g_battle_mode_work.character;
        score = 0;
        for (i = 0; i < 22; i++) {
            if (g_battle_mode_work.wins[i] > 0)
                score += g_battle_mode_work.wins[i];
        }
        if (SC_RULE_SURVIVAL == mode)
            kind = SC_RANKING_SURVIVAL;
        else
            kind = SC_RANKING_EXTRA_SURVIVAL;
        break;
    }
    g_name_entry_work->ranking_kind = kind;
    g_name_entry_work->score = score;
    g_name_entry_work->rank = ranking_find_rank(fighter->character, score, kind);
    return g_name_entry_work->rank == -1;
}

#define D g_name_entry_work

/* Runs one frame of the entry of three initials after a ranked score, and returns 1 when the name has been entered
 * in the ranking. on says that the player pressed the button that picks a letter.
 *
 * The letters stand on a ring round the fighter and the camera turns with the cursor. The fighter strikes to pick:
 * only when the attack becomes active does the letter fly off to its place in the name. Letter 101 ends the entry,
 * 95 deletes a letter, 32 is a space; once three letters are in, the cursor can only reach the first two of these. */
int name_entry_update(Fighter *fighter, int on)
{
    Vec4 position;
    Vec4 rot;
    int i;
    int moved = 0;
    int key = 0;
    float gap;
    Pad *pad = g_match.pad[fighter->side];

    if (D->finish_timer == 0 && D->fly_frame == 0 && D->pressed == 0) {
        /* Turn the ring. */
        int dir = ((pad->repeat & SC_PAD_RIGHT) != 0) - ((pad->repeat & SC_PAD_LEFT) != 0);

        if (dir) {
            D->cursor += dir;
            if (D->length == NAME_LENGTH) {
                if (D->cursor < sizeof(g_name_entry_letters) - NAME_LENGTH)
                    D->cursor = sizeof(g_name_entry_letters) - NAME_LENGTH;
                else if (D->cursor >= sizeof(g_name_entry_letters) - 1)
                    D->cursor = sizeof(g_name_entry_letters) - 2;
                else if (D->finish_timer == 0)
                    sound_play_se(SC_SE_BANK_MENU, fighter->side + SC_SE_CURSOR_1P, 0,
                                  fighter->side + SC_SE_VOICE_CURSOR_1P);
            } else {
                if (D->cursor < 0)
                    D->cursor = sizeof(g_name_entry_letters) - 1;
                if (D->cursor >= sizeof(g_name_entry_letters))
                    D->cursor = 0;
                if (D->finish_timer == 0)
                    sound_play_se(SC_SE_BANK_MENU, fighter->side + SC_SE_CURSOR_1P, 0,
                                  fighter->side + SC_SE_VOICE_CURSOR_1P);
            }
            moved = 1;
        }
        D->letter = g_name_entry_letters[D->cursor];
        if (on) {
            D->pressed = 1;
            D->press_frame = 0;
        }
    }
    /* A press that no attack followed is forgotten after 40 frames. */
    if (D->pressed)
        D->press_frame++;
    if (D->press_frame > HOLD_REPEAT_FRAMES)
        D->pressed = 0;
    if (D->finish_timer == 0 && D->pressed != 0 && fighter->attack_phase == SC_ATTACK_ACTIVE) {
        /* The attack is active: take the letter under the cursor. */
        D->fly_frame = 1;
        if (D->letter == LETTER_DELETE) {
            D->finish_timer = 1;
            D->pressed = 0;
            D->skip_fly = 1;
            fighter_play_sound(fighter, LETTER_SOUND);
            return 0;
        } else if (D->letter == LETTER_END) {
            if (D->length > 0) {
                D->length--;
                if (0) /* SHC regalloc barrier */
                    g_name_entry_letters[i] = 0;
                D->name[D->length] = 0;
                key = 1;
                D->skip_fly = 1;
                fighter_play_sound(fighter, LETTER_SOUND);
            } else
                D->fly_frame = 0;
            D->pressed = 0;
        } else {
            D->name[D->length] = D->letter;
            D->length++;
            key = 1;
            fighter_play_sound(fighter, LETTER_SOUND);
            if (D->length == NAME_LENGTH)
                D->just_filled = 1;
        }
        D->pressed = 0;
    }
    /* The camera follows the cursor. */
    g_camera_distance = 4.4f;
    g_camera_state.mode = SC_CAM_FREE_LOOK_SMOOTH;
    g_camera_blend_rate = 0.2f;
    if (moved)
        g_camera_yaw = D->cursor / LETTERS_ON_RING;
    *(float *)((char *)fighter + 0x78F8) = g_camera_smoothed_yaw;
    for (i = 0; i < sizeof(g_name_entry_letters); i++) {
        float angle;

        /* The ring. The chosen letter is larger, and flies in three parts: out of the ring, across the screen, and
         * into the name. */
        position.x = D->ring_radius * math_cos_turns(angle = i / LETTERS_ON_RING - 0.25f);
        position.z = -(D->ring_radius * math_sin_turns(angle));
        position.y =
            1.0f + 0.05f * math_sin_turns((g_system_tick / 2 + i) % sizeof(g_name_entry_letters) /
                                          LETTERS_ON_RING * 0.5f);
        rot.x = 0.0f;
        rot.z = 0.0f;
        rot.y = -i / LETTERS_ON_RING;
        if (i == D->cursor) {
            if (D->fly_frame == 0) {
                if (D->letter == LETTER_SPACE)
                    name_entry_draw_ring_letter(&position, &rot, g_name_entry_letters[i],
                                                LETTER_COLOR_DIM, LETTER_SCALE, LETTER_LEAN,
                                                SC_BLEND_ALPHA);
                else
                    name_entry_draw_ring_letter(&position, &rot, g_name_entry_letters[i],
                                                LETTER_COLOR, LETTER_SCALE, LETTER_LEAN,
                                                SC_BLEND_ALPHA);
                fighter_set_position(fighter->opponent, position.x, position.y, position.z, 0.0f);
            } else {
                if (key) {
                    effect_spawn_drift_picture(fighter, &position, 130);
                    effect_start_metal_sparks(fighter, &position, 64);
                }
                if (D->fly_frame < 10) {
                    float spread = D->fly_frame / 10.0f + 1.0f;

                    position.x *= spread;
                    position.z *= spread;
                    if (D->letter == LETTER_SPACE)
                        name_entry_draw_ring_letter(&position, &rot, g_name_entry_letters[i],
                                                    LETTER_COLOR_DIM, LETTER_SCALE, LETTER_LEAN,
                                                    SC_BLEND_ADD);
                    else
                        name_entry_draw_ring_letter(&position, &rot, g_name_entry_letters[i],
                                                    LETTER_COLOR, LETTER_SCALE, LETTER_LEAN,
                                                    SC_BLEND_ADD);
                    fighter_set_position(fighter->opponent, position.x, position.y, position.z,
                                         0.0f);
                    D->fly_frame++;
                } else if (D->fly_frame > 20) {
                    D->fly_frame = 0;
                    if (D->just_filled) {
                        D->just_filled = 0;
                        D->cursor = 46;
                        D->letter = g_name_entry_letters[D->cursor];
                        g_camera_yaw = D->cursor / LETTERS_ON_RING;
                    }
                } else {
                    Box box;
                    float x, w;
                    float progress = (D->fly_frame - 10) / 10.0f;
                    float u = 2.0f - progress;

                    if (D->skip_fly) {
                        D->skip_fly = 0;
                        D->fly_frame = 21;
                    } else {
                        box.w = w = u * u * 80.0f;
                        box.h = w;
                        x = (D->length - 1) * 110.0f + 210.0f;
                        box.x =
                            (x - SC_SCREEN_CENTER_X) * progress - box.w / 2.0f + SC_SCREEN_CENTER_X;
                        box.y = (1.0f - progress) * 240.0f + 80.0f;
                        box.z = 1100.0f;
                        D->fly_frame++;
                        name_entry_draw_flat_letter(&box, g_name_entry_letters[i], SC_COLOR_WHITE,
                                                    SC_BLEND_ADD);
                    }
                }
            }
        } else
            name_entry_draw_ring_letter(&position, &rot, g_name_entry_letters[i], 0xE0F0F0F0, 1.0f,
                                        0.0f, SC_BLEND_ALPHA);
    }
    /* The name so far, without a letter that is still flying. */
    gap = 30.0f;
    for (i = 0; i < NAME_LENGTH; i++) {
        Box box;

        if (D->name[i] == 0)
            continue;
        if (D->length != i + 1 || D->fly_frame == 0 || D->letter == LETTER_END ||
            D->finish_timer != 0) {
            box.w = CELL_SIZE;
            box.h = CELL_SIZE;
            if (0) /* SHC regalloc barrier */
                D->length = 3;
            box.x = -(box.w / 2.0f) - gap - box.w + (box.w + gap) * i + SC_SCREEN_CENTER_X;
            box.y = 80.0f;
            box.z = 1000.0f;
            if (D->name[i] == LETTER_SPACE) {
                box.w *= 0.8f;
                box.h *= 0.8f;
                name_entry_draw_flat_letter(&box, D->name[i], 0xA0F0F0F0, SC_BLEND_ALPHA);
            } else
                name_entry_draw_flat_letter(&box, D->name[i], SC_COLOR_WHITE, SC_BLEND_ALPHA);
        }
    }
    {
        /* The prompt, and the rank and score above and below. */
        int tick = g_system_tick;

        text_printf(s_name_entry_fmt_scale_alpha, 1.0f, 240);
        text_set_proportional(1);
        text_set_alpha(SC_BLEND_ALPHA, 240);
        text_printf(s_name_entry_fmt_alpha,
                    (unsigned char)(math_sin_turns(tick % 60 / 60.0f) * 40.0f + 200.0f));
    }
    text_printf_centered(SC_SCREEN_CENTER_X, 350.0f, s_name_entry_enter_your_name, TEXT_DEPTH, 5);
    text_printf_centered(SHADOW_X, 352.0f, s_name_entry_enter_your_name, SHADOW_DEPTH, 1);
    text_printf(s_name_entry_fmt_alpha, 240);
    if (D->ranking_kind == SC_RANKING_SURVIVAL || D->ranking_kind == SC_RANKING_EXTRA_SURVIVAL) {
        if (D->ranking_kind == SC_RANKING_SURVIVAL) {
            text_printf_centered(SC_SCREEN_CENTER_X, TITLE_Y, s_name_entry_fmt_survival_rank,
                                 TEXT_DEPTH, 7, 6, g_ranking_ordinals[D->rank]);
            text_printf_centered(SHADOW_X, TITLE_Y + 2.0f, s_name_entry_fmt_survival_rank,
                                 SHADOW_DEPTH, 1, 1, g_ranking_ordinals[D->rank]);
        } else {
            text_printf_centered(SC_SCREEN_CENTER_X, TITLE_Y, s_name_entry_fmt_extra_survival_rank,
                                 TEXT_DEPTH, 7, 6, g_ranking_ordinals[D->rank]);
            text_printf_centered(SHADOW_X, TITLE_Y + 2.0f, s_name_entry_fmt_extra_survival_rank,
                                 SHADOW_DEPTH, 1, 1, g_ranking_ordinals[D->rank]);
        }
        text_set_proportional(0);
        text_printf_centered(SC_SCREEN_CENTER_X, RESULT_Y, s_name_entry_fmt_wins, TEXT_DEPTH, 7, 4,
                             D->score);
        text_printf_centered(SHADOW_X, RESULT_Y + 2.0f, s_name_entry_fmt_wins, SHADOW_DEPTH, 1, 1,
                             D->score);
    } else {
        Clock clock;

        clock.time = D->score;
        game_time_advance(&clock, 0);
        text_printf_centered(SC_SCREEN_CENTER_X, TITLE_Y, s_name_entry_fmt_time_attack_rank,
                             TEXT_DEPTH, 7, 6, g_ranking_ordinals[D->rank]);
        text_printf_centered(SHADOW_X, TITLE_Y + 2.0f, s_name_entry_fmt_time_attack_rank,
                             SHADOW_DEPTH, 1, 1, g_ranking_ordinals[D->rank]);
        text_printf_centered(SC_SCREEN_CENTER_X, RESULT_Y, s_name_entry_fmt_clear_time, TEXT_DEPTH,
                             7, 1, 0, 4, 1, clock.h, clock.m, clock.s);
        text_printf_centered(SHADOW_X, RESULT_Y + 2.0f, s_name_entry_fmt_clear_time, SHADOW_DEPTH,
                             1, 1, 0, 1, 1, clock.h, clock.m, clock.s);
    }
    if (D->finish_timer) {
        D->finish_timer++;
        /* Done: the ring widens for 80 frames, then the score is entered. */
        D->ring_radius += 0.1f;
        ranking_filter_name(D->name);
    }
    if (D->finish_timer > FINISH_FRAMES) {
        ranking_insert_score(D->name, fighter->character, D->score, D->ranking_kind);
        return 1;
    }
    return 0;
}

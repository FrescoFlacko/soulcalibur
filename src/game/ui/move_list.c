/* @unit 8c038380-8c0393a0 @fill 00 -round=zero -speed */
/* The practice mode's screen: its camera, the list of moves with its cursor, and the demonstration of a move. */
#include "game/game_state.h"

typedef struct { short time, input; } DemoKey;
typedef struct { char *name; int unk_04; DemoKey keys[3]; } DemoMove;
typedef struct { char **rows; int count; } MoveTable;
typedef struct { MoveTable table[4][4]; char unk_080[0x20]; struct { DemoMove move[12]; } shown[5]; unsigned short closeup_zoom; short closeup_angle; unsigned short default_zoom, least_zoom; short base_angle; } CharMoves;
typedef struct { float x, y, w, h, z; } Bar;
typedef struct { int unk_00[3]; float x, y, w; } PagePlace;
typedef struct {
    int state[2];
    int cursor;
    PagePlace *place;
    int unk_10[3];
    float z;
    int flags;
} PageObject;

typedef struct {
    PageObject *object; int unk_04, kind;
    int top;                            /* 0x0C: the first row shown */
    int dir;                            /* 0x10: which way it scrolls */
    float step, offset;                 /* 0x14 */
    int close;                          /* 0x1C: the near view */
    char *names[32];                    /* 0x20 */
    int on, frame;                      /* 0xA0 */
    DemoKey *keys;
    int cursor, line;                   /* 0xAC */
    int spin;                           /* 0xB4: the turning view */
    float zoom, zoom_step, zoom_min, zoom_max;  /* 0xB8 */
    float angle, angle_step, pitch, pitch_step;     /* 0xC8 */
} MovePage;
extern MovePage g_battle_mode_work;
extern Fighter g_fighters[2];
extern CharMoves g_profile_characters[];
extern int g_system_language, g_system_tick, g_system_game_frame;
typedef struct { char pad_00[0x36]; short closeup; } HelpState;
extern HelpState g_help_state;
typedef struct { int unk_00, pick, unk_08, unk_0C; } Choice;
extern GameState g_match;
extern Camera g_camera_state;
extern int g_stage_base_index, g_system_fade_kind, g_menu_choice_index;
extern Choice g_menu_choice;
extern void bgm_play(int n), bgm_duck_volume(void);
extern float math_wrap_half_turn(float a);
extern int rand(void);
extern void hud_set_start_prompt(int n), fighter_reset_action_state(Fighter *f), fighter_start_move(Fighter *f, int n);
extern void fighter_set_position(Fighter *f, float x, float y, float z, float angle);
extern void menu_window_clear_all(void), profile_open_menu(void), effect_set_pool_active(int n), wind_update_varying();
extern Choice menu_window_update(PageObject *self, float z);
extern int g_profile_page_index, g_profile_row_count, g_profile_scroll_row;
extern unsigned short *g_match_pads[2];
extern char k_fmt_profile_scroll_down_arrow[], k_fmt_profile_scroll_up_arrow[], k_fmt_profile_text_setup[], k_fmt_profile_row[], k_fmt_profile_text_reset[];
extern char k_str_voice_list_empty_row[];
extern char g_text_alpha_mode;
extern int g_vertex_buffer_desc;
extern void cloth_push_links_along_axis();
extern void fighter_play_sound();
extern int sound_is_player_shot_playing();
extern PageObject *menu_window_get(PageObject *self);
extern void profile_build_menu_rows(int count);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void text_printf(char *fmt, ...);
extern float math_sin_turns(float angle);
extern void menu_draw_rounded_box(Bar *bar, float edge, unsigned int color);
extern void sound_play_se(int a, int b, int c, int d);
extern void kmSetUserClipping(int *list, int pass, int left, int top, int right, int bottom);

void profile_reset_view(void);
void profile_set_closeup(int no);
void profile_set_orbit_view(int no);
void profile_build_voice_list(void);
void profile_play_voice_keys(void);
CharMoves *profile_get_character_data(void);
MoveTable *profile_get_page_table(void);
void profile_count_page_rows(void);
void profile_draw_page(PageObject *self);

void profile_play_stage_music(void)
{
    bgm_play(g_stage_base_index);
    bgm_duck_volume();
}

void profile_reset_view(void)
{
    CharMoves *c = profile_get_character_data();

    g_battle_mode_work.zoom = 1.0f;
    g_battle_mode_work.zoom_min = 0.7f;
    g_battle_mode_work.zoom_max = 3.0f;
    if (c->default_zoom)
        g_battle_mode_work.zoom = c->default_zoom / 1000.0f;
    if (c->least_zoom)
        g_battle_mode_work.zoom_min = c->least_zoom / 1000.0f;
    g_battle_mode_work.angle = c->base_angle / 4096.0f + 0.0f;
    g_battle_mode_work.pitch = -0.0027777778f;
    g_battle_mode_work.zoom_step = 0.0f;
    g_battle_mode_work.pitch_step = 0.0f;
    g_battle_mode_work.angle_step = 0.0f;
}

void profile_set_closeup(int no)
{
    CharMoves *c = profile_get_character_data();

    if (no)
        g_help_state.closeup = 1;
    else
        g_help_state.closeup = 0;
    if (g_battle_mode_work.close != no) {
        profile_reset_view();
        if ((g_battle_mode_work.close = no) != 0) {
            profile_set_orbit_view(0);
            g_battle_mode_work.zoom = c->closeup_zoom / 1000.0f;
            g_battle_mode_work.angle = c->closeup_angle / 4096.0f + c->base_angle / 4096.0f;
            g_battle_mode_work.angle += 0.016666667f;
            g_battle_mode_work.cursor = g_battle_mode_work.line = g_battle_mode_work.top = 0;
        }
    }
}

void profile_set_orbit_view(int no)
{
    if (g_battle_mode_work.spin != no) {
        profile_reset_view();
        if ((g_battle_mode_work.spin = no) != 0) {
            profile_set_closeup(0);
            g_battle_mode_work.zoom = 10.0f;
            g_battle_mode_work.zoom_max = 10.0f;
            g_battle_mode_work.pitch = -0.027777777f;
            g_battle_mode_work.angle = math_wrap_half_turn((rand() & 0x7fff) * (1.0f / 32768.0f));
        }
    }
}

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define FOLLOW(have, want) ((have) += ((want) - (have)) * 0.15f)

/* Runs the screen: sets it up on the first frame, takes the page's choice and moves the camera. */
void profile_update(void)
{
    Fighter *f = &g_fighters[0], *g = &g_fighters[1];
    CharMoves *moves = profile_get_character_data();
    GameState *gs = &g_match;
    int held = gs->pad[3][0];
    Vec4 at;
    PageObject *o;
    Mtx *joint;
    int pick;
    float turn;

    hud_set_start_prompt(-1);
    if (0) pick = 0; /* SHC regalloc barrier */
    gs->pad[3][1] &= 0xfdff;
    gs->pad[3][0] &= 0xfdff;
    if (g_system_fade_kind)
        gs->pad[3][1] = gs->pad[3][0] = gs->pad[3][3] = 0;
    f->voice_tone = g->voice_tone = 0.0f;
    f->look_mode = g->look_mode = 0;
    switch (gs->scene_time) {
    case 0: {
        fighter_reset_action_state(f);
        fighter_set_position(f, gs->start_positions->x / 1000.0f, 0.0f, gs->start_positions->z / 1000.0f, moves->closeup_angle / 4096.0f + moves->base_angle / 4096.0f);
        fighter_start_move(f, 4);
        profile_build_voice_list();
        menu_window_clear_all();
        profile_open_menu();
        bgm_play(gs->stage_base_index);
        bgm_duck_volume();
        g_battle_mode_work.close = 1;
        profile_set_closeup(0);
        g_battle_mode_work.on = 0;
        g_battle_mode_work.spin = 0;
        if (gs->stage_id == 5)
            gs->wind_update = wind_update_varying;
        effect_set_pool_active(1);
    }
    }

    while (0) ; /* SHC regalloc barrier */
    o = menu_window_get(g_battle_mode_work.object);
    g_menu_choice = menu_window_update(g_battle_mode_work.object, 2100.0f);
    pick = g_menu_choice_index;
    if (o->state[0] == 2) {
        if (pick >= 0 && pick < 4 && pick != g_profile_page_index) {
            g_battle_mode_work.kind = pick;
            profile_count_page_rows();
        }
        profile_set_closeup(0);
    } else {
        switch (pick) {
        case 2:
            switch (o->state[0]) {
            case 5: profile_set_orbit_view(1); break;
            case 1: profile_set_orbit_view(0); break;
            }
            break;
        case 3:
            switch (o->state[0]) {
            case 5: profile_set_closeup(1); break;
            case 1: profile_set_closeup(0); break;
            }
            break;
        }
    }

    joint = &f->pose_matrices[2].cur;
    if (gs->scene_time == 0)
        g_camera_state.ease_rate = 1.0f;
    else
        g_camera_state.ease_rate = 0.1f;
    g_camera_state.mode = 16;
    if (!g_battle_mode_work.close && !g_battle_mode_work.spin) {
        if (held & 0x200) {
            g_battle_mode_work.zoom_step -= 0.02f;
            g_battle_mode_work.zoom_step = MAX(-0.1f, g_battle_mode_work.zoom_step);
        }
        if (held & 0x100) {
            g_battle_mode_work.zoom_step += 0.02f;
            g_battle_mode_work.zoom_step = MIN(0.1f, g_battle_mode_work.zoom_step);
        }
        if (!(held & 0x300))
            g_battle_mode_work.zoom_step *= 0.5f;
        g_battle_mode_work.zoom += g_battle_mode_work.zoom_step;
        g_battle_mode_work.zoom = MAX(g_battle_mode_work.zoom_min, g_battle_mode_work.zoom);
        if (0) g_battle_mode_work.zoom = 1000.0f; /* SHC regalloc barrier */
        g_battle_mode_work.zoom = MIN(g_battle_mode_work.zoom_max, g_battle_mode_work.zoom);
        if (held & 0x400) {
            g_battle_mode_work.angle_step -= 0.001f;
            g_battle_mode_work.angle_step = MAX(0.005f, g_battle_mode_work.angle_step);
        }
        if (held & 0x800) {
            g_battle_mode_work.angle_step += 0.001f;
            {
                float limit = -0.005f, now = g_battle_mode_work.angle_step;

                g_battle_mode_work.angle_step = MIN(limit, now);
            }
        }
        if (!(held & 0xc00))
            g_battle_mode_work.angle_step *= 0.5f;
        if (0) g_battle_mode_work.zoom = 1.0f; /* SHC regalloc barrier */
        g_battle_mode_work.angle += g_battle_mode_work.angle_step;
    }

    if (g_battle_mode_work.spin) {
        float c, s;

        g_battle_mode_work.angle += 0.0002f;
        fsca((int)((g_battle_mode_work.angle + 0.2f) * 65536.0f), &s, &c);
        at.x = gs->start_positions->x / 1000.0f + c * 3.0f;
        at.z = gs->start_positions->z / 1000.0f + s * 3.0f;
        at.y = 2.0f;
        fsca(gs->scene_time << 1, &s, &c);
        g_battle_mode_work.pitch = s * 0.0416666642f + -0.0194444433f;
    } else {
        float c, s, x, z, dx, dz;

        x = 0.14f;
        if (0) g_battle_mode_work.zoom = 1000.0f; /* SHC regalloc barrier */
        z = 0.0f;
        if (0) at.x = z; /* SHC regalloc barrier */
        if (0) at.x = s;
        fsca(-(moves->base_angle << 4), &s, &c);
        dx = c * x - s * z;
        dz = s * x + c * z;
        if (0) g_battle_mode_work.zoom = -0.1f; /* SHC regalloc barrier */
        if (g_battle_mode_work.close) {
            if (0) g_battle_mode_work.zoom = -0.1f; /* SHC regalloc barrier */
            at.x = joint->x;
            at.z = joint->z;
            at.y = joint->y + -0.03f;
        } else {
            float y = -((g_battle_mode_work.zoom - 1.0f) * 0.2f) + -0.1f;

            at.x = joint->x + dx;
            at.z = joint->z + dz;
            at.y = joint->y + y;
            g_battle_mode_work.on = 0;
        }
    }

    g_battle_mode_work.angle = math_wrap_half_turn(g_battle_mode_work.angle);
    g_battle_mode_work.pitch = math_wrap_half_turn(g_battle_mode_work.pitch);
    turn = g_battle_mode_work.angle - g_camera_state.yaw;
    if (turn >= 0.5f)
        turn -= 1.0f;
    if (turn <= -0.5f)
        turn += 1.0f;
    g_camera_state.yaw += turn * 0.15f;
    g_camera_state.yaw = math_wrap_half_turn(g_camera_state.yaw);
    FOLLOW(g_camera_state.pitch, g_battle_mode_work.pitch);
    g_camera_state.pitch = math_wrap_half_turn(g_camera_state.pitch);
    FOLLOW(g_camera_state.distance, g_battle_mode_work.zoom);
    FOLLOW(g_camera_state.target_x, at.x);
    FOLLOW(g_camera_state.target_y, at.y);
    FOLLOW(g_camera_state.target_z, at.z);
    f->look_mode = 0;
    f->input_enabled = 0;
    profile_play_voice_keys();
}

/* Lists the moves that can be shown. */
void profile_build_voice_list(void)
{
    CharMoves *moves = profile_get_character_data();
    DemoMove *move = moves->shown[g_system_language].move;
    char **to = g_battle_mode_work.names;
    MoveTable *table;

    g_battle_mode_work.kind = 3;
    table = profile_get_page_table();
    table->rows = to;
    table->count = 1;
    *to = k_str_voice_list_empty_row; for (to++; move->name; to++) {
        *to = move->name; move++;
        table->count++;
    }
    profile_build_menu_rows(table->count);
    g_battle_mode_work.top = 0;
    g_battle_mode_work.kind = 0;
    g_battle_mode_work.top = 0;
    g_battle_mode_work.cursor = g_battle_mode_work.line = 0;
    g_battle_mode_work.dir = 0;
    g_battle_mode_work.step = g_battle_mode_work.offset = 0.0f;
    profile_count_page_rows();
}

/* Goes to the top of the page and counts its rows. */
void profile_count_page_rows(void)
{
    MoveTable *table = profile_get_page_table();
    char **row = table->rows;
    int count = 0;

    g_profile_row_count = 0;
    if (g_profile_page_index != 3) {
        while (*row) {
            row++;
            count++;
        }
        table->count = count;
    }
}

void profile_noop_stub(void)
{
}

void profile_reset_page_scroll(void)
{
    g_profile_scroll_row = 0;
}

/* Draws the page, moves its cursor and scrolls it. */
void profile_draw_page(PageObject *self)
{
    MoveTable *table = profile_get_page_table();
    PageObject *o = menu_window_get(self);
    float z = o->z;
    unsigned short *pad = g_match_pads[0];
    MovePage *page = &g_battle_mode_work;
    int held = pad[0];
    int demo = page->kind == 3;
    int below, above; /* whether there are more rows either way */
    int i;
    float x, y;
    char **row;

    if (demo)
        held = pad[3];
    if (o->flags == 2)
        return;

    y = (g_system_tick >> 3) & 3;
    if (page->top <= table->count - 9) {
        below = 1;
        text_printf_centered(320.0f, 448.0f - y, k_fmt_profile_scroll_down_arrow, z);
    } else {
        below = 0;
    }
    if (page->top > 0) {
        above = 1;
        text_printf_centered(320.0f, y + 270.0f, k_fmt_profile_scroll_up_arrow, z);
    } else {
        above = 0;
    }

    if (0) table = 0; /* SHC regalloc barrier */
    if (page->dir == 0) {
        int down, up;
        float rate;

        page->offset = 0.0f;
        rate = 5.875f;
        down = held & 0x1000;
        up = held & 0x2000;
        if (demo) {
            PagePlace *place = o->place;
            Bar bar;
            unsigned int color;
            int alpha;

            if (down && page->cursor < table->count - 2) {
                page->line++;
                page->cursor++;
                sound_play_se(3, 35, 0, 3);
                if (page->line > 6) {
                    page->line = 6;
                    page->dir = -1;
                    page->step = -5.875f;
                }
            }
            if (up && page->cursor > 0) {
                page->line--;
                page->cursor--;
                sound_play_se(3, 35, 0, 3);
                if (page->line < 0) {
                    page->line = 0;
                    page->dir = 1;
                    page->step = rate;
                }
            }
            alpha = -(math_sin_turns((g_system_game_frame % 60) / 60.0f) * 48.0f) + 80.0f;
            color = 0x808080 | alpha << 24;
            bar.x = place->x + 8.0f;
            bar.y = place->y + page->line * 23.5f + 8.0f;
            bar.w = place->w + -16.0f;
            bar.h = 26.0f;
            bar.z = z;
            menu_draw_rounded_box(&bar, 3.0f, color);
        } else {
            if (0) down = held; /* SHC regalloc barrier */
            if (0) rate++;
            if (down && below) {
                page->dir = -1;
                page->step = -5.875f;
            }
            if (up && above && page->top > 0) {
                page->dir = 1;
                page->step = rate;
            }
        }
    }

    if (0) page->dir = 1; /* SHC regalloc barrier */
    if (page->dir) {
        page->offset += page->step;
        if (((page->offset < 0.0f) ? -page->offset : page->offset) >= 23.5f) {
            if (page->dir < 0)
                page->top++;
            else
                page->top--;
            page->dir = 0;
            page->offset = 0.0f;
        }
    }
    kmSetUserClipping(&g_vertex_buffer_desc, 4, 0, 9, 19, 13);
    kmSetUserClipping(&g_vertex_buffer_desc, 2, 0, 9, 19, 13);
    x = 64.0f;
    y = page->offset + 264.5f;
    row = table->rows;
    text_printf(k_fmt_profile_text_setup, z * 1.2f, 1);
    row = &row[page->top];
    for (i = 0; i < table->count; i++) {
        int color;

        if (demo && i + page->top - 1 == page->cursor) {
            color = -0x100;
        } else {
            color = -1;
            while (0) ; /* SHC regalloc barrier */
        }
        g_text_alpha_mode = 4;
        text_printf(k_fmt_profile_row, x, y, color, *row);
        row++;
        y += 23.5f;
        if (0) i = -1; /* SHC regalloc barrier */
        if (0) page->dir = demo;
    }
    text_printf(k_fmt_profile_text_reset, 0);
}

/* Runs the page; a button starts the demonstration of the chosen move. */
void profile_voice_page_update(PageObject *self)
{
    PageObject *o = menu_window_get(self);
    int cursor;
    CharMoves *moves = profile_get_character_data();

    if (0) cursor = o->flags; /* SHC regalloc barrier */
    cursor = g_battle_mode_work.cursor;
    profile_draw_page(self);
    if (g_match_pads[0][1] & 0x240) {
        g_battle_mode_work.on = 1;
        g_battle_mode_work.frame = 0;
        g_battle_mode_work.keys = moves->shown[g_system_language].move[cursor].keys;
        g_fighters[0].expression = 0;
    }
}

/* Plays the shown move's keys back on player one. */
void profile_play_voice_keys(void) {
    int done;
    int count;
    int i;
    DemoKey *key;
    int arg;
    Fighter *f;
    short *frame;
    short input;
    if (0) g_battle_mode_work.frame = 0; /* SHC regalloc barrier */
    f = g_fighters;
    if (g_battle_mode_work.on != 0) {
        key = g_battle_mode_work.keys;
        count = 0;
        done = 0;
        for (i = 3; 0 < i; i--) {
            input = key->time;
            if ((-1) != input) {
                frame = &key->input;
                if ((*frame) == g_battle_mode_work.frame) {
                    if (input & 0x4000) {
                        cloth_push_links_along_axis(f, 0.006f);
                        input &= ~0x4000;
                    }
                    arg = input;
                    if (arg & 0x8000)
                        f->expression = arg & 0x7fff;
                    else
                        fighter_play_sound(f, arg);
                }
                key++;
                if ((*frame) < g_battle_mode_work.frame)
                    done++;
                count += 1;
            }
 if (0) g_battle_mode_work.frame = input; /* SHC regalloc barrier */
        }
        g_battle_mode_work.frame++;
        if ((count == done) && (!sound_is_player_shot_playing(1)))
            g_battle_mode_work.on = 0;
    }
    else
    {
        f->expression = 0;
    }
 if (0) g_battle_mode_work.frame = done; /* SHC regalloc barrier */
}

CharMoves *profile_get_character_data(void) {
    return &g_profile_characters[g_fighters[0].character - 1];
}

/* The shown move's row for the language in use. */
MoveTable *profile_get_page_table(void) {
    CharMoves *moves = profile_get_character_data();
    return &moves->table[g_system_language][g_profile_page_index];
}

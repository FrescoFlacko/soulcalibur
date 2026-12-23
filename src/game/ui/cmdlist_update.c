/* @unit 8c0a3fa0-8c0a5b00 @fill NOP:00 -round=zero -speed */

typedef struct { float x, y, width, height, depth; } Band;
typedef struct { unsigned int c[9]; } Frame;
typedef struct { float v[24]; } Strip;
typedef struct { unsigned int c[6]; } StripColours;
typedef struct { char c[2]; } Sides;
typedef struct { char c[12]; } Keys;
typedef struct { char c[3]; } Marks;
typedef struct { unsigned short *code; unsigned short number, who, unk_8, text; } Move;
typedef struct { char *name; char *note; char *only; char *text, *command; } MoveText;
typedef struct {
    unsigned short top;
    unsigned char page, tab;
    short unk_04, count, text, fade, slide;
    unsigned char line;
    signed char scroll;
    short marks[5];
    unsigned char tops[6];
} Page;
typedef struct Player {
    char unk_0000[0x5C14];
    int is_cpu;
    char unk_5C18[0x5C30 - 0x5C18];
    int kind;
    char unk_5C34[0x5CC4 - 0x5C34];
    int page;
    char unk_5CC8[0x5CE4 - 0x5CC8];
    int side;
    char unk_5CE8[0x5D38 - 0x5CE8];
    struct Player *other;
    char unk_5D3C[0x5D98 - 0x5D3C];
    int active;
    char unk_5D9C[0x787A - 0x5D9C];
    unsigned short pressed;
    char unk_787C[2];
    unsigned short held;
    char unk_7880[8];
    int buttons_held;
    char unk_788C[4];
    int buttons_pressed, buttons_released;
    char unk_7898[0x7CC4 - 0x7898];
    int result_kind;
    char unk_7CC8[0x7EA8 - 0x7CC8];
    int ring_edge_rules;
    char unk_7EAC[0x86DC - 0x7EAC];
} Player;
typedef struct { short unk_00, unk_02; int unk_04[3]; } Pad;
typedef struct { Pad pad[19]; int player; int unk_134; int pause_allowed; } Input;
typedef struct { char unk_00[52]; int unk_34; } Body;
typedef struct { char unk_00[12]; Body *body; int unk_10; int child; char unk_18[4]; float depth; unsigned unk_20; } Node;
typedef struct {
    unsigned char font, space, mode, alpha, unk_04, unk_05, last_mode, unk_07;
    int color;
    float x, y, z;
} Print;
typedef struct { int unk_00, unk_04, unk_08; float size, sx, sy; } Font;
typedef struct { char unk_000[0xB4]; int script; char unk_0B8[0x2EA - 0xB8]; short dummy_timer; short unk_2EC; short demo_wait; } Work;
typedef struct { char *name; char unk_04[104]; } Fighter;

extern Input g_system;
extern Player g_fighters[2];
extern Page g_cmdlist_rows[2];
extern Font g_text_layout;
extern Print g_text_state; extern unsigned g_text_color;
extern short g_cmdlist_tab_step;
extern short g_cmdlist_tab_index;
extern short g_cmdlist_demo_camera_mode;
extern short g_cmdlist_saved_camera_mode;
extern short g_cmdlist_help_page_flip;
extern short g_cmdlist_player_side;
extern float g_cmdlist_saved_camera_zoom;
extern struct { float v; } g_camera_blend_rate;
extern unsigned int g_cmdlist_demo_state;
extern unsigned short *g_cmdlist_demo_script;
extern int g_cmdlist_blink_timer;
extern int g_cmdlist_saved_counter_type;
extern int g_cmdlist_saved_ai_difficulty;
extern int g_cmdlist_tab_arrow_timer;
extern int g_battle_mode_work;
extern int g_forced_counter_type;
extern int g_command_button_display;
extern int g_system_tick;
extern int g_match_rule;
extern struct { unsigned v; } g_match_result_kind;
extern int g_system_pause_view;
extern int g_body_push_enabled;
extern struct { int  v; } g_camera_state;
extern unsigned char g_system_port_types[];
extern Move **g_cmdlist_move_tables[];
extern MoveText *g_cmdlist_move_text_tables[];
extern char *g_cmdlist_tab_labels[], *g_cmdlist_button_style_names[], *g_cmdlist_input_hint_texts[];
extern char *g_cmdlist_press_button_format, *g_cmdlist_demo_prompt_p1, *g_cmdlist_demo_prompt_p2, *g_cmdlist_exit_prompt_p1, *g_cmdlist_exit_prompt_p2;
extern unsigned int g_cmdlist_rule_shadow_colors[], g_cmdlist_rule_highlight_colors[], g_cmdlist_title_rainbow_colors[];
extern int g_box_round_all_corners[];
extern Band g_cmdlist_rule_bands[4];
extern Fighter g_character_profile_table[];
extern int g_vertex_buffer_desc;
extern Frame g_cmdlist_notice_box_colors;
extern Sides g_cmdlist_side_letters;
extern Keys g_cmdlist_demo_key_chars;
extern Marks g_cmdlist_demo_mark_chars;
extern Strip g_cmdlist_prompt_strip_vertices;
extern StripColours g_cmdlist_prompt_strip_colors;
extern char g_cmdlist_demo_unavailable_text[], g_cmdlist_notice_text_style[], g_cmdlist_press_button_fmt[], g_cmdlist_page_ornament_fmt[], g_cmdlist_note_measure_fmt[], g_cmdlist_note_fmt[],
    g_cmdlist_tab_help_style[], g_cmdlist_tab_help_restore_style[], g_cmdlist_right_arrow_fmt[], g_cmdlist_left_arrow_fmt[], g_cmdlist_tab_row_style[], g_cmdlist_tab_empty_mark_fmt[],
    g_cmdlist_tab_labels_fmt[], g_cmdlist_header_fmt[], g_cmdlist_demo_hint_combo_fmt[], g_cmdlist_demo_hint_repeat_fmt[], g_cmdlist_demo_hint_style[], g_cmdlist_demo_hint_restore_style[];

extern Node *menu_window_get(int id);
extern void menu_window_close(int id);
extern float text_measure(char *format, ...);
extern void text_printf(char *format, ...);
extern int sprintf(char *text, char *format, ...);
extern void text_printf_centered(float x, float y, char *format, ...);
extern void text_set_depth(float size);
extern int input_get_player_port(int player);
extern void sound_play_se(int port, int bank, int program, int priority);
extern void menu_draw_gradient_box_opaque(Band *band, float size, unsigned int *colours, int *shape);
extern void render_gradient_box(Band *band, unsigned int *colours, int mode, int flags);
extern void cmdlist_build_button_glyphs(int player);
extern void text_reset(void);
extern int cmdlist_count_moves(Move *moves, int kind);
extern void kmSetUserClipping(void *buffer, int type, int left, int top, int right, int bottom);
extern int abs(int value);
extern float math_sin_turns(float angle);
extern float math_sin_angle16(short angle);
extern Move *cmdlist_draw_rows(int player, float x, float y, float depth, float dx, float dy, int cursor, Move *moves, int index,
                          int row, MoveText *texts, Node *node, int single);
extern void cmdlist_draw_panel(Band *band, unsigned int edge, unsigned int shine);
extern void cmdlist_draw_scroll_bar(float x, float y, float depth, float height, float position);
extern void ai_set_difficulty(Player *player);
extern void effect_kill_all(void), effect_pool_init(void), cmdlist_reset_fighters(void), battle_reset_fighters(void);
extern Work *ai_get_work(int number);
extern void ai_clear_input_history(Work *work);
extern void fighter_ringout_reset(Player *player), charge_reset(Player *player), effect_kill_for_fighter(Player *player);
extern void cmdlist_draw_command_text(int player, float x, float y, float size, char *text, int only, char *fallback);
extern void render_fill_polygon(int count, Strip *points, StripColours *colours, int mode, int flags);
extern void cmdlist_setup_demo_scene(Player *player, int number, int flag);
extern void ai_start_move_script(Player *player, Work *work, unsigned short *code);
extern void camera_update_battle_view(int a, int b);
void cmdlist_play_decide_sound(int second);
void cmdlist_play_cursor_sound(int second);

#define PLAYER2(p) (g_system_port_types[input_get_player_port(p)] & 0x80)

void cmdlist_update(int id)
{
    short counts[6];
    unsigned int colour;
    Node *node;
    int player;
    Player *body, *other;
    Page *page;
    int group;
    int held, pressed;
    float depth, front;
    float slide;
    Work *work;

    node = menu_window_get(id);
    colour = 0xD0D0FFFF;
    player = g_system.player;
    other = g_fighters[player].other;
    body = &g_fighters[player];
    page = &g_cmdlist_rows[player];
    group = page->page;
    held = body->held;
    pressed = body->pressed;
    g_text_layout.sx = 1.0001f;
    g_text_layout.sy = 1.0001f;
    depth = node->depth * 1.05f;
    front = depth * 1.5f;

    if (g_cmdlist_tab_step != 0) {
        Frame colours;
        Band band;
        char *text;
        float width, height;
        int step;

        colours = g_cmdlist_notice_box_colors;
        height = 60.0f;
        step = g_cmdlist_tab_step;
        text = g_cmdlist_demo_unavailable_text;
        width = text_measure(text, 0, 0, 0) + 24.0f;
        if (0) if (text) ; /* SHC regalloc barrier */
        if (step > 0) {
            float t;

            if (step > 8)
                step = 8;
            t = step / 8.0f;
            width = 16.0f + (width - 16.0f) * t;
            height = 16.0f + (60.0f - 16.0f) * t;
            band.x = 310.0f - width * 0.5f;
            band.y = 200.0f - height * 0.5f;
            band.width = width;
            if (0) if (width) ; /* SHC regalloc barrier */
            if (0) if (width) ;
            band.height = height;
            band.depth = depth * 1.1f;
            menu_draw_gradient_box_opaque(&band, 8.0f, colours.c, g_box_round_all_corners);
            if (0) if (step) ; /* SHC regalloc barrier */
            if (step == 8) {
                float size;
                unsigned int colour;

                colour = g_system_tick & 4 ? 0xFFE8E800 : 0xFFE88B17;
                size = depth * 1.6f;
                g_text_layout.size = size;
                text_printf(text, band.x + 12.0f, band.y + 10.0f, g_text_layout.size, colour);
                if (0) if (text) ; /* SHC regalloc barrier */
                if (0) if (text) ;
                text_printf(g_cmdlist_notice_text_style, 0xFFE8E8E8);
                if (g_system_tick & 16) {
                    char line[256];

                    text_set_depth(size);
                    sprintf(line, g_cmdlist_press_button_fmt, PLAYER2(player) ? 'b' : 'B');
                    text_printf_centered(310.0f, band.y + 37.0f, line);
                }
            }
            if (g_cmdlist_tab_step < 32767)
                g_cmdlist_tab_step++;
            if (g_cmdlist_tab_step > 12) if (pressed & 0x120) {
                g_cmdlist_tab_step = -7;
                sound_play_se(3, 48, 256, -1);
                if (0) if ((int)text_printf) ; /* SHC regalloc barrier */
            }
        } else {
            float t;

            t = step / -8.0f;
            width *= t;
            height *= t;
            band.x = 320.0f - width * 0.5f;
            band.y = 200.0f - height * 0.5f;
            band.width = width;
            band.height = height;
            band.depth = front;
            menu_draw_gradient_box_opaque(&band, 8.0f, colours.c, g_box_round_all_corners);
            g_cmdlist_tab_step++;
        }
        held = 0;
        pressed = 0;
    }
    if (pressed & 20) {
        cmdlist_play_decide_sound(1);
        g_command_button_display = !g_command_button_display;
    }
    cmdlist_build_button_glyphs(player);
    text_reset();
    g_text_state.z = depth;
    {
        int i;
        short *p;

        for (i = 0; i < 6; i++)
            counts[i] = cmdlist_count_moves(g_cmdlist_move_tables[group][i], body->kind);
    }
    if (g_cmdlist_demo_state == 0 || (g_cmdlist_demo_state & 0xFFFF) >= 3) {
        int tab;
        float drop;
        int index, row;
        float place;
        Move *moves;
        char *note;
        int cursor;
        Move *chosen;
        float x, y;
        float wave;
        float size, thick;

        kmSetUserClipping(&g_vertex_buffer_desc, 2, 1, 2, 17, 10);
        kmSetUserClipping(&g_vertex_buffer_desc, 4, 1, 2, 17, 10);
        if (abs(page->slide) == 0 && abs(page->scroll) < 33 && (held & 0x3000)) {
            int top, count, line, step;
            int next;

            top = page->top;
            count = page->count;
            line = page->line;
            cmdlist_play_cursor_sound(0);
            step = ((held & 0x1000) != 0) - ((held & 0x2000) != 0);
            line += step;
            if (line < 0)
                line = 0;
            else if (line >= 4.0f)
                line = 3;
            else
                step = 0;
            page->line = line;
            if (step) {
                top += step;
                if (top < 0)
                    top = count - 1;
                else if (top >= count)
                    top = 0;
                g_cmdlist_tab_index += step; next = g_cmdlist_tab_index;
                if (next < 0)
                    g_cmdlist_tab_index = 4;
                else if (next >= 5)
                    g_cmdlist_tab_index = 0;
                if (0) if (next) ; /* SHC regalloc barrier */
                page->scroll = step < 0 ? 127 : -127;
                page->top = page->tops[page->tab] = top;
            }
            held = 0;
        }
        if (page->scroll == 0 && page->slide == 0 && (held & 0xC00)) {
            int step;

{ int old = page->tab; step = ((held & 0x400) != 0) - ((held & 0x800) != 0); tab = old; }
            do {
                tab += step;
                if (tab < 0)
                    tab = 5;
                else if (tab >= 6)
                    tab = 0;
            } while (counts[tab] <= 0);
            if (tab != page->tab) {
                cmdlist_play_cursor_sound(1);
                page->tab = tab;
                page->slide = step > 0 ? 1024 : -1024;
                if (0) node->unk_20 = 1; /* SHC regalloc barrier */
                g_cmdlist_tab_arrow_timer = 54;
                *g_cmdlist_tab_labels[tab] = 22 - (step < 0) * 2;
            }
        }
        if (page->slide != 0) ; tab = page->tab;
        if (0) if ((int)text_printf) ; /* SHC regalloc barrier */
        if (page->slide != 0) {
            if (abs(page->slide) == 1024) {
                short *mark;

                page->top = *(unsigned char *)((int)page->tops + tab);
                for (mark = page->marks; mark < &page->marks[5]; mark++)
                    *mark = -1;
                page->count = counts[page->tab];
            }
            if (page->slide > 0) {
                page->slide -= 68;
                if (page->slide <= 0)
                    page->slide = 0;
                slide = (math_sin_turns((1024 - page->slide) * (0.25f / 1024) + 0.5f) + 1.0f) * 418.0f;
            } else {
                page->slide += 68;
                if (page->slide >= 0)
                    page->slide = 0;
                slide = (math_sin_turns((page->slide + 1024) * (0.25f / 1024)) - 1.0f) * 418.0f;
            }
        } else
            slide = 0.0f;
        index = page->top;
        row = g_cmdlist_tab_index;
        place = (float)(unsigned int)index / (float)(page->count - 1);
        moves = g_cmdlist_move_tables[group][tab];
        if (abs(page->scroll) <= 32) {
            int number;
            MoveText *text;

            number = page->line + page->top; number %= page->count; number = moves[number].text;
            text = g_cmdlist_move_text_tables[group]; text += number;
            if (page->text != number) {
                if (0) if (number) ; /* SHC regalloc barrier */
                if (text->note == 0 || *text->note == 0)
                    page->text = -1;
                else {
                    g_cmdlist_help_page_flip ^= 1;
                    page->text = number;
                    page->fade = 1024;
                }
            }
            if (!page->scroll)
                note = text->note;
            else
                note = 0;
        } else
            note = 0;
        if (page->scroll < 0) {
            index--;
            if (index < 0)
                index = page->count - 1;
            row--;
            if (row < 0)
                row = 4;
        }
        {
        float rate, t;

        cursor = page->scroll;
        rate = 0.25f / 127;
        if (page->scroll > 0) {
            int left;

            left = page->scroll;
            t = 0.25f - left * rate;
            drop = (math_sin_turns(t) - 1.0f) * 72.0f;
            left -= 10;
            if (left < 0)
                left = 0;
            page->scroll = left;
        } else if (page->scroll < 0) {
            int left;

            left = page->scroll;
            t = 0.75f + left * rate;
            drop = (math_sin_turns(t) + 0.0f) * 72.0f;
            left += 10;
            if (left > 0)
                left = 0;
            page->scroll = left;
        } else
            drop = 0.0f;
        }
        {
            MoveText *texts = g_cmdlist_move_text_tables[group];
            float x = slide + 32.0f, y = drop + 64.0f;

            if (g_cmdlist_blink_timer > 0)
                chosen = cmdlist_draw_rows(player, x, y, depth, slide, drop, cursor, moves, index, row,
                                      texts, node, 0);
            else
                chosen = 0;
        }
        text_reset();
        g_text_state.alpha = 4;
        text_printf(g_cmdlist_page_ornament_fmt, 320.0f, 240.0f, depth * 3.0f);
        if (0) if (note) ; /* SHC regalloc barrier */
        if (note != 0 && slide == 0.0f && page->text >= 0) {
            float scale, room, width;

            if (page->fade != 0) {
                page->fade -= 64;
                if (page->fade < 0)
                    page->fade = 0;
                if (0) *(int *)1 = 1; /* SHC regalloc barrier */
            }
            scale = (1024 - page->fade) * (1.0f / 1024);
            room = 518.0f;
            g_cmdlist_tab_arrow_timer = 0;
            g_text_state.unk_04 = 1;
            width = text_measure(g_cmdlist_note_measure_fmt, note);
            if (width > room)
                scale *= room / width;
            if (0) if (width) ; /* SHC regalloc barrier */
            scale += 0.001f;
            if (scale > 1.0f)
                scale = 1.0f;
            g_text_layout.sx = scale;
            g_text_layout.size = front;
            g_text_layout.unk_08 = 0;
            text_printf(g_cmdlist_note_fmt, 52.0f, 371.0f, g_text_layout.size, 0xFFE8E8E8, scale, 1.0f, note);
            g_text_state.unk_04 = 0;
            g_text_layout.sx = 1.001f;
            g_text_layout.size = depth;
        }
        if (g_cmdlist_tab_arrow_timer-- > 0) {
            g_text_layout.size = front;
            g_text_layout.unk_08 = 0;
            text_printf(g_cmdlist_tab_help_style, 52.0f, 369.0f, g_text_layout.size, 0xFFE8E8E8, 0.75f, 1.0f);
            text_printf(g_cmdlist_tab_labels[page->tab]);
            text_printf(g_cmdlist_tab_help_restore_style);
            g_text_layout.size = depth;
        }
        x = 251.199982f;
        y = 38.0f;
        size = node->depth * 1.08f;
        wave = math_sin_angle16((short)g_system_tick * 2560);
        {
            float swell;

            swell = (0.75f - wave) * 0.15f;
            g_text_state.z = size;
            text_printf(g_cmdlist_right_arrow_fmt, x + wave * 8.0f + 240.0f, y - swell * 12.0f, 13, 1.0f + (1.0f - wave) * 0.15f, 1.0f + swell);
            g_text_state.z = size;
            text_printf(g_cmdlist_left_arrow_fmt, x + wave * 8.0f + -34.0f, y - swell * 12.0f);
        }
        text_reset();
        g_text_state.z = size;
        {
            float at = 252.199982f;
            int i;

            text_printf(g_cmdlist_tab_row_style);
            for (i = 0; i < 6; i++) {
                if (!counts[i] && g_cmdlist_demo_state == 0)
                    text_printf(g_cmdlist_tab_empty_mark_fmt, at, 40.0f, size * 1.5f, 0x80000000, size * 2.0f, 0xFFFF2020);
                at += 42.0f;
            }
        }
        {
            char *text = g_cmdlist_tab_labels_fmt;

            g_text_layout.size = node->depth * 1.06f;
            text_printf(text, 253.199982f, 41.0f, g_text_layout.size, 0xFF000000);
            g_text_layout.size = node->depth * 1.08f;
            text_printf(text, x, 39.0f, g_text_layout.size, 0xFFE8E8E8);
        }
        text_reset();
        g_text_state.z = size;
        {
            Band band;
            float sway;

            x += page->tab * 42.0f + -9.0f;
            sway = wave * 2.0f;
            band.x = x - sway;
            if (0) if (sway) ; /* SHC regalloc barrier */
            band.y = y;
            if (0) if (sway) ; /* SHC regalloc barrier */
            if (0) if (sway) ;
            band.width = 42.0f + sway * 2.0f;
            band.height = 23.0f;
            band.depth = node->depth * 1.05f;
            menu_draw_gradient_box_opaque(&band, 8.0f, &g_cmdlist_title_rainbow_colors[(g_system_tick >> 2) % 9], g_box_round_all_corners);
        }
        {
            char *name, *format, *p;
            Sides sides;
            int mark;
            char side;
            unsigned int tint;
            char sign;

            format = g_cmdlist_header_fmt;
            name = g_character_profile_table[body->page].name;
            sides = g_cmdlist_side_letters;
            p = (char *)&sides;
            mark = player == 0 ? 6 : 4;
            if (g_match_rule == 6) {
                side = p[player];
                g_cmdlist_player_side = player;
            } else {
                g_cmdlist_player_side = body->side;
                side = p[g_cmdlist_player_side];
            }
            tint = g_cmdlist_player_side == 0 ? 0xFF40FFFF : 0xFFFF5070;
            sign = g_system_tick & 16 ? ' ' : side;
            text_printf(format, 21.0f, 45.0f, size, 0xFF000000, 1.5f, sign, 0, 0xFF000000, name);
            if (0) if (format) ; /* SHC regalloc barrier */
            if (0) if (format) ;
            if (0) ;
            text_printf(format, 19.0f, 43.0f, size * 1.2f, tint, 1.5f, sign, mark, -1, name);
        }
        g_text_color = 0xFFE8E8E8;
        {
            Band *band; int i;

            thick = size; thick *= 1.5f;
            for (i = 0; i < 2; i++) {
                g_cmdlist_rule_bands[i].depth = thick;
                render_gradient_box(&g_cmdlist_rule_bands[i], g_cmdlist_rule_shadow_colors, 2, 0xC000000);
                g_cmdlist_rule_bands[i].y += 2.0f;
                render_gradient_box(&g_cmdlist_rule_bands[i], g_cmdlist_rule_highlight_colors, 2, 0x84000000);
                g_cmdlist_rule_bands[i].y -= 2.0f;
            }
            thick /= 1.5f;
        }
        {
            Band *band = &g_cmdlist_rule_bands[2];
            if (0) if ((int)text_printf) ; /* SHC regalloc barrier */

            band->depth = node->depth * 1.01f;
            cmdlist_draw_panel(band, 0xFF505050, 0x20FFFFFF);
        }
        cmdlist_draw_scroll_bar(g_cmdlist_rule_bands[3].x, g_cmdlist_rule_bands[3].y, node->depth * 1.05f, g_cmdlist_rule_bands[3].height, place);
        if (g_cmdlist_demo_state < 1 && (pressed & 0x8020) && node->body->unk_34 == 0) {
            Node *child;

            child = menu_window_get(node->child);
            g_forced_counter_type = g_cmdlist_saved_counter_type;
            child->body->unk_34 = 0;
            node->unk_20 = 0;
            g_system.pause_allowed = 1;
            g_system_pause_view = 0;
            g_fighters[0].ring_edge_rules = 1;
            g_fighters[1].ring_edge_rules = 1;
            if (pressed & 0x8000)
                menu_window_close(node->child);
            if (g_match_rule == 6) {
                g_battle_mode_work = g_cmdlist_saved_ai_difficulty;
                ai_set_difficulty(body->other);
                effect_kill_all();
                effect_pool_init();
            }
            return;
        }
        if ((g_system_tick & 63) < 48) {
            char *text;
            float bottom = 424.0f;

            if (g_match_rule == 6)
                text = PLAYER2(player) ? g_cmdlist_demo_prompt_p2 : g_cmdlist_demo_prompt_p1;
            else
                text = PLAYER2(player) ? g_cmdlist_exit_prompt_p2 : g_cmdlist_exit_prompt_p1;
            text_printf_centered(310.0f, bottom, text, g_cmdlist_button_style_names[g_command_button_display != 0]);
        }
        node->body->unk_34 = 0;
        if (g_cmdlist_demo_state < 1 && chosen != 0 && g_match_rule == 6) if (pressed & 0x240) {
            Node *child;
            int both;

            child = menu_window_get(node->child);
            both = (g_fighters[0].kind == 19 || g_fighters[0].kind == 16) + (g_fighters[1].kind == 19 || g_fighters[1].kind == 16) * 2;
            if (both != 3) {
                Work *work;
                Player *one, *two;

                cmdlist_play_decide_sound(player);
                ai_clear_input_history(ai_get_work(0));
                ai_clear_input_history(ai_get_work(1));
                one = g_fighters;
                one->buttons_pressed = 0;
                one->buttons_held = 0;
                one->buttons_released = 0;
                g_fighters[1].buttons_pressed = 0;
                g_fighters[1].buttons_held = 0;
                g_fighters[1].buttons_released = 0;
                fighter_ringout_reset(other);
                g_match_result_kind.v = other->result_kind = body->result_kind = 0;
                charge_reset(body);
                charge_reset(other);
                g_cmdlist_demo_state = 1;
                g_system_pause_view = 3;
                node->body->unk_34 = 1; node->unk_20 = 1;
                child->body->unk_34 = 1;
                one->ring_edge_rules = 3;
                g_fighters[1].ring_edge_rules = 3;
                g_fighters[player].is_cpu = 1;
                effect_kill_all();
                effect_pool_init();
                g_cmdlist_saved_camera_mode = 2;
                g_cmdlist_saved_camera_zoom = g_camera_blend_rate.v;
                work = ai_get_work(player);
                work->demo_wait = -99;
                work->script = 0;
                g_cmdlist_demo_script = chosen->code;
                if (0) { if (one) ; if (one) ; } /* SHC regalloc barrier */
            } else {
                sound_play_se(3, 50, 0, -1);
                g_cmdlist_tab_step = 1;
            }
        }
        if (g_cmdlist_demo_state != 1) {
            Keys keys;
            Marks marks;
            char line[32];
            unsigned int n;
            unsigned int blink, a, b, c;
            char *key, *p;

            p = (char *)&keys;
            keys = g_cmdlist_demo_key_chars;
            marks = g_cmdlist_demo_mark_chars;
            n = (unsigned int)g_cmdlist_blink_timer++ >> 5;
            blink = n / 9 & 1;
            a = n / 3 % 3;
            b = n % 3;
            c = n % 12;
            key = p;
            key += c;
            if (blink == 0)
                sprintf(line, g_cmdlist_demo_hint_combo_fmt, *key, marks.c[a], p[b]);
            else
                sprintf(line, g_cmdlist_demo_hint_repeat_fmt, *key);
            if (0) if (p) ; /* SHC regalloc barrier */
            if (0) if (p) ;
            if (0) if (p) ;
            if (0) if (p) ;
            if (0) if (key) ;
            if (0) if (a) ;
            cmdlist_draw_command_text(player, 86.0f, 397.0f, -thick, line, -1, 0);
            text_printf(g_cmdlist_demo_hint_style, 132.0f, 399.0f, g_text_layout.size, colour);
            text_printf(g_cmdlist_input_hint_texts[blink == 0 ? 1 : 9]);
            text_printf(g_cmdlist_demo_hint_restore_style, 0xFFE8E8E8);
        }
        if ((g_cmdlist_demo_state & 0xFFFF) >= 2) {
            g_cmdlist_demo_state++;
            if ((g_cmdlist_demo_state & 0xFFFF) == 26) {
                g_fighters[player].is_cpu = 0;
                g_cmdlist_demo_state = 0;
                g_system_pause_view = 0;
                g_camera_blend_rate.v = g_cmdlist_saved_camera_zoom;
                g_fighters[0].ring_edge_rules = 1;
                g_fighters[1].ring_edge_rules = 1;
                battle_reset_fighters();
            }
        }
    } else {
        float slow;

        work = ai_get_work(player);
        slow = 0.8f;
        if ((g_cmdlist_demo_state & 0xFFFF) >= 2) {
            g_cmdlist_demo_state++;
            g_cmdlist_blink_timer = 0;
            node->body->unk_34 = 0;
            g_camera_state.v = g_cmdlist_saved_camera_mode;
            g_camera_blend_rate.v = slow;
            g_body_push_enabled = 1;
        } else {
            Move *chosen;
            int index, row, tab, t1, t2; float x, y, dx, dy; int cur;
            MoveText *texts; Move *moves;

            kmSetUserClipping(&g_vertex_buffer_desc, 2, 0, 0, 20, 10);
            kmSetUserClipping(&g_vertex_buffer_desc, 4, 0, 0, 20, 10);
            cur = 0;
            dy = 0.0f;
            dx = 0.0f;
            tab = page->tab;
            texts = g_cmdlist_move_text_tables[group];
            t1 = page->top;
            t2 = g_cmdlist_tab_index;
            index = t1;
            row = t2;
            moves = g_cmdlist_move_tables[group][tab];
            x = 52.0f;
            y = 32.0f;
            chosen = cmdlist_draw_rows(player, x, y, depth, dx, dy, cur, moves, index, row,
                                  texts, node, 1);
            text_reset();
            if (g_system_tick & 16) {
                Strip strip;
                StripColours colours;
                char line[128];

                strip = g_cmdlist_prompt_strip_vertices;
                colours = g_cmdlist_prompt_strip_colors;
                render_fill_polygon(6, &strip, &colours, 2, 0xC000000);
                sprintf(line, g_cmdlist_press_button_format, PLAYER2(player) ? 'b' : 'B');
                if (0) if (player) ; /* SHC regalloc barrier */
                text_printf_centered(420.0f, 430.0f, line);
            }
            if (work->script == 0) {
                if (work->demo_wait < -90) {
                    if (0) if (body) ; /* SHC regalloc barrier */
                    effect_kill_for_fighter(body);
                    cmdlist_reset_fighters();
                    cmdlist_setup_demo_scene(body, chosen->number, 1);
                    work->demo_wait = -30;
                    g_camera_blend_rate.v = 0.15f;
                } else if (!work->demo_wait) {
                    if (!work->dummy_timer)
                        g_body_push_enabled = 0;
                    else
                        g_body_push_enabled = 1;
                    ai_start_move_script(&g_fighters[player], work, g_cmdlist_demo_script);
                }
            }
            if (0) if (g_text_layout.size) ; /* SHC regalloc barrier */
            if (pressed & 0x120) {
                cmdlist_play_decide_sound(player);
                g_cmdlist_demo_state = 2;
                effect_kill_all();
                effect_pool_init();
                g_forced_counter_type = -1;
                g_body_push_enabled = 1;
                work->script = 0;
                work->dummy_timer = -1;
                g_fighters[player ^ 1].active = 1;
                cmdlist_reset_fighters();
                g_camera_state.v = 2;
                g_camera_blend_rate.v = 1.0f;
                camera_update_battle_view(-1, 0);
            } else {
                g_camera_state.v = g_cmdlist_demo_camera_mode;
                if (work->script != 0) {
                    g_camera_blend_rate.v *= slow;
                    if (g_camera_blend_rate.v < 0.08f)
                        g_camera_blend_rate.v = 0.08f;
                }
            }
        }
    }
}

void cmdlist_play_decide_sound(int second)
{
    if (!second)
        sound_play_se(3, 37, 0, 5);
    else
        sound_play_se(3, 38, 0, 6);
}

void cmdlist_play_cursor_sound(int second)
{
    if (!second)
        sound_play_se(3, 35, 0, 3);
    else
        sound_play_se(3, 36, 0, 4);
}

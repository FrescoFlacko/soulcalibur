/* @unit 8c0a30a0-8c0a3fa0 -round=zero -speed */
/* Move list: the rows, the scroll bar, and the scene of a demonstration. */
#include "game/sc_ui_defs.h"

#define ROW_COUNT 5
#define ROW_HEIGHT 72.0f
#define BAR_WIDTH 14.0f
#define BAR_CORNER 8.0f
#define COMMAND_END 0xC003 /* script word that ends a command */
#define HEIGHT_TEXT_RIGHT 493.0f

typedef struct {
    float x, y, width, height, depth;
} Band;
typedef struct {
    unsigned int c[4];
} Colours;
typedef struct {
    unsigned int c[9];
} TextColours;
typedef struct {
    float x, y, z, w;
} Point;
typedef struct {
    char unk_0000[748];
    float blade_extension;
    char unk_02F0[23564 - 752];
    int side; /* 0x5C0C */
    char unk_5C10[23600 - 23568];
    int character; /* 0x5C30 */
    char unk_5C34[23884 - 23604];
    int whip_extended;
    char unk_5D50[23960 - 23888];
    int active;
    char unk_5D9C[30908 - 23964];
    Point pos; /* 0x78BC */
    char unk_78CC[30968 - 30924];
    float angle; /* 0x78F8 */
    char unk_78FC[31788 - 30972];
    int script_counter;
    char unk_7C30[31868 - 31792];
    int throw_role;
    char unk_7C80[32488 - 31872];
    int unk_7EE8;
    char unk_7EEC[0x86DC - 0x7EEC];
} Player;

typedef struct {
    char unk_000[746];
    short dummy_timer;
} Entry;

extern unsigned int g_cmdlist_rule_shadow_colors[], g_cmdlist_rule_highlight_colors[],
    g_cmdlist_scroll_bar_colors[];
extern int g_box_round_all_corners[];
extern Colours g_cmdlist_attack_height_band_colors;
extern TextColours g_cmdlist_attack_height_colors;
extern char g_cmdlist_attack_height_text_fmt[], g_cmdlist_attack_height_letter_fmt,
    g_text_alpha_mode;
extern Player g_fighters[];
extern int g_stage_base_index;

extern void render_gradient_box(Band *band, unsigned int *colours, int mode, int flags);
extern void menu_draw_gradient_box_opaque(Band *band, float size, unsigned int *colours,
                                          int *shape);
extern void cmdlist_draw_panel(Band *band, unsigned int edge, unsigned int shine);
extern void text_set_spacing(int mode);
extern void text_printf(char *format, ...);
extern void battle_reset_fighters(void);
extern void fighter_clear_velocity(Player *player);
extern void fighter_snap_pose_to_position(Player *player);
extern void charge_reset(Player *player);
extern void fighter_reset_action_state(Player *player);
extern void fighter_force_move(Player *player, int number);
extern void pose_overlay_clear(Player *player);
extern void stage_place_fighters(int stage);
extern Entry *ai_get_work(int number);
extern void ai_clear_input_history(Entry *work);

/* A ruled line; the colours come round every three rows. */
void cmdlist_draw_rule_line(float x, float y, float depth, float width, unsigned int row)
{
    Band band;
    int step;

    band.depth = depth;
    band.height = 3.0f;
    band.width = width;
    band.y = y - 2.0f;
    band.x = x;
    step = row % 3;
    step <<= 16;
    render_gradient_box(&band, g_cmdlist_rule_shadow_colors, 2 | step, SC_BLEND_SHADE);
    band.y += 2.0f;
    render_gradient_box(&band, g_cmdlist_rule_highlight_colors, 2 | step, SC_BLEND_ADD);
    band.y -= 2.0f;
}

/* A scroll bar with its handle at a position between 0 and 1. */
void cmdlist_draw_scroll_bar(float x, float y, float depth, float height, float position)
{
    Band band;
    float size;

    band.x = x;
    band.y = y + 3.0f;
    band.width = BAR_WIDTH;
    band.height = height - 6.0f;
    band.depth = depth;
    cmdlist_draw_panel(&band, 0xFF505050, 0x20FFFFFF);
    size = 10.0f;
    band.x -= 1.0f;
    band.y += (band.height - size) * position;
    band.depth = depth * 1.05f;
    band.width = BAR_WIDTH;
    band.height = size;
    menu_draw_gradient_box_opaque(&band, BAR_CORNER, g_cmdlist_scroll_bar_colors,
                                  g_box_round_all_corners);
}

/* Draw a command string right-aligned on a bar; the result is its width. */
float cmdlist_draw_attack_heights(float x, float y, float depth, char *text)
{
    char *start = text;
    char *letter;
    float width = 0.0f;

    for (; *text; text++) {
        if (*text >= '0' && *text <= '9')
            width += 14.0f;
        else
            switch (*text) {
            case 'H':
            case 'M':
            case 'L':
            case 'T':
            case 'G':
                width += 20.0f;
                break;
            case 'K':
            case 'A':
            case 'S':
            case 'P':
                width += 30.0f;
                break;
            case '*':
                width += 14.0f;
                break;
            }
    }
    text_set_spacing(0);
    width += 2.0f;
    x += HEIGHT_TEXT_RIGHT - width;
    {
        Colours table;
        Band band;
        unsigned int *colours;

        table = g_cmdlist_attack_height_band_colors;
        colours = (unsigned int *)&table;
        band.x = x - 3.0f;
        band.y = y + 12.0f;
        band.depth = depth * 0.99f;
        band.width = width + 4.0f;
        band.height = 12.0f;
        render_gradient_box(&band, colours, 0x10002, SC_BLEND_SHADE);
        band.height = -band.height;
        render_gradient_box(&band, colours, 0x10002, SC_BLEND_SHADE);
    }
    {
        TextColours table;
        unsigned int *first = (unsigned int *)&table;
        char *format = g_cmdlist_attack_height_text_fmt;
        unsigned int edge = SC_COLOR_WHITE;

        for (letter = start; *letter; letter++) {
            g_text_alpha_mode = 4;
            if (*letter >= '0' && *letter <= '9') {
                text_printf(format, x, y, depth, *letter);
                x += 14.0f;
            } else {
                unsigned int *colours = first;
                int i = 0;

                table = g_cmdlist_attack_height_colors;
                switch (*letter) {
                case 'H':
                    i++;
                case 'M':
                    i++;
                case 'L':
                    i++;
                case 'T':
                    i++;
                case 'G':
                    text_printf(&g_cmdlist_attack_height_letter_fmt, x, y, depth, colours[i],
                                *letter, edge);
                    x += 20.0f;
                    break;
                case 'K':
                    i++;
                case 'A':
                    i++;
                case 'S':
                    i++;
                case 'P':
                    /* the same format string as above */
                    text_printf(&g_cmdlist_attack_height_letter_fmt, x, y, depth, colours[5 + i],
                                *letter, edge);
                    x += 30.0f;
                    break;
                case '*':
                    text_printf(format, x, y, depth, *letter);
                    x += 14.0f;
                    break;
                }
            }
        }
        while (0) {
            *first = edge;
        } /* SHC regalloc barrier */
    }
    g_text_alpha_mode = 0;
    return width + 1.0f;
}

/* Put both players back for a demonstration. */
void cmdlist_reset_fighters(void)
{
    Player *one, *two;

    battle_reset_fighters();
    g_fighters[0].throw_role = SC_THROW_NONE;
    g_fighters[1].throw_role = SC_THROW_NONE;
    one = &g_fighters[0];
    two = &g_fighters[1];
    fighter_clear_velocity(one);
    fighter_clear_velocity(two);
    fighter_snap_pose_to_position(one);
    fighter_snap_pose_to_position(two);
    one->blade_extension = 0.0f;
    one->whip_extended = 0;
    two->blade_extension = 0.0f;
    two->whip_extended = 0;
    charge_reset(one);
    charge_reset(two);
    fighter_reset_action_state(one);
    fighter_reset_action_state(two);
    fighter_force_move(one, 0);
    fighter_force_move(two, 0);
    pose_overlay_clear(one);
    pose_overlay_clear(two);
    stage_place_fighters(g_stage_base_index);
    one->script_counter = 0;
    two->script_counter = 0;
    ai_clear_input_history(ai_get_work(0));
    ai_clear_input_history(ai_get_work(1));
}

typedef struct {
    char unk_00[48];
    Point place;
} Joint; /* 0x40 bytes */
#define JOINTS 106

typedef struct {
    short pose, answer;
    float turn, answer_turn, distance;
    short flags, unk_12;
} Scene;

typedef struct {
    char unk_0000[468];
    Joint *joints, *old_joints; /* 0x1D4 */
    char unk_01DC[17884 - 476];
} Model;

typedef struct {
    int mode;
    char unk_04[0x58 - 4];
    float distance;
    char unk_5C[0x68 - 0x5C];
    float pitch;
    char unk_6C[0x7C - 0x6C];
    float yaw, unk_80, blend_rate;
    char unk_88[0xA8 - 0x88];
    float unk_A8;
} Camera;

typedef struct {
    unsigned short unk_0, unk_2, unk_4, scale;
} View;

extern Scene g_cmdlist_demo_scenes[];
extern Model g_fighter_models[];
extern short g_cmdlist_demo_camera_mode;
extern int g_cmdlist_demo_state, g_battle_mode_work;
extern View *g_stage_center_point;
extern Camera g_camera_state;
extern volatile int g_forced_counter_type;
extern void camera_update_battle_view(int number, int mode);
extern float math_vec3_length(Point *vector);
extern void math_vec3_normalize(Point *vector);
extern int ring_is_outside(float x, float z);
extern void fighter_set_position(Player *fighter, float x, float y, float z, float angle);

/* Puts both fighters into a posed scene and frames the camera on them */
void cmdlist_setup_demo_scene(Player *fighter, int number, int flag)
{
    register Player *other;
    register Player *actor;
    register Scene *scene;
    Model *model;
    Joint *joint;
    Entry *entry;
    int answered;
    int i;
    int j;
    float length;
    register float distance;
    Point way;

    fighter_clear_velocity(&g_fighters[0]);
    fighter_clear_velocity(&g_fighters[1]);
    pose_overlay_clear(&g_fighters[0]);
    pose_overlay_clear(&g_fighters[1]);
    if (fighter->side == 0) {
        actor = &g_fighters[0];
        other = &g_fighters[1];
        g_cmdlist_demo_camera_mode = 6;
    } else {
        other = &g_fighters[0];
        actor = &g_fighters[1];
        g_cmdlist_demo_camera_mode = 7;
    }
    scene = &g_cmdlist_demo_scenes[number - 1];
    g_cmdlist_demo_state |= scene->flags << 16;
    actor->active = 1;
    other->active = 1;
    stage_place_fighters(g_stage_base_index);
    other->unk_7EE8 = actor->unk_7EE8 = 0;
    fighter_force_move(actor, 0);
    fighter_force_move(other, 0);
    fighter_force_move(actor, scene->pose);
    if (scene->answer != -1) {
        fighter_force_move(other, scene->answer);
        answered = 1;
        g_cmdlist_demo_camera_mode = 2;
    } else {
        fighter_force_move(other, 0);
        answered = 0;
    }
    other->unk_7EE8 = actor->unk_7EE8 = 0;
    g_camera_state.mode = g_cmdlist_demo_camera_mode;
    g_camera_state.blend_rate = 0.8f;
    camera_update_battle_view(-1, 0);
    if (g_cmdlist_demo_camera_mode != 2) {
        g_camera_state.yaw = g_stage_center_point->scale / SC_FIXED_ONE;
        g_camera_state.unk_A8 = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.distance = 4.3f;
    }
    if (scene->distance < 90.0f) {
        way.x = other->pos.x - actor->pos.x;
        way.y = other->pos.y - actor->pos.y;
        way.z = other->pos.z - actor->pos.z;
        way.w = 0.0f;
        length = math_vec3_length(&way);
        math_vec3_normalize(&way);
        distance = scene->distance;
        g_battle_mode_work = 0;
        if (distance < 0.0f) {
            distance = -distance;
            g_forced_counter_type = 0;
        } else {
            g_forced_counter_type = -1;
        }
        distance -= length;
        actor->angle += scene->turn;
        other->angle += scene->answer_turn;
        if (distance > 5.0f) {
            actor->pos.x -= way.x * 1.5f;
            actor->pos.z -= way.z * 1.5f;
            way.x *= 0.25f;
            way.z *= 0.25f;
            do {
                other->pos.x += way.x;
                other->pos.z += way.z;
            } while (!ring_is_outside(other->pos.x, other->pos.z));
        } else {
            other->pos.x += distance * way.x;
            other->pos.z += way.z * distance;
        }
        fighter_set_position(actor, actor->pos.x, actor->pos.y, actor->pos.z, actor->angle);
        fighter_set_position(other, other->pos.x, other->pos.y, other->pos.z, other->angle);
        if (answered == 0) {
            model = &g_fighter_models[other->side];
            for (i = 0; i < 2; i++) {
                joint = i == 0 ? model->joints : model->old_joints;
                for (j = 0; j < JOINTS; j++) {
                    joint->place.x = other->pos.x;
                    joint->place.z = other->pos.z;
                    joint++;
                }
            }
        } else {
            fighter_set_position(other, other->pos.x, other->pos.y, other->pos.z, other->angle);
        }
    }
    while (0) { /* disabled in the original; it still holds a register */
        other->unk_7EE8 = 0;
    }
    entry = ai_get_work(actor->side);
    if (flag) {
        entry->dummy_timer = answered;
        other->active = answered;
    } else {
        entry->dummy_timer = -1;
    }
}

/* Tells whether the word after the terminating code is non-zero */
int cmdlist_get_script_followup(unsigned short *code)
{
    code += 6;
    while (*code != COMMAND_END)
        code++;
    code++;
    if (*code == 0)
        return -1;
    return 1;
}

typedef union {
    unsigned int value;
    struct {
        unsigned char blue, green, red, alpha;
    } part;
} Colour;
typedef struct {
    unsigned int c[6];
} BarColours;
typedef struct {
    unsigned int c[2];
} Pair;
typedef struct {
    unsigned short *code;
    unsigned short unk_4, who, unk_8, text;
} Move;
typedef struct {
    char *name;
    int unk_4;
    char *only;
    char *text, *command;
} MoveText;
typedef struct {
    char unk_00[6];
    short count;
    char unk_08[6];
    unsigned char line;
    char unk_0F[17];
} Page;
typedef struct {
    int unk_00, unk_04, unk_08;
    float size;
} Font;

extern short g_cmdlist_tab_step;
extern unsigned short g_system_tick;
extern unsigned int g_cmdlist_cursor_row_colors[], g_cmdlist_single_row_colors[];
extern Colour g_cmdlist_text_colors[];
extern Page g_cmdlist_rows[];
extern BarColours g_cmdlist_row_band_colors;
extern Font g_text_layout;
extern char g_cmdlist_move_number_fmt[], g_cmdlist_no_name_text[],
    g_cmdlist_move_name_measure_fmt[], g_cmdlist_move_name_fmt[];
extern float math_sin_angle16(int angle);
extern int sprintf(char *text, char *format, ...);
extern float text_measure(char *format, ...);
extern void cmdlist_draw_command_text(int player, float x, float y, float size, char *text,
                                      int only, char *fallback);
extern void menu_draw_gradient_box(Band *band, float size, unsigned int *colours, int *shape);

/* Five rows of a move list; the result is the move under the cursor */
Move *cmdlist_draw_rows(int player, float x, float y, float depth, float dx, float dy, int cursor,
                        Move *moves, int index, int row, MoveText *texts, void *node, int single)
{
    Player *body;
    int who;
    Page *page;
    Move *chosen;
    Move *move;
    MoveText *text;
    char *name;
    int i;
    int skipped;

    body = &g_fighters[player];
    who = body->character;
    if (g_cmdlist_tab_step == 0) {
        unsigned int *row_color;
        float wave;
        Colour colour;

        wave = math_sin_angle16(g_system_tick * 800);
        wave += 1.0f;
        colour.part.alpha = SC_COLOR_MAX;
        colour.part.blue = 0;
        colour.part.red = wave * 36.0f + 8.0f;
        colour.part.green = wave * 60.0f + 80.0f;
        for (row_color = g_cmdlist_cursor_row_colors;
             row_color < &g_cmdlist_cursor_row_colors[4];) {
            *row_color = colour.value;
            row_color++;
            *row_color = colour.value;
            row_color++;
        }
    }
    page = &g_cmdlist_rows[player];
    chosen = 0;
    for (i = 0; i < ROW_COUNT; i++) {
        Colour colour;

        move = &moves[index];
        if (move->who != 0 && move->who != who) {
            move = moves;
            for (skipped = 0; skipped < index && move->code; move++) {
                if (move->who == 0 || move->who == who)
                    skipped = skipped + 1;
                skipped = skipped - 1;
            }
        }
        if (move->code == 0) {
            move = moves;
            index = 0;
        }
        skipped = move->text;
        text = &texts[skipped];
        name = text->name;
        if (*name == '@') {
            name++;
            colour = g_cmdlist_text_colors[*name - '0'];
            name++;
        } else {
            colour.value = g_cmdlist_text_colors[0].value;
        }
        if (single == 0 || i == page->line) {
            {
                unsigned int colours[6];
                Band band;
                struct {
                    char c[212];
                } line;
                float scale;

                cmdlist_draw_attack_heights(x + 42.0f, y + 25.0f, depth, text->command);
                g_text_alpha_mode = 4;
                text_printf(g_cmdlist_move_number_fmt, SC_COLOR_WHITE, x + 500.0f, y + 10.0f, depth,
                            0.5f, 0.85f, 0.6f, 1.2f, index + 1);
                {
                    char *none = g_cmdlist_no_name_text;

                    if (name == 0 || *name == 0)
                        name = none;
                }
                sprintf((char *)&line, g_cmdlist_move_name_measure_fmt, name);
                scale = 486.0f / text_measure((char *)&line);
                if (scale >= 1.0f)
                    scale = 1.0f;
                g_text_alpha_mode = 4;
                sprintf((char *)&line, g_cmdlist_move_name_fmt, name);
                text_printf((char *)&line, x + 6.0f, y + 7.0f, colour.value, scale, 1.0f);
                cmdlist_draw_command_text(player * cmdlist_get_script_followup(move->code),
                                          x + 16.0f, y + 51.0f, depth, text->text, row, text->only);
                if (single == 0)
                    cmdlist_draw_rule_line(x - 8.0f, y + ROW_HEIGHT, depth, 552.0f, 1);
                *(BarColours *)colours = g_cmdlist_row_band_colors;
                band.x = x;
                band.y = y + 5.0f;
                band.width = 494.0f;
                band.height = 11.5f;
                band.depth = g_text_layout.size * 0.98f;
                render_gradient_box(&band, &colours[0], 0x10002, SC_BLEND_SHADE);
                band.y += band.height;
                render_gradient_box(&band, &colours[2], 0x10002, SC_BLEND_SHADE);
            }
            if (i - (cursor < 0) == page->line) {
                Band band;

                band.x = x;
                band.y = y;
                band.width = 544.0f;
                band.height = ROW_HEIGHT;
                band.depth = g_text_layout.size * 0.96f;
                {
                    unsigned int *shade =
                        single == 0 ? g_cmdlist_cursor_row_colors : g_cmdlist_single_row_colors;

                    menu_draw_gradient_box(&band, -8.0f, shade, g_box_round_all_corners);
                }
                chosen = move;
            }
        }
        if (++index < 0)
            index = page->count - 1;
        if (0) /* never runs; the second reference sets the original's stack slots */
            menu_draw_gradient_box(0, -8.0f, 0, g_box_round_all_corners);
        row = (row + 1) % ROW_COUNT;
        if (single == 0)
            y += ROW_HEIGHT;
    }
    return chosen;
}

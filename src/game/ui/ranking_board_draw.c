/* @unit 8c0c9a00-8c0cb8a0 @fill NOP:00 -round=zero -speed */
/* The ranking screens: survival, extra survival, arcade and time attack. */
#include "game/save.h"
#include "game/sc_ui_defs.h"

/* The boards: rows slide in from both sides, meet at ROW_X and then scroll up. */
#define CAMERA_SCALE 1000.0f /* center point units per camera unit */
#define TITLE_SLIDE_SPEED 8 /* pixels a frame the title strip slides down */
#define TITLE_SLIDE_LENGTH 720 /* pixels it slides in all */
#define TITLE_TEXT_Y 36.0f
#define MAX_WINS_SHOWN 999
#define ROW_X 81.0f /* where a row stops sliding */
#define ROW_SLIDE_SPEED 8.0f /* pixels a frame */
#define ROW_SLIDE_ALPHA 128 /* rows are half clear until they stop */
#define ROW_SHADOW_X 14.0f /* text shadow, left of the row position */
#define ROW_SHADOW_Y 2.0f
#define ROW_TEXT_X 16.0f /* text itself, left of the row position */
#define FACE_X 100.0f /* the face picture, from the row position */
#define FACE_Y 50.0f
#define FACE_SCALE 1.2f
#define ROW_BOTTOM_Y 550.0f /* below the screen */
#define ROW_LINE_X 8.0f
#define ROW_LINE_Y 12.0f
#define ROW_LINE_LENGTH 480.0f
#define TOP_ROWS 3 /* the first three rows stay at the top with a face each */
#define FACE_WIDTH 62.0f
#define FACE_HEIGHT 88.0f
#define LINE_ALPHA_MAX 128
#define STRIP_COMMAND 0x8280000A /* textured triangle strip */
#define STRIP_TSP 0x94B000C0 /* alpha blend, texture times colour; the size codes are added */
#define COLOR_WHITE_RGB 0xFFFFFF /* white without the alpha byte */

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    int state;
    int active;
    float x, y, ex, ey; /**/
    char pad_18[48 - 24];
    int count;
} Row;

typedef struct {
    int value;
    short minute, second, centi;
} Time;

typedef struct {
    float x, y, z;
    float w, h;
} Bar;

typedef struct {
    int face[2];
    Bar bar;
    unsigned int color[4];
} BarWork;

extern BarWork g_ranking_face_work[];
extern void render_gradient_box(Bar *r, unsigned int *color, int n, int m);

typedef struct {
    int unk_00[2];
    unsigned int address;
} Writer;
typedef struct {
    float x, y, w, h;
    float u, v, uw, vh;
    float z;
    unsigned int *color;
    unsigned int tsp, texture;
} ColorQuad;
typedef struct {
    unsigned int command;
    float x, y, z, u, v;
    unsigned int color;
    int offset_color;
} Vertex;

typedef struct {
    int unk_00;
    int unk_04;
    unsigned int format;
    char pad_0C[0x1C - 0x0C];
    unsigned int address;
    char pad_20[0x40 - 0x20];
} Texture;

extern Writer *g_vertex_buffer_desc;
extern Texture g_texture_table[];
void render_draw_gouraud_sprite(ColorQuad *q);

extern int g_ranking_titles_loaded;
extern int g_ranking_state;
extern char *g_ranking_title_id;
extern Row g_ranking_time_rows[19];
extern SaveState g_save_records;
extern char *g_ranking_ordinals[];
extern int g_ranking_top_row_y[3];
extern char g_text_alpha_mode;
extern char g_ranking_time_attack_title[], g_ranking_time_row_fmt[],
    g_ranking_time_row_shadow_fmt[], g_ranking_time_row_front_fmt[];
extern void kmSetUserClipping(Writer **p, int a, int x0, int y0, int x1, int y1);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void text_printf(char *fmt, ...);
extern int character_count_unlocked(void);
extern void text_set_alpha(unsigned int color, int a);
extern void math_split_time(Time *time, unsigned int value);
void ranking_draw_row_line(float x, float y, float z, int n, int level);
void ranking_draw_face(float x, float y, int tex, int alpha, float z);

typedef struct {
    int state;
    int active;
    float x, y, ex, ey;
    char pad_18[40 - 24];
    int count;
} WinRow;

typedef struct {
    int buffer;
    int loaded;
    int unk_08;
    int textures_ready;
    int textures[3];
} TitleLoader;

typedef struct {
    int frame;
    int board;
} RankingState;

extern TitleLoader g_ranking_title_loader;
extern WinRow g_ranking_survival_rows[19];
extern int g_ranking_title_textures[];
extern int g_system_mode_time;
extern int g_stage_base_index;
extern short *g_stage_center_point;
extern char g_ranking_texture_width_error_msg[], g_ranking_texture_height_error_msg[];
extern char g_ranking_survival_title[], g_ranking_win_text[], g_ranking_wins_text[],
    g_ranking_streak_row_fmt[], g_ranking_streak_row_shadow_fmt[], g_ranking_streak_row_front_fmt[];
extern char g_ranking_extra_survival_title[], g_ranking_arcade_title[];
extern int archive_get_entry(int file, int n);
extern void texture_clear_transparent_pixels(int p);
extern int scroll_load_texture(int w, int h, int format, unsigned int flags, int p);
extern int kmQueryFinishLastTextureDMA(void);
extern void stage_place_fighters(int n);
extern void stage_update(void);
extern void text_reset(void);
extern void camera_update(void);
void ranking_draw_title_strip(char *p, int y, int n, int m);
int ranking_draw(void);
void ranking_draw_survival(void);
void ranking_draw_extra_survival(void);
void ranking_draw_arcade(void);
void ranking_draw_time_attack(void);

void ranking_upload_title_textures(void)
{
    int i;
    int slot;
    int image;
    int pixels;
    int file = g_ranking_title_loader.buffer;

    for (i = 0; i < 3; i++) {
        image = archive_get_entry(file, i);
        texture_clear_transparent_pixels(image);
        pixels = image;
        pixels += 32;
        slot = scroll_load_texture(512, 64, 0x900, 0x80000001, pixels);
        while (kmQueryFinishLastTextureDMA())
            ;
        g_ranking_title_loader.textures[i] = (unsigned short)slot;
    }
    g_ranking_title_loader.textures_ready = 1;
}

int ranking_update(void)
{
    int extra;
    int limit;
    CameraState *camera;
    TitleLoader *loader;
    short *center = g_stage_center_point;

    stage_place_fighters(g_stage_base_index);
    loader = &g_ranking_title_loader;
    if (loader->loaded == 1 && loader->textures_ready == 0)
        ranking_upload_title_textures();
    stage_update();
    text_reset();
    camera = &g_camera_state;
    camera->mode = 16;
    camera->target_x = center[0] / CAMERA_SCALE;
    camera->target_y = 1.5f;
    camera->target_z = center[1] / CAMERA_SCALE;
    camera->distance = 15.0f;
    camera->pitch = -0.015625f;
    camera->yaw += 0.000244140625f;
    camera->ease_rate = 1.0f;
    camera_update();
    extra = character_count_unlocked();
    ranking_draw();
    extra -= 10;
    limit = 1500;
    limit += extra * 75;
    if (g_system_mode_time == limit - 40)
        fade_start(SC_FADE_TO_BLACK, 40);
    return g_system_mode_time > limit;
}

/* Draws the upper or lower half of texture id as a rectangle: row is 0 or 1, texture_width and texture_height are the size of the texture
 * in pixels, which the polygon header needs as codes. */
void ranking_draw_textured_row(float x, float y, float z, float width, float height, int id,
                               int row, int alpha, int texture_width, int texture_height)
{
    int width_code;
    unsigned int *address;
    unsigned int *head;
    Texture *texture;
    Vertex *vertex;
    int height_code;
    unsigned char rgba[4];
    Vertex *first;
    register unsigned int page;
    texture = &g_texture_table[id];
    switch (texture_width) {
    case 32:
        width_code = 16;
        if (0)
            width_code = 1; /* SHC regalloc barrier */
        break;
    case 64:
        goto u64;
    case 128:
        if (0)
            debug_log_stub(0, 1, 2); /* SHC regalloc barrier */
        width_code = 32;
        break;
    case 256:
        width_code = 40;
        break;
    case 512:
        width_code = 48;
        break;
    default:
        debug_print_stub(g_ranking_texture_width_error_msg);
    u64:
        width_code = 24;
        break;
    }
    switch (texture_height) {
    case 32:
        height_code = 2;
        break;
    case 64:
        goto v64;
    case 128:
        height_code = 4;
        break;
    case 256:
        if (0)
            width_code = 1; /* SHC regalloc barrier */
        height_code = 5;
        break;
    case 512:
        if (0)
            height_code = 0; /* SHC regalloc barrier */
        height_code = 6;
        break;
    default:
        debug_print_stub(g_ranking_texture_height_error_msg);
    v64:
        height_code = 3;
        break;
    }
    /* The polygon header, written through the store queue. */
    address = &g_vertex_buffer_desc->address;
    QACR0 = QACR1 = *address >> 24;
    head = (unsigned int *)((*address & QUEUE_OFFSET) | STORE_QUEUE);
    head[0] = STRIP_COMMAND;
    head[1] = SC_ISP_DEPTH_GREATER;
    head[2] = width_code | height_code | STRIP_TSP;
    head[3] = ((texture->address >> 3) & SC_TCW_ADDRESS) | texture->format;
    prefetch(head);
    first = (Vertex *)head + 1;
    vertex = first;
    vertex[1].command = SC_TA_VERTEX;
    vertex->command = SC_TA_VERTEX;
    vertex->x = x;
    vertex->y = y;
    vertex->z = z;
    vertex->u = 0.0f;
    vertex->v = row * 0.5f + 0.0f;
    vertex->color = (((unsigned char)alpha << 24) | COLOR_WHITE_RGB);
    prefetch(vertex);
    vertex++;
    vertex->x = width + x;
    vertex->y = y;
    vertex->z = z;
    vertex->u = row * 7.0f + 1.0f;
    vertex->v = row * 0.5f + 0.0f;
    vertex->color = (((unsigned char)alpha << 24) | COLOR_WHITE_RGB);
    prefetch(vertex);
    vertex++;
    vertex->x = x;
    vertex->y = y + height;
    vertex->z = z;
    vertex->u = 0.0f;
    vertex->v = row * 0.5f + 0.5f;
    vertex->color = (((unsigned char)alpha << 24) | COLOR_WHITE_RGB);
    prefetch(vertex++);
    vertex->x = x + width;
    vertex->y = y + height;
    vertex->z = z;
    vertex->u = row * 7.0f + 1.0f;
    vertex->v = row * 0.5f + 0.5f;
    vertex->color = (((unsigned char)alpha << 24) | COLOR_WHITE_RGB);
    vertex->command = SC_TA_VERTEX_END;
    prefetch(vertex);
    vertex++;
    page = QUEUE_AREA;
    page &= *address;
    page |= (unsigned int)vertex & QUEUE_OFFSET;
    *address = page;
}

void ranking_draw_title_strip(char *title, int y, int top, int picture)
{
    Sprite quad;
    int texture;
    Sprite *sprite = &quad;

    switch (picture) {
    case 1:
        top = top + 10.0f;
        break;
    }
    switch (picture) {
    case 2:
        top = top + 10.0f;
        break;
    }
    texture = g_ranking_title_textures[picture];
    sprite->x = y;
    sprite->y = top;
    sprite->z = 1.99f;
    sprite->w = SC_SCREEN_WIDTH_F;
    sprite->h = 64.0f;
    sprite->tex = texture;
    sprite->rotation = 0;
    sprite->alpha = -2;
    sprite->u = 512;
    sprite->v = 64;
    sprite->brightness = 1.0f;
    render_draw_sprite(sprite);
}

int ranking_draw(void)
{
    RankingState *ranking_state;

    kmSetUserClipping(&g_vertex_buffer_desc, 2, 0, 0, 20, 13);
    ranking_state = (RankingState *)&g_ranking_state;
    switch (ranking_state->board) {
    case SC_BOARD_SURVIVAL:
        ranking_draw_survival();
        break;
    case SC_BOARD_EXTRA_SURVIVAL:
        ranking_draw_extra_survival();
        break;
    case SC_BOARD_ARCADE:
        ranking_draw_arcade();
        break;
    case SC_BOARD_TIME_ATTACK:
        ranking_draw_time_attack();
        break;
    default:
        ranking_draw_arcade();
        break;
    }
    ranking_state->frame++;
    return ranking_state->board;
}

/* Draws the survival ranking. The rows enter one after the other, last place first: a row slides in from the
 * right, and a copy of it from the left (state 0), until both meet; then it moves down while the next one follows
 * (state 2). The first three places stop and stay at the top. */
void ranking_draw_survival(void)
{
    int title_y;
    register int above;
    register int i;
    register float x;
    register int id;
    int level;
    char buffer[8];
    char *row;
    BarWork *faces;
    int shown_frames;
    register float copy_y;
    register int wins;
    char **names;
    register float y;
    register float copy_x;

    wins = character_count_unlocked();
    if (g_ranking_titles_loaded == 1) {
        char *title = g_ranking_title_id;
        title_y = g_ranking_state * TITLE_SLIDE_SPEED - TITLE_SLIDE_LENGTH > 0
                      ? 0
                      : g_ranking_state * TITLE_SLIDE_SPEED - TITLE_SLIDE_LENGTH;
        ranking_draw_title_strip(title, title_y, 24, 0);
    }
    text_printf_centered(SC_SCREEN_CENTER_X, TITLE_TEXT_Y, g_ranking_survival_title, 1, 0);
    i = wins;
    i--;
    while (i >= 0) {
        x = g_ranking_survival_rows[i].x;
        y = g_ranking_survival_rows[i].y;
        copy_x = g_ranking_survival_rows[i].ex;
        copy_y = g_ranking_survival_rows[i].ey;
        wins = g_save_records.survival_ranking[i].score < MAX_WINS_SHOWN
                   ? g_save_records.survival_ranking[i].score
                   : MAX_WINS_SHOWN;
        if (g_ranking_survival_rows[i].active == 1) {
            switch (g_ranking_survival_rows[i].state) {
            case SC_RANKING_ROW_SLIDING:
                /* Sliding in: the row and its copy, each with a shadow. */
                x -= ROW_SLIDE_SPEED;
                copy_x += ROW_SLIDE_SPEED;
                for (row = &buffer[0]; row < &buffer[5]; row++)
                    *row = 0;
                if (wins == 1)
                    strcpy(buffer, g_ranking_win_text);
                else
                    strcpy(buffer, g_ranking_wins_text);
                text_printf(g_ranking_streak_row_fmt, ROW_SLIDE_ALPHA, 1, x - ROW_SHADOW_X,
                            y + ROW_SHADOW_Y, g_ranking_ordinals[i],
                            g_save_records.survival_ranking[i].name, wins, buffer);
                text_printf(g_ranking_streak_row_fmt, ROW_SLIDE_ALPHA, 1, copy_x - ROW_SHADOW_X,
                            copy_y + ROW_SHADOW_Y, g_ranking_ordinals[i],
                            g_save_records.survival_ranking[i].name, wins, buffer);
                text_printf(g_ranking_streak_row_fmt, ROW_SLIDE_ALPHA, 0, x - ROW_TEXT_X, y,
                            g_ranking_ordinals[i], g_save_records.survival_ranking[i].name, wins,
                            buffer);
                text_printf(g_ranking_streak_row_fmt, ROW_SLIDE_ALPHA, 0, copy_x - ROW_TEXT_X,
                            copy_y, g_ranking_ordinals[i], g_save_records.survival_ranking[i].name,
                            wins, buffer);
                id = g_save_records.survival_ranking[i].id;
                faces = &g_ranking_face_work[id];
                ranking_draw_face(x + FACE_X, y - FACE_Y, faces->face[0], (char)ROW_SLIDE_ALPHA,
                                  FACE_SCALE);
                if (0) /* SHC regalloc barrier */
                    debug_log_stub(0, id);
                ranking_draw_face(copy_x + FACE_X, copy_y - FACE_Y, faces->face[0],
                                  (char)ROW_SLIDE_ALPHA, FACE_SCALE);
                if (x < ROW_X) {
                    x = ROW_X;
                    g_ranking_survival_rows[i].state = SC_RANKING_ROW_IN_PLACE;
                }
                break;
            case SC_RANKING_ROW_IN_PLACE:
                shown_frames = g_ranking_survival_rows[i].count;
                /* In place: brighten, move down, and start the next row in time. */
                level = shown_frames * 4 + ROW_SLIDE_ALPHA;
                if ((unsigned int)level >= SC_COLOR_MAX)
                    level = SC_COLOR_MAX;
                if (!(g_ranking_state & 1))
                    y += 2.0f;
                above = i - 1;
                if (i < TOP_ROWS)
                    if (!(y < g_ranking_top_row_y[i])) {
                        y = g_ranking_top_row_y[i];
                        if (i > 0)
                            g_ranking_survival_rows[above].active = 1;
                    }
                if (above < 0)
                    above = 0;
                if (above > 0 && y > 213.0f && g_ranking_survival_rows[above].active != 1)
                    g_ranking_survival_rows[above].active = 1;
                if (y > ROW_BOTTOM_Y)
                    g_ranking_survival_rows[i].active = 0;
                ranking_draw_row_line(x + ROW_LINE_X, y + ROW_LINE_Y, ROW_LINE_LENGTH, i,
                                      shown_frames);
                if (0)
                    level = shown_frames; /* SHC regalloc barrier */
                for (row = &buffer[0]; row < &buffer[5]; row++)
                    *row = 0;
                if (wins == 1)
                    strcpy(buffer, g_ranking_win_text);
                else
                    strcpy(buffer, g_ranking_wins_text);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_streak_row_shadow_fmt, level, x - ROW_SHADOW_X,
                            y + ROW_SHADOW_Y, g_ranking_ordinals[i],
                            g_save_records.survival_ranking[i].name, wins, buffer);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_streak_row_front_fmt, level, x - ROW_TEXT_X, y,
                            g_ranking_ordinals[i], g_save_records.survival_ranking[i].name, wins,
                            buffer);
                id = g_save_records.survival_ranking[i].id;
                faces = &g_ranking_face_work[id];
                ranking_draw_face(x + FACE_X, y - FACE_Y, faces->face[0], level, FACE_SCALE);
                if (0) /* SHC regalloc barrier */
                    debug_log_stub(0, id);
                ranking_draw_face(x + 164.0f, 450.0f, faces->face[0], level, FACE_SCALE);
                g_ranking_survival_rows[i].count++;
                break;
            }
            g_ranking_survival_rows[i].x = x;
            g_ranking_survival_rows[i].y = y;
            g_ranking_survival_rows[i].ex = copy_x;
            g_ranking_survival_rows[i].ey = copy_y;
        }
        i--;
    }
}

/* Draws the extra survival ranking, in the same way as ranking_draw_survival(). */
void ranking_draw_extra_survival(void)
{
    int title_y;
    register int above;
    register int i;
    register float x;
    register int id;
    int level;
    char buffer[8];
    char *row;
    BarWork *faces;
    int shown_frames;
    register float copy_y;
    register int wins;
    char **names;
    register float y;
    register float copy_x;

    wins = character_count_unlocked();
    if (g_ranking_titles_loaded == 1) {
        char *title = g_ranking_title_id;
        title_y = g_ranking_state * TITLE_SLIDE_SPEED - TITLE_SLIDE_LENGTH > 0
                      ? 0
                      : g_ranking_state * TITLE_SLIDE_SPEED - TITLE_SLIDE_LENGTH;
        ranking_draw_title_strip(title, title_y, 24, 0);
    }
    text_printf_centered(SC_SCREEN_CENTER_X, TITLE_TEXT_Y, g_ranking_extra_survival_title, 1, 0);
    i = wins;
    i--;
    while (i >= 0) {
        x = g_ranking_survival_rows[i].x;
        y = g_ranking_survival_rows[i].y;
        copy_x = g_ranking_survival_rows[i].ex;
        copy_y = g_ranking_survival_rows[i].ey;
        wins = g_save_records.extra_survival_ranking[i].score < MAX_WINS_SHOWN
                   ? g_save_records.extra_survival_ranking[i].score
                   : MAX_WINS_SHOWN;
        if (g_ranking_survival_rows[i].active == 1) {
            switch (g_ranking_survival_rows[i].state) {
            case SC_RANKING_ROW_SLIDING:
                /* Sliding in: the row and its copy, each with a shadow. */
                x -= ROW_SLIDE_SPEED;
                copy_x += ROW_SLIDE_SPEED;
                for (row = &buffer[0]; row < &buffer[5]; row++)
                    *row = 0;
                if (wins == 1)
                    strcpy(buffer, g_ranking_win_text);
                else
                    strcpy(buffer, g_ranking_wins_text);
                text_printf(g_ranking_streak_row_fmt, ROW_SLIDE_ALPHA, 1, x - ROW_SHADOW_X,
                            y + ROW_SHADOW_Y, g_ranking_ordinals[i],
                            g_save_records.extra_survival_ranking[i].name, wins, buffer);
                text_printf(g_ranking_streak_row_fmt, ROW_SLIDE_ALPHA, 1, copy_x - ROW_SHADOW_X,
                            copy_y + ROW_SHADOW_Y, g_ranking_ordinals[i],
                            g_save_records.extra_survival_ranking[i].name, wins, buffer);
                text_printf(g_ranking_streak_row_fmt, ROW_SLIDE_ALPHA, 0, x - ROW_TEXT_X, y,
                            g_ranking_ordinals[i], g_save_records.extra_survival_ranking[i].name,
                            wins, buffer);
                text_printf(g_ranking_streak_row_fmt, ROW_SLIDE_ALPHA, 0, copy_x - ROW_TEXT_X,
                            copy_y, g_ranking_ordinals[i],
                            g_save_records.extra_survival_ranking[i].name, wins, buffer);
                id = g_save_records.extra_survival_ranking[i].id;
                faces = &g_ranking_face_work[id];
                ranking_draw_face(x + FACE_X, y - FACE_Y, faces->face[0], (char)ROW_SLIDE_ALPHA,
                                  FACE_SCALE);
                if (0) /* SHC regalloc barrier */
                    debug_log_stub(0, id);
                ranking_draw_face(copy_x + FACE_X, copy_y - FACE_Y, faces->face[0],
                                  (char)ROW_SLIDE_ALPHA, FACE_SCALE);
                if (x < ROW_X) {
                    x = ROW_X;
                    g_ranking_survival_rows[i].state = SC_RANKING_ROW_IN_PLACE;
                }
                break;
            case SC_RANKING_ROW_IN_PLACE:
                shown_frames = g_ranking_survival_rows[i].count;
                /* In place: brighten, move down, and start the next row in time. */
                level = shown_frames * 4 + ROW_SLIDE_ALPHA;
                if ((unsigned int)level >= SC_COLOR_MAX)
                    level = SC_COLOR_MAX;
                if (!(g_ranking_state & 1))
                    y += 2.0f;
                above = i - 1;
                if (i < TOP_ROWS)
                    if (!(y < g_ranking_top_row_y[i])) {
                        y = g_ranking_top_row_y[i];
                        if (i > 0)
                            g_ranking_survival_rows[above].active = 1;
                    }
                if (above < 0)
                    above = 0;
                if (above > 0 && y > 213.0f && g_ranking_survival_rows[above].active != 1)
                    g_ranking_survival_rows[above].active = 1;
                if (y > ROW_BOTTOM_Y)
                    g_ranking_survival_rows[i].active = 0;
                ranking_draw_row_line(x + ROW_LINE_X, y + ROW_LINE_Y, ROW_LINE_LENGTH, i,
                                      shown_frames);
                if (0)
                    level = shown_frames; /* SHC regalloc barrier */
                for (row = &buffer[0]; row < &buffer[5]; row++)
                    *row = 0;
                if (wins == 1)
                    strcpy(buffer, g_ranking_win_text);
                else
                    strcpy(buffer, g_ranking_wins_text);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_streak_row_shadow_fmt, level, x - ROW_SHADOW_X,
                            y + ROW_SHADOW_Y, g_ranking_ordinals[i],
                            g_save_records.extra_survival_ranking[i].name, wins, buffer);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_streak_row_front_fmt, level, x - ROW_TEXT_X, y,
                            g_ranking_ordinals[i], g_save_records.extra_survival_ranking[i].name,
                            wins, buffer);
                id = g_save_records.extra_survival_ranking[i].id;
                faces = &g_ranking_face_work[id];
                ranking_draw_face(x + FACE_X, y - FACE_Y, faces->face[0], level, FACE_SCALE);
                if (0) /* SHC regalloc barrier */
                    debug_log_stub(0, id);
                ranking_draw_face(x + 164.0f, 450.0f, faces->face[0], level, FACE_SCALE);
                g_ranking_survival_rows[i].count++;
                break;
            }
            g_ranking_survival_rows[i].x = x;
            g_ranking_survival_rows[i].y = y;
            g_ranking_survival_rows[i].ex = copy_x;
            g_ranking_survival_rows[i].ey = copy_y;
        }
        i--;
    }
}

/* Draws the arcade ranking, in the same way as ranking_draw_survival(), but with times. */
void ranking_draw_arcade(void)
{
    int title_y;
    register int above;
    register int i;
    register float x;
    register int id;
    int level;
    char *label;
    Time time;
    BarWork *faces;
    int shown_frames;
    register float copy_y;
    register int row_count;
    unsigned int score;
    char **names;
    register float y;
    register float copy_x;

    kmSetUserClipping(&g_vertex_buffer_desc, 2, 0, 0, 20, 13);
    if (g_ranking_titles_loaded == 1) {
        char *title = g_ranking_title_id;
        title_y = g_ranking_state * TITLE_SLIDE_SPEED - TITLE_SLIDE_LENGTH > 0
                      ? 0
                      : g_ranking_state * TITLE_SLIDE_SPEED - TITLE_SLIDE_LENGTH;
        ranking_draw_title_strip(title, title_y, 24, 1);
    }
    text_printf_centered(SC_SCREEN_CENTER_X, TITLE_TEXT_Y, g_ranking_arcade_title, 1, 0);
    row_count = character_count_unlocked();
    text_set_alpha(SC_BLEND_ALPHA, SC_COLOR_MAX);
    i = row_count;
    i--;
    while (i >= 0) {
        x = g_ranking_time_rows[i].x;
        y = g_ranking_time_rows[i].y;
        copy_x = g_ranking_time_rows[i].ex;
        copy_y = g_ranking_time_rows[i].ey;
        if (g_ranking_time_rows[i].active == 1) {
            switch (g_ranking_time_rows[i].state) {
            case SC_RANKING_ROW_SLIDING:
                /* Sliding in: the row and its copy, each with a shadow. */
                x -= ROW_SLIDE_SPEED;
                copy_x += ROW_SLIDE_SPEED;
                score = g_save_records.arcade_ranking[i].score;
                label = g_ranking_ordinals[i];
                math_split_time(&time, score);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_fmt, 1, ROW_SLIDE_ALPHA, x - ROW_SHADOW_X,
                            y + ROW_SHADOW_Y, label, g_save_records.arcade_ranking[i].name,
                            time.minute, time.second, time.centi);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_fmt, 1, ROW_SLIDE_ALPHA, copy_x - ROW_SHADOW_X,
                            copy_y + ROW_SHADOW_Y, label, g_save_records.arcade_ranking[i].name,
                            time.minute, time.second, time.centi);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_fmt, 0, ROW_SLIDE_ALPHA, x - ROW_TEXT_X, y, label,
                            g_save_records.arcade_ranking[i].name, time.minute, time.second,
                            time.centi);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_fmt, 0, ROW_SLIDE_ALPHA, copy_x - ROW_TEXT_X, copy_y,
                            label, g_save_records.arcade_ranking[i].name, time.minute, time.second,
                            time.centi);
                id = g_save_records.arcade_ranking[i].id;
                faces = &g_ranking_face_work[id];
                ranking_draw_face(x + FACE_X, y - FACE_Y, faces->face[0], (char)ROW_SLIDE_ALPHA,
                                  FACE_SCALE);
                if (0) /* SHC regalloc barrier */
                    debug_log_stub(0, id);
                ranking_draw_face(copy_x + FACE_X, copy_y - FACE_Y, faces->face[0],
                                  (char)ROW_SLIDE_ALPHA, FACE_SCALE);
                if (x < ROW_X) {
                    x = ROW_X;
                    g_ranking_time_rows[i].state = SC_RANKING_ROW_IN_PLACE;
                }
                break;
            case SC_RANKING_ROW_IN_PLACE:
                shown_frames = g_ranking_time_rows[i].count;
                /* In place: brighten, move down, and start the next row in time. */
                level = shown_frames * 4 + ROW_SLIDE_ALPHA;
                if ((unsigned int)level >= SC_COLOR_MAX)
                    level = SC_COLOR_MAX;
                if (!(g_ranking_state & 1))
                    y += 2.0f;
                above = i - 1;
                if (i < TOP_ROWS)
                    if (!(y < g_ranking_top_row_y[i])) {
                        y = g_ranking_top_row_y[i];
                        if (i > 0)
                            g_ranking_time_rows[above].active = 1;
                    }
                if (above < 0)
                    above = 0;
                if (above > 0 && y > 213.0f && g_ranking_time_rows[above].active != 1)
                    g_ranking_time_rows[above].active = 1;
                if (y > ROW_BOTTOM_Y)
                    g_ranking_time_rows[i].active = 0;
                ranking_draw_row_line(x + ROW_LINE_X, y + ROW_LINE_Y, ROW_LINE_LENGTH, i,
                                      shown_frames);
                score = g_save_records.arcade_ranking[i].score;
                names = &g_ranking_ordinals[i];
                math_split_time(&time, score);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_shadow_fmt, level, x - ROW_SHADOW_X,
                            y + ROW_SHADOW_Y, *names, g_save_records.arcade_ranking[i].name,
                            time.minute, time.second, time.centi);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_front_fmt, level, x - ROW_TEXT_X, y, *names,
                            g_save_records.arcade_ranking[i].name, time.minute, time.second,
                            time.centi);
                id = g_save_records.arcade_ranking[i].id;
                faces = &g_ranking_face_work[id];
                ranking_draw_face(x + FACE_X, y - FACE_Y, faces->face[0], level, FACE_SCALE);
                if (0) /* SHC regalloc barrier */
                    debug_log_stub(0, id);
                ranking_draw_face(x + 164.0f, 450.0f, faces->face[0], level, FACE_SCALE);
                g_ranking_time_rows[i].count++;
                break;
            }
            g_ranking_time_rows[i].x = x;
            g_ranking_time_rows[i].y = y;
            g_ranking_time_rows[i].ex = copy_x;
            g_ranking_time_rows[i].ey = copy_y;
        }
        i--;
    }
}

void ranking_arcade_noop_stub(void)
{
}

/* Draws the time attack ranking, in the same way as ranking_draw_survival(), but with times. */
void ranking_draw_time_attack(void)
{
    int title_y;
    register int above;
    register int i;
    register float x;
    register int id;
    int level;
    char *label;
    Time time;
    BarWork *faces;
    int shown_frames;
    register float copy_y;
    register int row_count;
    unsigned int score;
    char **names;
    register float y;
    register float copy_x;

    kmSetUserClipping(&g_vertex_buffer_desc, 2, 0, 0, 20, 13);
    if (g_ranking_titles_loaded == 1) {
        char *title = g_ranking_title_id;
        title_y = g_ranking_state * TITLE_SLIDE_SPEED - TITLE_SLIDE_LENGTH > 0
                      ? 0
                      : g_ranking_state * TITLE_SLIDE_SPEED - TITLE_SLIDE_LENGTH;
        ranking_draw_title_strip(title, title_y, 24, 2);
    }
    text_printf_centered(SC_SCREEN_CENTER_X, TITLE_TEXT_Y, g_ranking_time_attack_title, 1, 0);
    row_count = character_count_unlocked();
    text_set_alpha(SC_BLEND_ALPHA, SC_COLOR_MAX);
    i = row_count;
    i--;
    while (i >= 0) {
        x = g_ranking_time_rows[i].x;
        y = g_ranking_time_rows[i].y;
        copy_x = g_ranking_time_rows[i].ex;
        copy_y = g_ranking_time_rows[i].ey;
        if (g_ranking_time_rows[i].active == 1) {
            switch (g_ranking_time_rows[i].state) {
            case SC_RANKING_ROW_SLIDING:
                /* Sliding in: the row and its copy, each with a shadow. */
                x -= ROW_SLIDE_SPEED;
                copy_x += ROW_SLIDE_SPEED;
                score = g_save_records.time_attack_ranking[i].score;
                label = g_ranking_ordinals[i];
                math_split_time(&time, score);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_fmt, 1, ROW_SLIDE_ALPHA, x - ROW_SHADOW_X,
                            y + ROW_SHADOW_Y, label, g_save_records.time_attack_ranking[i].name,
                            time.minute, time.second, time.centi);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_fmt, 1, ROW_SLIDE_ALPHA, copy_x - ROW_SHADOW_X,
                            copy_y + ROW_SHADOW_Y, label,
                            g_save_records.time_attack_ranking[i].name, time.minute, time.second,
                            time.centi);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_fmt, 0, ROW_SLIDE_ALPHA, x - ROW_TEXT_X, y, label,
                            g_save_records.time_attack_ranking[i].name, time.minute, time.second,
                            time.centi);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_fmt, 0, ROW_SLIDE_ALPHA, copy_x - ROW_TEXT_X, copy_y,
                            label, g_save_records.time_attack_ranking[i].name, time.minute,
                            time.second, time.centi);
                id = g_save_records.time_attack_ranking[i].id;
                faces = &g_ranking_face_work[id];
                ranking_draw_face(x + FACE_X, y - FACE_Y, faces->face[0], (char)ROW_SLIDE_ALPHA,
                                  FACE_SCALE);
                if (0) /* SHC regalloc barrier */
                    debug_log_stub(0, id);
                ranking_draw_face(copy_x + FACE_X, copy_y - FACE_Y, faces->face[0],
                                  (char)ROW_SLIDE_ALPHA, FACE_SCALE);
                if (x < ROW_X) {
                    x = ROW_X;
                    g_ranking_time_rows[i].state = SC_RANKING_ROW_IN_PLACE;
                }
                break;
            case SC_RANKING_ROW_IN_PLACE:
                shown_frames = g_ranking_time_rows[i].count;
                /* In place: brighten, move down, and start the next row in time. */
                level = shown_frames * 4 + ROW_SLIDE_ALPHA;
                if ((unsigned int)level >= SC_COLOR_MAX)
                    level = SC_COLOR_MAX;
                if (!(g_ranking_state & 1))
                    y += 2.0f;
                above = i - 1;
                if (i < TOP_ROWS)
                    if (!(y < g_ranking_top_row_y[i])) {
                        y = g_ranking_top_row_y[i];
                        if (i > 0)
                            g_ranking_time_rows[above].active = 1;
                    }
                if (above < 0)
                    above = 0;
                if (above > 0 && y > 213.0f && g_ranking_time_rows[above].active != 1)
                    g_ranking_time_rows[above].active = 1;
                if (y > ROW_BOTTOM_Y)
                    g_ranking_time_rows[i].active = 0;
                ranking_draw_row_line(x + ROW_LINE_X, y + ROW_LINE_Y, ROW_LINE_LENGTH, i,
                                      shown_frames);
                if (0) /* SHC regalloc barrier */
                    return;
                names = &g_ranking_ordinals[i];
                math_split_time(&time, g_save_records.time_attack_ranking[i].score);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_shadow_fmt, level, x - ROW_SHADOW_X,
                            y + ROW_SHADOW_Y, *names, g_save_records.time_attack_ranking[i].name,
                            time.minute, time.second, time.centi);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_front_fmt, level, x - ROW_TEXT_X, y, *names,
                            g_save_records.time_attack_ranking[i].name, time.minute, time.second,
                            time.centi);
                id = g_save_records.time_attack_ranking[i].id;
                faces = &g_ranking_face_work[id];
                ranking_draw_face(x + FACE_X, y - FACE_Y, faces->face[0], level, FACE_SCALE);
                if (0) /* SHC regalloc barrier */
                    debug_log_stub(0, id);
                ranking_draw_face(x + 164.0f, 450.0f, faces->face[0], level, FACE_SCALE);
                g_ranking_time_rows[i].count++;
                break;
            }
            g_ranking_time_rows[i].x = x;
            g_ranking_time_rows[i].y = y;
            g_ranking_time_rows[i].ex = copy_x;
            g_ranking_time_rows[i].ey = copy_y;
        }
        i--;
    }
}

void ranking_time_attack_noop_stub(void)
{
}

void ranking_row_noop_stub(void)
{
}

void ranking_draw_row_line(float x, float y, float z, int index, int level)
{
    Bar *bar;
    unsigned int alpha;
    unsigned int alpha_bits;
    BarWork *w;

    bar = &g_ranking_face_work[index].bar;
    bar->x = x;
    bar->y = y;
    bar->z = z;
    bar->w = 24.0f;
    bar->h = 1.5f;
    alpha = level * 3;
    if (alpha > LINE_ALPHA_MAX)
        alpha = LINE_ALPHA_MAX;
    w = &g_ranking_face_work[index];
    alpha_bits = alpha << 24;
    w->color[0] = alpha_bits | 0x108080;
    w->color[1] = alpha_bits | 0x1010A0;
    w->color[2] = alpha_bits | 0x101080;
    alpha_bits |= 0x10A010;
    w->color[3] = alpha_bits;
    if (0) /* SHC regalloc barrier */
        debug_print_stub(0, alpha_bits);
    render_gradient_box(bar, w->color, SC_LIST_TRANSLUCENT, 0);
}

void ranking_draw_face(float x, float y, int texture_index, int alpha, float z)
{
    int white;
    ColorQuad color_quad;
    register unsigned int *corner_color;
    unsigned int color[4];
    register Texture *texture;
    float v_height;

    union {
        unsigned char b[4];
        unsigned int w;
    } shade;
    float w;
    float u;
    register float u_width;
    float height;
    w = FACE_WIDTH;
    height = FACE_HEIGHT;
    z += 0.5f;
    texture = &g_texture_table[texture_index];
    white = 255;
    shade.b[3] = alpha;
    if (0) /* SHC regalloc barrier */
        white = 0;
    shade.b[2] = white;
    shade.b[1] = white;
    shade.b[0] = white;
    for (corner_color = color; corner_color < 4 + color;) {
        *corner_color++ = shade.w;
        *corner_color = shade.w;
        corner_color++;
        shade.w;
    }
    color_quad.x = x;
    color_quad.y = y;
    color_quad.z = z;
    color_quad.w = w;
    u = 0.0f;
    color_quad.h = height;
    u_width = 0.96875f;
    v_height = 0.6875f;
    color_quad.u = u;
    color_quad.v = u;
    color_quad.uw = u_width;
    color_quad.vh = v_height;
    color_quad.color = color;
    color_quad.tsp = 0x94B000DC;
    if (0) /* SHC regalloc barrier */
        debug_print_stub(0, 1);
    color_quad.texture = texture->address >> 3 & SC_TCW_ADDRESS | texture->format;
    render_draw_gouraud_sprite(&color_quad);
}

void render_draw_gouraud_sprite(ColorQuad *color_quad)
{
    register unsigned int *address = &g_vertex_buffer_desc->address;
    register unsigned int base;
    register unsigned int out;
    register unsigned int page;
    register Vertex *next;
    Vertex *v;

    QACR0 = QACR1 = *address >> 24;
    base = 0xE0000000;
    out = *address & QUEUE_OFFSET;
    out |= base;
    ((unsigned int *)out)[0] = 0x8282000A;
    ((unsigned int *)out)[1] = SC_ISP_DEPTH_GREATER;
    ((unsigned int *)out)[2] = color_quad->tsp;
    ((unsigned int *)out)[3] = color_quad->texture;
    prefetch((void *)out);
    next = (Vertex *)out + 1;
    v = next;
    next = v + 1;
    v->command = next->command = base;
    v->offset_color = next->offset_color = 0;
    v->z = next->z = color_quad->z;
    v->x = color_quad->x;
    v->y = color_quad->y;
    v->u = color_quad->u;
    v->v = color_quad->v;
    v->color = color_quad->color[0];
    prefetch(v);
    v++;
    v->x = color_quad->x + color_quad->w;
    v->y = color_quad->y;
    v->u = color_quad->u + color_quad->uw;
    v->v = color_quad->v;
    v->color = color_quad->color[1];
    prefetch(v);
    v++;
    v->x = color_quad->x;
    v->y = color_quad->y + color_quad->h;
    v->u = color_quad->u;
    v->v = color_quad->v + color_quad->vh;
    v->color = color_quad->color[2];
    prefetch(v);
    v++;
    v->command = SC_TA_VERTEX_END;
    v->x = color_quad->x + color_quad->w;
    v->y = color_quad->y + color_quad->h;
    v->u = color_quad->u + color_quad->uw;
    v->v = color_quad->v + color_quad->vh;
    v->color = color_quad->color[3];
    prefetch(v);
    v++;
    page = QUEUE_AREA;
    page &= *address;
    page |= (unsigned int)v & QUEUE_OFFSET;
    *address = page;
}

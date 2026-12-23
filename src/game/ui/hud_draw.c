/* @unit 8c0aa4c0-8c0ac080 @fill NOP:00 -round=zero -speed */
#include "game/stage_task.h"

/* A textured rectangle, as the graphics chip reads it. */
typedef struct {
    unsigned int parameter;
    float ax, ay, az;
    float bx, by, bz;
    float cx, cy;
    float cz;                       /* 0x24 */
    float dx, dy;
    int unk_30;
    int auv, buv, cuv;              /* 0x34 */
} Sprite;

typedef struct {
    unsigned char texture;
    unsigned char palette;
    short unk_02;
    int auv, buv, unk_0C, cuv;
} Image;                            /* 0x14 bytes */

typedef struct { float x, y, depth, z; } Place;

typedef struct {
    char unk_0000[0x5C0C];
    int side;                       /* 0x5C0C */
    int unk_5C10;
    int is_cpu;
    char unk_5C18[0x5C30 - 0x5C18];
    int character;                  /* 0x5C30 */
    char unk_5C34[0x5D9C - 0x5C34];
    struct Model *model;            /* 0x5D9C */
    char unk_5DA0[0x786C - 0x5DA0];
    int hits_taken;
    char unk_7870[0x7CB8 - 0x7870];
    int rounds_won;                   /* rounds won */
    int rounds_to_win;
    char unk_7CC0[0x7CC8 - 0x7CC0];
    int win_streak;
    char win_icons[8];
    char unk_7CD4[0x7D54 - 0x7CD4];
    float life;                   /* 0x7D54 */
    char unk_7D58[0x86DC - 0x7D58];
} Player;

typedef struct { int value; } Box;

typedef struct {
    char unk_00[0xC0];
    int count[2];                   /* 0xC0 */
    int won[2];                     /* 0xC8 */
    char unk_D0[0x110 - 0xD0];
    int result[2][8];               /* 0x110 */
} Rounds;

typedef struct { float x, y, z, w; } Point;
typedef struct { float m[4][4]; } Matrix;

typedef struct Node {
    struct Node *next, *prev;
    int active, timer;
    Image *images;                  /* 0x10 */
    Point angle;                    /* 0x14 */
    Point place;                     /* 0x24 */
    Point speed;                     /* 0x34 */
    Point corners[16];               /* 0x44 */
    int alpha;                      /* 0x144 */
} Node;

typedef struct {
    float height;
    int frames_left;
    Matrix matrix;
    Node *first, *last, *free;      /* 0x48 */
    Node origin;                    /* 0x54 */
    char unk_19C[0xA94 - 0x19C];
} Trail;

typedef struct {
    char unk_000[280];
    int paused;                     /* 0x118 */
    char unk_11C[1088 - 284];
    Place hud_offsets;
} Global;

typedef struct { int unk_00[2]; unsigned int format; int unk_0C[4]; unsigned int address; int unk_20[2]; } Texture;
typedef struct { int unk_00[2]; unsigned int format; int unk_0C[4]; unsigned int address; int unk_20[8]; } PlayerTexture;
typedef struct { int unk_00[2]; unsigned int address; } Writer;

extern Place g_system_hud_offsets, g_system_hud_offset_2p;
extern Rounds g_battle_mode_work;
extern Box g_round_winner_side;
extern int g_match_rule, g_system_tick, g_match_scene, g_match_result_kind, g_match_sudden_death;
extern int g_win_streak_side, g_system_mode, g_system_blink_32;
extern float g_hud_gauge_frame_points[2][24];
extern Image g_hud_gauge_frame_images[], g_hud_round_mark_glow_images[], g_hud_round_mark_image[];
extern Image g_hud_name_plate_image, g_hud_character_name_images[], g_hud_result_blank_image, g_hud_win_icon_images[];
extern Image g_hud_life_chip_images[];
extern float g_hud_character_name_widths[];
extern unsigned int g_hud_character_name_colors[];
extern signed char g_hud_result_mark_chars[];
extern int g_hud_result_mark_fonts[];
extern char g_hud_two_digit_fmt[], g_hud_match_result_mark_fmt[], g_hud_win_count_fmt[], g_hud_win_limit_endless_fmt[], g_hud_streak_count_fmt[];
extern Global g_system;
extern Matrix g_effect_scratch_matrix;
extern Point g_effect_points[];
extern Writer *g_vertex_buffer_desc;
extern Texture g_effect_textures[];
extern PlayerTexture g_texture_table[];
extern void math_mtx_rot_zyx(Matrix *matrix, float x, float y, float z);
extern void math_mtx_mul(Matrix *a, Matrix *b, Matrix *out);
extern void math_project_points(Point *source, Point *points, int count);
extern Sprite *render_begin_sprites(Sprite *sprite, Image *image, int color, int offset, unsigned int mode, void *player);
extern void text_reset(void);
extern void text_printf(char *format, ...);
unsigned int *render_submit_icon_header(unsigned int *out, Image *sprite, int palette, unsigned int color, unsigned int mode);
unsigned int *render_submit_player_icon_header(unsigned int *out, Image *sprite, int palette, unsigned int color, unsigned int mode);

#define SPRITE(sprite, part, left, top, right, bottom, depth) \
    (sprite)->parameter = 0xF0000000; \
    (sprite)->az = (sprite)->bz = (sprite)->cz = (depth); \
    (sprite)->ax = (sprite)->dx = (left); \
    (sprite)->bx = (sprite)->cx = (right); \
    (sprite)->ay = (sprite)->by = (top); \
    prefetch(sprite); \
    (sprite)->cy = (sprite)->dy = (bottom); \
    (sprite)->auv = (part)->auv; \
    (sprite)->buv = (part)->buv; \
    (sprite)->cuv = (part)->cuv; \
    prefetch((char *) (sprite) + 32); \
    (sprite)++

typedef struct { float unk_00[12]; float x, y; } Shift;
typedef struct Model { char unk_000[0x1D4]; Matrix *bones; } Model;
typedef struct { char unk_000[146]; short left; char unk_094[312 - 148]; int round_seconds; } Clock;

extern float g_camera_pitch, g_hud_clock_blink_level;
extern int g_effect_frame_count, g_system_paused, g_hud_clock_blink_phase;
extern Matrix g_view_matrix;
extern Player g_fighters[2];
extern Trail g_hud_life_chips[2];
extern Image g_hud_gauge_streak_images[], g_hud_gauge_flash_images[];
extern Clock g_match;
extern char g_hud_clock_endless_text[], g_hud_clock_fmt[];
extern int rand(void);
extern int sprintf(char *text, char *format, ...);
extern void text_printf_centered(float x, float y, char *format, ...);
Sprite *hud_draw_gauge_frame(Player *fighter, Sprite *list);
Sprite *hud_draw_round_marks(Player *fighter, Sprite *list);
Sprite *hud_draw_match_results();
Sprite *hud_draw_character_name(Player *player, Sprite *sprite);
Sprite *hud_draw_win_count(Player *player, Sprite **target);
Sprite *hud_life_chip_draw(Sprite *sprite, Node *node, Trail *trail, void *player);

#ifndef ftrv
#define ftrv(a, b) _builtin_ftrv(a, b)
#endif
#define SPREAD(c, by) c[12].x += by; c[14].x += by; c[13].x -= by; c[15].x -= by

void draw_clock(void);

/* Draw the life bars, the marks above them and the round clock.
   The statements under `if (0)` make no code: they only weigh on the register allocator. */
void hud_draw(void)
{
    register Point *speed;
    register Trail *trail;
    register Point *place;
    Point *spine;
    register unsigned int low;
    register Sprite **target;
    register Player *player;
    register int i;
    register float low_a;
    register Point *bone;
    register float w;
    register Point *corner;
    register Node *prev;
    register Node *node;
    register Image *flash;
    register Point *points;
    Image *streak;
    Point *angle;
    float shake;
    register int mid;
    Node *next;
    Node *last;
    register Shift *matrix;
    register float z;
    register Player *first;
    register Place *spot;
    register float low_b;
    float d;
    float size;
    Point *tip;
    register Node *other;
    Sprite *sprite;

    d = g_camera_pitch;
    if (d < -0.1875f) {
far:
        z = 0.1f;
        w = 10.0f;
    } else {
        points = g_effect_points;
        first = g_fighters;
        ld_ext((void *)&g_view_matrix);
        bone = (Point *)first->model->bones[13].m[3];
        if (0) { d = first->life; first->life = d; } /* SHC regalloc barrier */
        if (0) { d = first->life; first->life = d; }
        if (0) { d = first->life; first->life = d; }
        low_a = bone->y;
        first++;
        while (0) ; /* SHC regalloc barrier */
        ftrv((float *)bone, (float *)&points[0]);
        spine = (Point *)first->model->bones[13].m[3];
        low_b = spine->y;
        low = low_a < 0.29999996f ? 2 : 0;
        if (0) ; /* SHC regalloc barrier */
        if (low_b < 0.29999996f)
            low |= 1;
        if (low == 3)
            goto far;
        while (0) ; /* SHC regalloc barrier */
        ftrv((float *)spine, (float *)&points[1]);
        if (low == 0)
            z = points[0].z > points[1].z ? points[0].z : points[1].z;
        else
            z = points[low - 1].z;
        z += 0.999999881f;
        if (z <= 0.0f)
            goto far;
        w = 1.0f / z;
    }
    spot = &g_system_hud_offsets;
    spot[0].depth = spot[1].depth = z;
    spot[0].z = spot[1].z = w;
    trail = g_hud_life_chips;
    player = g_fighters;
    i = 0;
    streak = g_hud_gauge_streak_images;
    flash = g_hud_gauge_flash_images;
    mid = 160;
    for (; i < 2; trail++, player++, i++) {
        if (0) continue; /* SHC regalloc barrier */
        if (player->life <= 0.0f) {
            node = &trail->origin;
            node->active = 1;
        } else {
            d = trail->height - player->life;
            if (d > 2.0f && trail->free) {
                if (!trail->last) {
                    node = trail->free;
                    trail->first = trail->last = node;
                    trail->free = node->next;
                    node->prev = node->next = trail->free->prev = 0;
                } else {
                    last = trail->last;
                    last->next = trail->free;
                    trail->free->prev = last;
                    node = last->next;
                    trail->last = node;
                    trail->free = node->next;
                    node->next = 0;
                    if (trail->free)
                        trail->free->prev = 0;
                }
                corner = node->corners;
                corner[8].x = corner[9].x = *(float *)((int)corner + mid) = corner[11].x = corner[5].x = corner[7].x =
                    corner[12].x = corner[13].x = corner[14].x = corner[15].x = d * 1.9999998f / 240.0f;
                if (player->hits_taken < 7) {
                    SPREAD(corner, 0.059999995f);
                    node->images = streak;
                } else {
                    SPREAD(corner, 0.23999999f);
                    node->images = flash;
                }
                if (0) corner[12].x++; /* SHC regalloc barrier */
                if (0) corner[12].x++;
                if (0) corner[15].x++;
                angle = &node->angle;
                angle->z = 0.0f;
                size = player->life * 1.9999998f / 240.0f;
                node->timer = trail->origin.timer;
                node->images = trail->origin.images;
                place = &node->place;
                place->x = size + 0.39999995f;
                place->y = -1.59999979f;
                place->z = 0.0f;
                speed = &node->speed;
                speed->y = -(rand() & 15) * 0.001f;
                node->alpha = 254;
                node = &trail->origin;
                corner = node->corners;
                corner[8].x = corner[9].x = *(float *)((int)corner + mid) = corner[11].x = corner[5].x = corner[7].x =
                    corner[12].x = corner[13].x = corner[14].x = corner[15].x = size;
                if (player->hits_taken < 7) {
                    SPREAD(corner, 0.059999995f);
                    node->images = streak;
                } else {
                    SPREAD(corner, 0.23999999f);
                    node->images = flash;
                }
                if (0) corner[13].x++; /* SHC regalloc barrier */
                angle = &node->angle;
                angle->z = 0.0f;
                node->timer = 1;
                trail->frames_left = 16;
                trail->height = player->life;
            } else if (!(d > 2.0f)) {
                node = &trail->origin;
                if (d != 0.0f) {
                    corner = node->corners;
                    size = player->life * 1.9999998f / 240.0f;
                    corner[8].x = corner[9].x = *(float *)((int)corner + mid) = corner[11].x = corner[5].x = corner[7].x = size;
                    angle = &node->angle;
                    angle->z = 0.0f;
                    trail->height = player->life;
                }
            } else
                node = &trail->origin;
        }
        if (0) { i++; } /* SHC regalloc barrier */
        if (0) { i++; }
        if (0) { node++; }
        target = (Sprite **)&g_vertex_buffer_desc->address;
        sprite = hud_draw_win_count(player, target);
        matrix = (Shift *)&trail->matrix;
        sprite = hud_draw_gauge_frame(player, sprite);
        sprite = hud_draw_character_name(player, sprite);
        if (trail->frames_left) {
            shake = (float)((g_effect_frame_count & 31) - 15) * 0.001f;
            matrix->x = matrix->y = shake;
            if (!g_system_paused)
                trail->frames_left--;
        } else
            matrix->x = matrix->y = 0.0f;
        sprite = hud_life_chip_draw(sprite, node, trail, player);
        for (node = trail->last; node; node = prev) {
            prev = node->prev;
            sprite = hud_life_chip_draw(sprite, node, trail, player);
        }
        if (g_match_rule != 7) {
            unsigned int word;
            unsigned int end = (unsigned int)hud_draw_round_marks(player, sprite);

            word = 0xFC000000;
            word &= *(unsigned int *)target;
            word |= end & 0x3FFFFFF;
            *(unsigned int *)target = word;
        } else {
            unsigned int word = 0xFC000000;

            *(unsigned int *)target = (word & *(unsigned int *)target) | ((unsigned int)sprite & 0x3FFFFFF);
            hud_draw_match_results(player, sprite);
        }
    }
    draw_clock();
}

/* At 8c0aaae2, inside the range functions.txt gives hud_draw: the round clock.
   hud_draw ends in a tail call that falls through to it. */
void draw_clock(void)
{
    register int *phase;
    float x;
    float y;
    register int endless;
    float glow;
    char text[64];
    Global *global;
    register int level;
    register char *out;
    register Clock *clock;
    Place *place;
    int wrap;
    register float z;
    unsigned int color;
    float *light;
    int left;

    global = &g_system;
    place = &global->hud_offsets;
    ;
    x = place->x + 320.0f;
    y = place->y + 18.0f;
    z = place->z;
    clock = &g_match;
    left = clock->left;
    endless = clock->round_seconds == -1;
    wrap = 0x1000;
    phase = &g_hud_clock_blink_phase;
    light = &g_hud_clock_blink_level;
    if (!endless && left < 10) {
        if (!*(int *)((char *)global + 300))
            g_hud_clock_blink_phase += (10 - left) * (int)51u + 512;
        
        if (g_hud_clock_blink_phase & 0x1000) {
            if (g_hud_clock_blink_level > 0.25f)
                g_hud_clock_blink_level -= 0.25f;
        } else if (g_hud_clock_blink_level < 1.0f)
            g_hud_clock_blink_level += 0.25f;
        level = (int)(g_hud_clock_blink_level * 232.0f);
        color = 0xFFE80000 | (level << 8);
    } else {
        color = 0xFFE8E800;
        g_hud_clock_blink_phase = 0x1000;
        g_hud_clock_blink_level = 1.0f;
    }
    out = text;
    if (endless)
        sprintf(out, g_hud_clock_endless_text);
    else
        sprintf(out, g_hud_two_digit_fmt, clock->left);
    text_reset();
    text_printf_centered(x, y, g_hud_clock_fmt, z, 1.0f, 12, color, out, 0);
    if (0) { level = text[0]; text[0] = level + (int)z; } /* SHC regalloc barrier */
}


Sprite *hud_draw_gauge_frame(Player *fighter, Sprite *list)
{
    float x;
    register float z;
    Image *part;
    Sprite *sprite;
    register int i;
    float y;
    register float *point;

    y = g_system_hud_offsets.y;
    z = g_system_hud_offsets.z * 0.9f;
    point = g_hud_gauge_frame_points[0] + fighter->side * 24;
    x = g_system_hud_offsets.x;
    part = g_hud_gauge_frame_images;
    sprite = render_begin_sprites(list, part, -1, -1, 0x94000000, fighter);
    sprite->parameter = 0xF0000000;
    for (i = 0; i < 3; i++) {
        sprite->az = sprite->bz = sprite->cz = z;
        sprite->ax = *point++ + x;
        sprite->ay = *point++ + y;
        sprite->bx = *point++ + x;
        sprite->by = *point++ + y;
        sprite->dx = *point++ + x;
        sprite->dy = *point++ + y;
        sprite->cx = *point++ + x;
        prefetch(sprite);
        sprite->cy = *point++ + y;
        sprite->auv = part->auv;
        sprite->buv = part->buv;
        sprite->cuv = part->cuv;
        prefetch((char *) sprite + 32);
        sprite++;
        part++;
    }
    return sprite;
}

/* Draw the round marks of a player. */
Sprite *hud_draw_round_marks(Player *fighter, Sprite *list)
{
    register float x;
    register float y;
    register float left;
    register float top;
    float z;
    register int most;
    register int wins;
    register int i;
    register int row;
    register float width;
    register float step;
    register int glow;
    register int flash;
    register Image *part;
    Sprite *sprite;
    int last;
    float right;
    float bottom;
    float sine;
    float cosine;
    float scale;
    register int level;
    int color;

    left = g_system_hud_offsets.x;
    top = g_system_hud_offsets.y;
    z = g_system_hud_offsets.z;
    if (g_match_rule != 8)
        most = 5;
    else
        most = 8;
    wins = fighter->rounds_won;
    if (wins > most)
        wins = most;
    most--;
    i = fighter->rounds_to_win - 1;
    if (i > most)
        i = most;
    row = most == 4 ? -1 : 3;
    width = 20.0f;
    x = left;
    if (fighter->side == 0) {
        step = 20.0f;
        x += 256.0f - (i & row) * step;
    } else {
        step = -20.0f;
        x += 364.0f - (i & row) * step;
    }
    y = top;
    y += 58.0f;
    if (row == 3) {
        row = 4;
        if (i >= row)
            y += 16.0f;
    }
    glow = g_system_tick >> 1;
    if (glow & 56)
        glow = 0;
    else
        glow &= 7;
    flash = g_match_scene >= 22 && (g_round_winner_side.value == fighter->side || ((g_round_winner_side.value == -1 || g_match_result_kind >= 7) && g_match_sudden_death != -1));
    last = wins - 1;
    if (i == last && flash)
        part = &g_hud_round_mark_glow_images[glow];
    else
        part = g_hud_round_mark_image;
    sprite = render_begin_sprites(list, part, -1, -1, 0x94000000, fighter);
    goto test;
loop:
    {
        SPRITE(sprite, part, x, y, right = x + width, bottom = y + width, z);
        if (i == last) {
            part = &g_hud_round_mark_glow_images[glow];
            if (g_match_scene >= 22) if (flash) {
                fsca(g_system_tick << 10, &sine, &cosine);
                level = 4096;
                scale = 4096.0f;
                level = (int) (sine * scale) + level >> 5;
                color = (unsigned char)level << 24 | (unsigned char)level << 16 | (unsigned char)level << 8 | (unsigned char)level;
                sprite = render_begin_sprites(sprite, part, -1, color, 0x94000000, fighter);
                SPRITE(sprite, part, x, y, right, bottom, z);
            }
            sprite = render_begin_sprites(sprite, part, -1, -1, 0x94000000, fighter);
        }
        if (i == wins) {
            part = &g_hud_round_mark_glow_images[glow];
            sprite = render_begin_sprites(sprite, part, -1, -1, 0x94000000, fighter);
        }
        if (i-- == row) {
            scale = 2.0f;
            x -= step * row + step / scale;
            y -= 16.0f;
            scale = 0.9f;
            z *= scale;
        }
        x += step;
    }
test:
    if (i >= 0)
        goto loop;
    return sprite;
}

/* The store queue takes the high address bits separately. */
#define QUEUE(sprite, target)                                       \
    *(unsigned int *)0xFF000038 = *(unsigned int *)0xFF00003C =     \
        (unsigned int)*(target) >> 24;                              \
    sprite = (Sprite *)(((unsigned int)*(target) & 0x3FFFFFF) | 0xE0000000)

/* Draw the results of the rounds so far. */
Sprite *hud_draw_match_results(Player *player)
{
    register float x;
    register float y;
    register float z;
    register float depth;
    register float left;
    register float top;
    register float step;
    float size;
    register float edge;
    register int side;
    register int i;
    register int result;
    register unsigned int *target;
    register Place *place;
    register Rounds *rounds;
    register Image *image;
    Sprite *sprite;
    register Sprite *quad;
    register int blank;
    register unsigned int page;
    int which;
    int count;

    target = (unsigned int *)g_vertex_buffer_desc;
    QUEUE(sprite, target);
    place = &g_system_hud_offsets;
    rounds = &g_battle_mode_work;
    left = place->x;
    top = place->y;
    depth = place->z;
    side = player->side;
    size = 24.0f;
    x = left;
    if (side == 0) {
        step = -26.0f;
        x += 252.0f;
    } else {
        step = 26.0f;
        x += 364.0f;
    }
    y = top;
    y += 58.0f;
    image = &g_hud_result_blank_image;
    blank = 216;
    which = side;
    for (i = 0; i < rounds->count[which]; i++) {
        if (i == 4) {
            x -= step * 4.0f;
            y += 26.0f;
        }
        result = rounds->result[which][i];
        z = depth;
        if (result == 0)
            edge = 0.0f;
        else if (result == 1) {
            if (g_match_scene || g_system_blink_32) {
                edge = 4.0f;
                z *= 1.2f;
            } else
                edge = 0.0f;
        } else {
            edge = 2.0f;
            side = result - 2;
            text_printf(g_hud_match_result_mark_fmt, g_hud_result_mark_fonts[side], 0xFFE8E8E8, x + edge, y + edge, z * 1.1f, g_hud_result_mark_chars[side]);
            QUEUE(sprite, target);
            edge = 0.0f;
        }
        if ((result == 0 && player->is_cpu) || (rounds->won[which] <= i && result == 0 && !player->is_cpu))
            image->texture = blank;
        else
            image->texture = which * 8 + i + 200;
        quad = sprite = (Sprite *)render_submit_player_icon_header((unsigned int *)sprite, image, -1, -1, 0x20000000);
        sprite->parameter = 0xF0000000;
        quad->az = quad->bz = quad->cz = z;
        quad->ax = quad->dx = x - edge;
        quad->bx = quad->cx = x + size + edge;
        quad->ay = quad->by = y - edge;
        prefetch(quad);
        quad->cy = quad->dy = y + size + edge;
        quad->auv = image->auv;
        quad->buv = image->buv;
        quad->cuv = image->cuv;
        prefetch((char *)quad + 32);
        if (0) i++; /* SHC regalloc barrier */
        if (0) { text_reset(); sprite = quad; sprite++; sprite++; }
        sprite++;
        x += step;
    }
    page = 0xFC000000;
    page &= *target;
    page |= (unsigned int)sprite & 0x3FFFFFF;
    *target = page;
    return sprite;
}

#define DRAW(sprite, image, x0, y0, w, h, z)                        \
    (sprite)->parameter = 0xF0000000;                               \
    (sprite)->az = (sprite)->bz = (sprite)->cz = z;                 \
    (sprite)->ax = (sprite)->dx = x0;                               \
    (sprite)->ay = (sprite)->by = y0;                               \
    (sprite)->bx = (sprite)->cx = x0 + (w);                         \
    prefetch(sprite);                                               \
    (sprite)->dy = (sprite)->cy = y0 + (h);                         \
    (sprite)->auv = (image)->auv;                                   \
    (sprite)->buv = (image)->buv;                                   \
    (sprite)->cuv = (image)->cuv;                                   \
    prefetch((char *)(sprite) + 32);                                \
    (sprite)++

Sprite *hud_draw_character_name(Player *player, Sprite *sprite)
{
    register Place *place = &g_system_hud_offsets;
    int offset;
    register float x;
    float y;
    register float z;
    register float width;
    register unsigned int color;
    register float height;
    register int character;
    register Image *image;

    x = place->x;
    y = place->y;
    z = place->z;
    character = player->character;
    image = &g_hud_character_name_images[character];
    width = g_hud_character_name_widths[character];
    x += player->side == 0 ? 26.0f : 614.0f - width;
    y += 54.0f;
    height = 24.0f;
    sprite = render_begin_sprites(sprite, image, -1, -1, 0x94000000, player);
    DRAW(sprite, image, x, y, width, height, z);
    image = &g_hud_name_plate_image;
    offset = *(int *)(offset = (int)&g_hud_character_name_colors[character]);
    z *= 0.9f;
    if ((offset & 0xFF000000) == 0xFF000000) {
        color = -1;
    } else {
        color = offset;
        offset = -1;
    }
    sprite = render_begin_sprites(sprite, image, color, offset, 0x94000000, player);
    DRAW(sprite, image, x, y, width, height, z);
    return sprite;
}

Sprite *hud_draw_win_count(Player *player, Sprite **target)
{
    register Place *place;
    register Sprite *sprite;
    register float x, y, z, step, size, left, scale;
    register int side, limit, count;
    register unsigned char *icon;
    register Image *image;

    text_reset();
    side = player->side;
    if (g_match_rule != 7) {
        if (g_match_rule != 8)
            limit = 5;
        else
            limit = 9;
        if (player->rounds_to_win > limit) {
            place = &g_system_hud_offsets;
            x = place->x;
            y = place->y;
            z = place->z * 1.1f;
            if (side == 0)
                x += 126.0f;
            else
                x += 448.0f;
            text_printf(g_hud_win_count_fmt, 7, 0xFFE8E8E8, x, y + 78.0f, z, player->rounds_won < 99 ? player->rounds_won : 99, 5);
            limit = player->rounds_to_win;
            if (limit == 9999)
                text_printf(g_hud_win_limit_endless_fmt, 1.6f, 1.2f);
            else
                text_printf(g_hud_two_digit_fmt, player->rounds_to_win < 99 ? player->rounds_to_win : 99);
        }
    }
    count = player->win_streak;
    if (count > 0 && g_match_rule != 7 && (g_win_streak_side == player->side || g_system_mode == 49)) {
        place = &g_system_hud_offset_2p;
        x = place->x;
        y = place->y;
        z = 10.0f;
        scale = place->z;               /* never used */
        if (count >= 8) {
            left = x;
            left += side == 0 ? 16.0f : 596.0f;
            text_printf(g_hud_streak_count_fmt, 7, 0xFFE8E8E8, left, y + 420.0f, z * 1.1f, count < 99 ? count : 99);
        }
        QUEUE(sprite, target);
        size = 24.0f;
        if (count >= 8)
            count = 8;
        count--;
        if (side == 0) {
            step = -24.0f;
            x += 16.0f - count * step;
        } else {
            step = 24.0f;
            x += 624.0f - count * step - size;
        }
        y += 410.0f;
        sprite = render_begin_sprites(sprite, g_hud_win_icon_images, -1, -1, 0x94000000, player);
        icon = (unsigned char *)&player->win_icons[count];
        for (; count >= 0; count--) {
            image = &g_hud_win_icon_images[*(signed char *)icon];
            sprite->parameter = 0xF0000000;
            sprite->az = sprite->bz = sprite->cz = z;
            sprite->ax = sprite->dx = x;
            sprite->bx = sprite->cx = x + size;
            sprite->ay = sprite->by = y;
            prefetch(sprite);
            sprite->cy = sprite->dy = y + size;
            sprite->auv = image->auv;
            sprite->buv = image->buv;
            sprite->cuv = image->cuv;
            prefetch((char *)sprite + 32);
            sprite++;
            x += step;
            icon--;
        }
    } else {
        QUEUE(sprite, target);
    }
    return sprite;
}

#define QUAD(sprite, image, v, x0, y0, z0)                          \
    (sprite)->az = (sprite)->bz = (sprite)->cz = z0;                \
    (sprite)->ax = (v)->x + x0;                                     \
    (sprite)->ay = (v)->y + y0;                                     \
    (v)++;                                                          \
    (sprite)->bx = (v)->x + x0;                                     \
    (sprite)->by = (v)->y + y0;                                     \
    (v)++;                                                          \
    (sprite)->dx = (v)->x + x0;                                     \
    (sprite)->dy = (v)->y + y0;                                     \
    (v)++;                                                          \
    (sprite)->cx = (v)->x + x0;                                     \
    prefetch(sprite);                                               \
    (sprite)->cy = (v)->y + y0;                                     \
    (v)++;                                                          \
    (sprite)->auv = (image)->auv;                                   \
    (sprite)->buv = (image)->buv;                                   \
    (sprite)->cuv = (image)->cuv;                                   \
    prefetch((char *)(sprite) + 32);                                \
    (sprite)++

Sprite *hud_life_chip_draw(Sprite *sprite, Node *node, Trail *trail, void *player)
{
    register Point *place = &node->place;
    register Point *angle = &node->angle;
    register Point *speed;
    Matrix *matrix;
    Point *corner;
    register Image *image;
    register Place *origin;
    register float x, y, z, unused;
    register int alpha, color, i;
    register unsigned int offset;
    unsigned char shade;

    if (g_system.paused == 0 && node->active && (node == &trail->origin || node->timer < 16)) {
        speed = &node->speed;
        place->y += speed->y;
        speed->y += 0.001f;
        if (node != &trail->origin) {
            if (speed->y <= 0.0f)
                angle->z -= 0.00390625f;
            else
                angle->z += 0.00390625f;
        }
    }
    if (place->x >= 2.9999998f || place->y >= -1.1999999f) {
        if (node != &trail->origin) {
            if (node->prev == 0) {
                if (node->next == 0) {
                    trail->first = trail->last = 0;
                } else {
                    trail->first = trail->first->next;
                    trail->first->prev = 0;
                }
            } else if (node->next == 0) {
                node->prev->next = 0;
                trail->last = node->prev;
            } else {
                node->prev->next = node->next;
                node->next->prev = node->prev;
            }
            node->next = trail->free;
            if (trail->free)
                trail->free->prev = node;
            node->prev = 0;
            trail->free = node;
        }
    } else {
        matrix = &g_effect_scratch_matrix;
        math_mtx_rot_zyx(matrix, angle->x, angle->y, angle->z);
        matrix->m[3][0] = place->x;
        matrix->m[3][1] = place->y;
        matrix->m[3][2] = place->z;
        matrix->m[3][3] = 1.0f;
        math_mtx_mul(matrix, &trail->matrix, matrix);
        ld_ext((float (*)[4])matrix);
        origin = &g_system.hud_offsets;
        x = origin->x;
        y = origin->y;
        z = origin->z;
        unused = origin->y;             /* read again, never used */
        corner = g_effect_points;
        math_project_points(node->corners, corner, 16);
        alpha = node->alpha;
        if (g_system.paused == 0 && node->active && node->timer == 0) {
            alpha -= 12;
            node->alpha = alpha;
        }
        if (alpha < 0) {
            node->place.y = -1.1999999f;
        } else {
            shade = alpha;
            if (node->active) {
                color = node->timer & 2 ? 60 : 61;
                offset = shade << 24 | shade << 16 | shade << 8 | shade;
            } else {
                color = 59;
                offset = shade << 16 | shade << 8 | shade | 0xFF000000;
            }
            image = g_hud_life_chip_images;
            sprite = render_begin_sprites(sprite, image, color, offset, 0x94000000, player);
            sprite->parameter = 0xF0000000;
            for (i = 0; i < 3; i++) {
                QUAD(sprite, image, corner, x, y, z);
                image++;
            }
            if (node->timer) {
                if (node->timer <= 16) {
                    image = &node->images[16 - node->timer];
                    sprite = render_begin_sprites(sprite, image, -1, 0xC0C0C0C0, 0x84000000, player);
                    sprite->parameter = 0xF0000000;
                    QUAD(sprite, image, corner, x, y, z);
                }
                if (g_system.paused == 0) {
                    node->timer++;
                    if (node->timer > 40)
                        node->timer = 0;
                }
            }
        }
    }
    return sprite;
}

/* Send a square sprite to the tile accelerator. */
void hud_draw_icon(int number, register float x, float y, float z, register float size)
{
    register Image *sprite;
    unsigned int *address = &g_vertex_buffer_desc->address;
    Sprite *quad;
    unsigned int page;
    register unsigned int out;

    *(unsigned int *)0xFF000038 = *(unsigned int *)0xFF00003C = *address >> 24;
    out = *address & 0x3FFFFFF;
    out |= 0xE0000000;
    sprite = &g_hud_win_icon_images[number];
    quad = (Sprite *)render_submit_icon_header((unsigned int *)out, sprite, -1, -1, 0x94000000);
    quad->parameter = 0xF0000000;
    quad->az = quad->bz = quad->cz = z;
    quad->ax = quad->dx = x;
    x += size;
    quad->bx = quad->cx = x;
    quad->ay = quad->by = y;
    prefetch(quad);
    y += size;
    quad->cy = quad->dy = y;
    quad->auv = sprite->auv;
    quad->buv = sprite->buv;
    quad->cuv = sprite->cuv;
    prefetch((char *)quad + 32);
    quad++;
    out = (unsigned int)quad;
    page = 0xFC000000;
    page &= *address;
    out &= 0x3FFFFFF;
    *address = page | out;
}

unsigned int *render_submit_icon_header(unsigned int *out, Image *sprite, int palette, unsigned int color, unsigned int mode)
{
    int number = sprite->texture;
    Texture *texture = &g_effect_textures[number];

    if (palette == -1)
        palette = sprite->palette;
    out[0] = 0xA0800009;
    out[1] = 0x8E400000;
    out[2] = mode | 0x91A0ED;
    out[3] = ((texture->address >> 3) & 0x1FFFFF) | (palette << 21) | texture->format;
    out[4] = color;
    out[5] = 0;
    prefetch(out);
    out += 8;
    return out;
}

unsigned int *render_submit_player_icon_header(unsigned int *out, Image *sprite, int palette, unsigned int color, unsigned int mode)
{
    int number = sprite->texture;
    PlayerTexture *texture = &g_texture_table[number];

    if (palette == -1)
        palette = sprite->palette;
    out[0] = 0xA0800009;
    out[1] = 0x8A400000;
    out[2] = mode | 0x91A0D2;
    out[3] = ((texture->address >> 3) & 0x1FFFFF) | (palette << 21) | texture->format;
    out[4] = color;
    out[5] = 0;
    prefetch(out);
    out += 8;
    return out;
}

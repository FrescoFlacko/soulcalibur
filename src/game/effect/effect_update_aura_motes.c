/* @unit 8c0b45ee-8c0b4f20 @fill 00:NOP -round=zero -speed */
/* Moves and draws the dots of an aura; also starts the burst where something hits the ground. */
#include <machine.h>
#include "game/sc_ui_defs.h"

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    float x, y, z, w;
} Vec4;

typedef struct {
    float x, y, z;
    union {
        float w;
        int time;
    } u;
} Place;

typedef struct {
    float x, y, z;
    int count;
} Source;

typedef struct {
    unsigned int uv;
} Texel;

typedef struct {
    unsigned char texture, palette, source;
    Texel uv[4]; /* 0x04 */
} Image;

typedef struct {
    float m[3][4];
    float x, y, z, w;
} Mtx;

typedef struct {
    char unk_000[0x1D4];
    Mtx *joint;
} Body;

typedef struct {
    char unk_0000[0x5B24];
    Vec4 body_points[2];
    char unk_5B44[0x5D9C - 0x5B44];
    Body *model; /* 0x5D9C */
    char unk_5DA0[0x7E98 - 0x5DA0];
    int ringout_phase;
} Fighter;

typedef struct Dot {
    struct Dot *prev;
    struct Dot *next;
    Place *key; /* 0x08 */
    Place place; /* 0x0C */
} Dot; /* 0x1C bytes */

typedef struct {
    Dot *free;
    Dot *used;
    Dot *tail;
    Dot node[64];
    Fighter *fighter; /* 0x70C */
    Source *source; /* 0x710 */
    Mtx matrix; /* 0x714 */
    int still; /* 0x754 */
    Image *image; /* 0x758 */
    int count; /* 0x75C */
    int time; /* 0x760 */
    int active; /* 0x764 */
} Dots;

typedef struct {
    unsigned int parameter;
    float place[12];
    Texel uv[3]; /* 0x34 */
} Quad;

typedef struct {
    int unk_000[4];
    float view_scale; /* 0x010 */
    float unk_014, width, screen_scale_y; /* 0x018 */
    char unk_020[0x54 - 0x20];
    Mtx view; /* 0x054 */
    char unk_094[0x6F4 - 0x94];
    char *list; /* 0x6F4 */
} Graphics;

typedef struct {
    float unk_010, unk_014, width, height;
} Lens;

extern Graphics g_render_state;
extern int g_system_game_frame, g_system_paused, g_system_effects_alternate, g_system_tick_parity;
extern Place g_aura_start_points[2][64], g_aura_velocities[2][64];
extern Mtx g_effect_scratch_matrix;
extern Place g_effect_points[2];
extern Image g_dust_images[];
extern struct {
    unsigned int v[1];
} g_spark_fade_colors_last;
extern float k_float_max;
extern int rand(void);
extern void math_mtx_mul(Mtx *to, Mtx *a, Mtx *b);
extern int math_project_point(Place *from, Place *to);
extern Quad *render_begin_sprites(Quad *quad, Image *image, int palette, unsigned int color,
                                  unsigned int mode, Fighter *fighter);
extern void render_build_sprite_quad(Quad *quad, float width, float height, Place *place);
extern void effect_spawn_drift_picture(Fighter *fighter, void *place, int sound);

typedef struct Node {
    struct Node *prev, *next;
    int unk_08[8];
} Node; /* 0x28 bytes */

typedef struct {
    Node *free;
    Node *used;
    Node *tail;
    Node node[64];
    Fighter *fighter; /* 0xA0C */
    Mtx matrix;
    Mtx second; /* 0xA50 */
    Vec4 scale; /* 0xA90 */
    int node_count;
    int active;
    int count; /* 0xAA8 */
    int rising;
    int unk_AB0;
    int image;
    int palette;
} Effect;

typedef struct {
    char unk_00[18];
    unsigned short win, lose;
} Result;
typedef struct {
    char unk_000[0x1C0];
    Result *result;
    char unk_1C4[0x354 - 0x1C4];
    int recording; /* 0x354 */
} Match;

typedef struct {
    Fighter *fighter;
    int flags;
    int unk_08[30];
} Record;
typedef struct {
    int kind;
    Record record;
} Entry;
typedef struct {
    unsigned int index;
    Entry *entries;
} Recorder;

extern Match g_match;
extern Recorder g_effect_record_ring;
extern int g_ground_burst_bones[], g_ground_burst_win_images[], g_effect_image_table[];
extern Effect *effect_alloc(int kind);
extern void math_mtx_rot_zyx_bams(Mtx *matrix, int x, int y, int z);
extern void math_mtx_set_scale(Mtx *matrix, float scale);
extern void fighter_play_sound(Fighter *fighter, int voice);
extern void effect_start_ring(Fighter *fighter, void *place, int kind, float size);

/* Release up to 16 dots a frame, move them and draw each as a small picture; -1 when it is over.
 * The statements that only read (`keys->x;`, `((Dot *) index)->prev;`) and the `if (0)` lines emit no
 * code: they weight the register allocator and stand in for uses the original had. */
int effect_update_aura_motes(Dots *list)
{
    register Dot *node;
    Dot *spare;
    register Dot *next;
    register Dot *prev;
    register Dot *other;
    register Source *source;
    register Mtx *matrix;
    register Mtx *work;
    register Place *place;
    register Place *key;
    register Place *keys;
    register Place *rates;
    Place *first;
    register Place *second;
    register Place *point;
    register unsigned int *start;
    register Quad *quad;
    register Image *image;
    register int palette;
    register unsigned int mode;
    register unsigned int slot;
    register int life;
    int side;
    register int offset;
    register int index;
    Place *from;
    register int i;
    register float w;
    register float scale;
    register float height;
    register float size;

    side = g_system_game_frame & 1;
    if (!g_system_paused) {
        list->free;
        keys = g_aura_start_points[side];
        rates = g_aura_velocities[side];
        /* Start up to 16 new motes: move them from the free list to the used list. */
        for (i = 0; i < 16; i++) {
            keys->x;
            keys->y;
            ((Dot *)i)->prev;
            if (!list->count || (spare = list->free) == list->used)
                break;
            other = spare->next;
            list->free = other;
            other->prev = 0;
            prev = list->tail;
            spare->prev = prev;
            spare->next = 0;
            if (!list->used)
                list->used = spare;
            prev->next = list->tail = spare;
            list->active++;
            list->count--;
            slot = ((unsigned int)spare - (unsigned int)list->node) / sizeof(Dot);
            offset = slot;
            spare->key = &keys[offset];
            if (list->still) {
                spare->place = keys[offset];
                spare->place.u.time = rates[offset].u.time;
            } else
                spare->place = rates[offset];
        }
    }
    second = g_aura_velocities[side];
    first = g_aura_start_points[side];
    /* Load the view matrix at the position of the source. */
    matrix = &list->matrix;
    source = list->source;
    matrix->x = source->x;
    matrix->y = source->y;
    matrix->z = source->z;
    work = &g_effect_scratch_matrix;
    math_mtx_mul(work, &g_render_state.view, matrix);
    ld_ext((float *)work);
    point = g_effect_points;
    /* Open the store queue on the vertex list. */
    start = (unsigned int *)(g_render_state.list + 8);
    QACR0 = (QACR1 = *start >> 24);
    quad = (Quad *)((*start & QUEUE_OFFSET) | STORE_QUEUE);
    node = list->used;
    while (node) {
        place = &node->place;
        key = node->key;
        if (!g_system_paused) {
            if (list->still) {
                /* Mote expired: free it if the effect is over, else restart it. */
                if (!--place->u.time) {
                    if (list->time <= 0) {
                        prev = node->prev;
                        next = node->next;
                        if (prev) {
                            if (node == list->used)
                                list->used = next;
                            prev->next = next;
                            if (!next)
                                list->tail = prev;
                            else
                                next->prev = prev;
                            prev = list->free;
                            list->free = node;
                            node->next = prev;
                            node->prev = 0;
                            prev->prev = node;
                        } else
                            list->used = next;
                        list->active--;
                        node = next;
                        while (0) {
                        } /* SHC regalloc barrier */
                        continue;
                    }
                    index = key->u.time;
                    from = (Place *)(index * 16);
                    key = (Place *)((int)first + (int)from);
                    node->key = key;
                    from = (Place *)((int)from + (int)second);
                    if (0) {
                        first = 0;
                    } /* SHC regalloc barrier */
                    ((Dot *)index)->prev;
                    *place = *key;
                    if (0) {
                        first = 0;
                    } /* SHC regalloc barrier */
                    place->u.time = from->u.time;
                }
                place->x += key->x;
                place->y += key->y;
                place->z += key->z;
                place->y -= (rand() & SC_RAND_MAX) * 7.3242183e-06f;
            } else {
                if (!--place->u.time) {
                    if (list->time <= 0) {
                        prev = node->prev;
                        next = node->next;
                        if (prev) {
                            if (node == list->used)
                                list->used = next;
                            prev->next = next;
                            if (!next)
                                list->tail = prev;
                            else
                                next->prev = prev;
                            prev = list->free;
                            list->free = node;
                            node->next = prev;
                            node->prev = 0;
                            prev->prev = node;
                        } else
                            list->used = next;
                        list->active--;
                        node = next;
                        continue;
                    }
                    index = key->u.time;
                    from = (Place *)(index * 16);
                    key = (Place *)((int)first + (int)from);
                    node->key = key;
                    from = (Place *)((int)from + (int)second);
                    if (0) {
                        first = 0;
                    } /* SHC regalloc barrier */
                    ((Dot *)index)->prev;
                    *place = *from;
                }
                place->x -= key->x;
                place->y -= key->y;
                place->z -= key->z;
            }
        }
        /* Project the mote and draw it as one sprite picked by its age. */
        life = place->u.time;
        place->u.w = 1.0f;
        math_project_point(place, point);
        place->u.time = life;
        life = (life + 9) / 2;
        image = list->image;
        if (image == g_dust_images + 28 && life < 4) {
            palette = 52;
            mode = 0x0C000000;
        } else {
            palette = -1;
            mode = SC_BLEND_ADD;
        }
        image += life;
        quad = render_begin_sprites(quad, image, palette, g_spark_fade_colors_last.v[0], mode,
                                    list->fighter);
        w = point->u.w;
        if (w != k_float_max) {
            point->z = w;
            scale = g_render_state.view_scale * (life * 2 * 0.001f + 0.096f) * w;
            size = scale * scale;
            if (size < 0.0f)
                size = -size;
            height = scale * g_render_state.screen_scale_y;
            scale *= g_render_state.width;
            render_build_sprite_quad(quad, scale, height, point);
            quad->uv[0] = image->uv[0];
            quad->uv[1] = image->uv[1];
            quad->uv[2] = image->uv[3];
            prefetch((char *)quad + SC_CACHE_LINE);
            quad++;
        }
        node = node->next;
    }
    /* Keep the vertices, except on the skipped frames of alternating effects. */
    if (!g_system_effects_alternate || (((int *)list)[-2] & 1) == g_system_tick_parity) {
        register unsigned int word = QUEUE_AREA;

        if (0) /* SHC regalloc barrier */
            list->time = 0xE0000000;
        *start = (word & *start) | ((unsigned int)quad & QUEUE_OFFSET);
    }
    if (!g_system_paused) {
        list->time--;
        if (list->time == 12)
            effect_spawn_drift_picture(list->fighter, list->source, 0x8081);
    }
    /* The effect ends when no mote is left. */
    if (!list->count && !list->active) {
        list->source->count--;
        return -1;
    }
    return 0;
}

/* Starts the burst where a fighter hits the ground, or the water after a ring out. packed: bits 0-5 the duration,
 * 6 more pieces, 7-10 the picture, 11-14 the point of the body, 15 the picture of the stage. Returns the entry for
 * the replay if one was recorded, else 0. */
Entry *effect_start_ground_burst(Fighter *fighter, int packed)
{
    Effect *effect;
    Vec4 *scale;
    Mtx *matrix;
    int flags;
    int kind;
    int index;
    register Vec4 *place;
    Match *match;
    int *color;
    register Node *node;
    Node *last;
    int i;
    register Recorder *recorder;
    register Entry *entry;
    Record *record;

    flags = (unsigned short)packed;
    kind = 15 & (flags >> 7);
    if (kind != 1 && fighter->ringout_phase > SC_RINGOUT_TEETERING)
        return 0;
    effect = effect_alloc(15);
    if (!effect)
        return 0;
    effect->fighter = fighter;
    scale = &effect->scale;
    scale->x = scale->y = scale->z = 0.35999997f;
    scale->w = 1.0f;
    matrix = &effect->matrix;
    math_mtx_rot_zyx_bams(matrix, 0, 0, 0x4000);
    matrix->x = matrix->y = matrix->z = 0.0f;
    matrix = &effect->second;
    math_mtx_set_scale(matrix, 1.0f);
    /* Where it starts: a joint, or one of two points between them. */
    index = 15 & (flags >> 11);
    if (index <= 13)
        place = (Vec4 *)&fighter->model->joint[g_ground_burst_bones[index]].x;
    else
        place = &fighter->body_points[index - 14];
    if (0) {
        matrix->x = 1.0f;
    } /* SHC regalloc barrier */
    matrix->x = place->x;
    matrix->z = place->z;
    effect->palette = -1;
    match = &g_match;
    color = g_ground_burst_win_images;
    /* On the ground, or out of the ring with a splash. */
    if (fighter->ringout_phase <= SC_RINGOUT_TEETERING) {
        matrix->y = 0.0f;
        if (flags & 0x8000) {
            effect->image = color[match->result->win];
            fighter_play_sound(fighter, 148);
        } else
            effect->image = g_effect_image_table[kind];
        effect->rising = 0;
        effect->node_count = ((1 & (flags >> 6)) + 2) * 16;
    } else {
        matrix->y = place->y;
        effect->image = color[match->result->lose];
        fighter_play_sound(fighter, 149);
        effect->rising = 1;
        effect->node_count = 64;
        effect_spawn_drift_picture(fighter, &matrix->x, 133);
        effect_start_ring(fighter, &matrix->x, 0, 1.9999998f);
    }
    effect->count = ((flags & 63) + 1) * 2;
    effect->active = 0;
    /* All nodes are free. */
    node = effect->node;
    effect->free = node;
    effect->used = 0;
    last = 0;
    for (i = 0; i < 63; i++) {
        node->prev = last;
        node->next = node + 1;
        last = node;
        node++;
    }
    effect->tail = node;
    node->prev = last;
    node->next = 0;
    /* Record it for the replay. */
    if (match->recording && effect->rising) {
        recorder = &g_effect_record_ring;
        recorder->index++;
        if (recorder->index >= 768)
            recorder->index = 0;
        entry = &recorder->entries[recorder->index];
        entry->kind = 4;
        record = &entry->record;
        record->fighter = fighter;
        record->flags = flags;
    } else
        entry = 0;
    return entry;
}

/* @unit 8c0b449e-8c0b45ee @fill 00:NOP -round=zero -speed */

typedef struct { float m[3][4]; float x, y, z, w; } Mtx;

typedef struct Node {
    struct Node *prev, *next;
    int unk_08[5];
} Node;                             /* 0x1C bytes */

typedef struct { int unk_00[3]; int count; } Part;

typedef struct {
    char unk_0000[0x5920];
    int part;
    Part parts[8];                  /* 0x5924 */
} Fighter;

typedef struct {
    Node *free;
    Node *used;
    Node *tail;
    Node node[64];
    Fighter *fighter;               /* 0x70C */
    Part *part;
    Mtx matrix;
    int still;
    int image;
    int node_count;
    int count;                      /* 0x760 */
    int active;
} Effect;

extern Effect *effect_alloc(int kind);
extern void math_mtx_rot_zyx_bams(Mtx *matrix, int x, int y, int z);
extern void math_matrix_scale_axes(Mtx *matrix, void *scale);
extern void effect_spawn_drift_picture(Fighter *fighter, void *place, int sound);
extern int g_effect_image_table[];
extern char g_aura_mote_flat_scale[];

void effect_start_aura_motes(Fighter *fighter, int packed)
{
    register Effect *effect;
    register Mtx *matrix;
    int flags;
    register Node *node;
    register Node *last;
    register int i;

    effect = effect_alloc(13);
    if (effect) {
        flags = (unsigned short)packed;
        effect->fighter = fighter;
        effect->part = &fighter->parts[fighter->part];
        effect->part->count++;
        matrix = &effect->matrix;
        math_mtx_rot_zyx_bams(matrix, 0, 0, 0);
        if (flags & 64)
            math_matrix_scale_axes(matrix, g_aura_mote_flat_scale);
        effect->still = flags >> 15;
        effect->image = g_effect_image_table[(flags >> 11) & 15];
        effect->node_count = (((flags >> 7) & 3) + 1) * 16;
        effect->count = (flags & 63) * 2 + 1;
        effect->active = 0;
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
        if (effect->count <= 12)
            effect_spawn_drift_picture(fighter, 0, 0x8081);
    }
}

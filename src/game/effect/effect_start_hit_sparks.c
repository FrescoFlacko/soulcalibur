/* @unit 8c0af220-8c0af300 -round=zero -speed */
/* Starts the shower of sparks of a hit. */

typedef struct {
    float unk_00[12];
    float x, y, z, w;
} Mtx;
typedef struct {
    float x, y, z;
} Vec;
typedef struct {
    char unk_0000[0x5BA4];
    Vec rot;
} Fighter;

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
    Mtx second;
    int count;
    int active;
    int bone;
} Effect;

extern Effect *effect_alloc(int kind);
extern void math_mtx_rot_zyx(Mtx *m, float x, float y, float z);
extern int g_effect_bone_table[];

void effect_start_hit_sparks(Fighter *fighter, int kind, int count)
{
    register Effect *effect;
    register Mtx *matrix;
    register Vec *rot;
    register Node *node;
    register Node *last;
    register int i;

    effect = effect_alloc(3);
    if (effect) {
        effect->fighter = fighter;
        effect->bone = g_effect_bone_table[kind];
        rot = &fighter->rot;
        matrix = &effect->matrix;
        math_mtx_rot_zyx(matrix, rot->x, rot->y, rot->z);
        matrix->x = (matrix->y = (matrix->z = 0.0f));
        effect->count = count;
        effect->active = 0;
        node = effect->node;
        effect->free = node;
        effect->used = 0;
        last = 0;
        for (i = 0; i < 63; i++) {
            node->prev = last;
            node->next = 1 + node;
            last = node;
            node++;
        }
        effect->tail = node;
        node->prev = last;
        node->next = 0;
    }
}

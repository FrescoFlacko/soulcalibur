/* @unit 8c0af780-8c0af880 -round=zero -speed */
/* Starts the sparks of metal on metal. */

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
    struct Node *prev;
    struct Node *next;
    int unk_08[12];
} Node;

typedef struct {
    Node *first;
    int unk_04;
    Node *last;
    Node node[64];
    Fighter *owner; /* 0xE0C */
    Mtx turn;
    Mtx place;
    int count;
    int active;
} Trail;

extern Trail *effect_alloc(int kind);
extern void math_mtx_rot_zyx(Mtx *m, float x, float y, float z);
extern void math_mtx_set_scale(Mtx *m, float scale);

/* Start a trail at a point and link its nodes into one list. */
void effect_start_metal_sparks(Fighter *fighter, Vec *v, int count)
{
    register Mtx *matrix;
    register Trail *trail;
    register Node *node;
    register Vec *rot;
    register Node *prev;
    register int i;

    trail = effect_alloc(4);
    if (trail) {
        trail->owner = fighter;
        rot = &fighter->rot;
        matrix = &trail->turn;
        math_mtx_rot_zyx(matrix, rot->x, rot->y, rot->z);
        matrix->x = matrix->z = 0.0f;
        matrix->w = 1.0f;
        matrix->y = v->y;
        matrix = &trail->place;
        math_mtx_set_scale(matrix, 1.0f);
        matrix->x = v->x;
        matrix->y = 0.0f;
        matrix->z = v->z;
        matrix->w = 1.0f;
        trail->count = count;
        trail->active = 0;
        node = trail->node;
        trail->first = node;
        trail->unk_04 = 0;
        for (prev = 0, i = 0; i < 63; i++) {
            node->prev = prev;
            node->next = node + 1;
            prev = node;
            node++;
        }
        trail->last = node;
        node->prev = prev;
        node->next = 0;
    }
}

/* @unit 8c0af780-8c0af880 -round=zero -speed */

typedef struct { float unk_00[12]; float x, y, z, w; } Mtx;
typedef struct { float x, y, z; } Vec;
typedef struct { char unk_0000[0x5BA4]; Vec rot; } Fighter;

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
    Fighter *owner;                 /* 0xE0C */
    Mtx turn;
    Mtx place;
    int count;
    int active;
} Trail;

extern Trail *effect_alloc(int kind);
extern void math_mtx_rot_zyx(Mtx *m, float x, float y, float z);
extern void math_mtx_set_scale(Mtx *m, float scale);

/* Start a trail at a point and link its nodes into one list. */
void effect_start_metal_sparks(Fighter *p, Vec *v, int a)
{
    register Mtx *m;
    register Trail *t;
    register Node *node;
    register Vec *rot;
    register Node *prev;
    register int i;

    t = effect_alloc(4);
    if (t) {
        t->owner = p;
        rot = &p->rot;
        m = &t->turn;
        math_mtx_rot_zyx(m, rot->x, rot->y, rot->z);
        m->x = m->z = 0.0f;
        m->w = 1.0f;
        m->y = v->y;
        m = &t->place;
        math_mtx_set_scale(m, 1.0f);
        m->x = v->x;
        m->y = 0.0f;
        m->z = v->z;
        m->w = 1.0f;
        t->count = a;
        t->active = 0;
        node = t->node;
        t->first = node;
        t->unk_04 = 0;
        for (prev = 0, i = 0; i < 63; i++) {
            node->prev = prev;
            node->next = node + 1;
            prev = node;
            node++;
        }
        t->last = node;
        node->prev = prev;
        node->next = 0;
    }
}

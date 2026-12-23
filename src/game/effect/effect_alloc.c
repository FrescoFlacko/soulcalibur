/* @unit 8c0c2462-8c0c24e0 -round=zero -speed */

typedef struct Node {
    struct Node *prev, *next;
    int kind;
    int time;                       /* 0x0C */
    int work[1];                    /* 0x10 */
} Node;

typedef struct {
    int unk_00;
    Node *free;                     /* 0x04 */
    Node *first, *last;             /* 0x08 */
} List;

extern List *g_effect_pool;
extern int g_effect_update_functions[];

/* Take a free node for an effect of a kind and return its work area. */
void *effect_alloc(int kind)
{
    List *list;
    Node *node;
    register Node *other;

    list = g_effect_pool;
    if (!list)
        return 0;
    node = list->free;
    if (node != list->first) {
        other = node->next;
        list->free = other;
        other->prev = 0;
        other = list->last;
        node->prev = other;
        node->next = 0;
        if (!list->first)
            list->first = node;
        list->last = node;
        other->next = node;
        node->kind = kind;
        node->time = g_effect_update_functions[kind];
        return node->work;
    }
    return 0;
}

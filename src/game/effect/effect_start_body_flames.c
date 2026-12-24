/* @unit 8c0b26e0-8c0b28c0 -round=zero -speed */
/* Starts the flames on the body of a fighter. */

typedef struct Node {
    struct Node *prev, *next;
    int unk_08[6];
} Node; /* 0x20 bytes */

typedef struct {
    Node *free;
    Node *used;
    Node *tail;
    Node node[64];
    char *fighter; /* 0x80C */
    int time; /* 0x810 */
    int active;
    int parts; /* 0x818 */
    int part;
    int style;
    int palette;
    int steady;
} Effect;

extern Effect *effect_alloc(int kind);
extern unsigned short g_effect_palette_table[];
extern int g_effect_quiet_start;

/* Starts flames on the body of a fighter. packed: bits 0-4 the part of the body, 5-8 the palette (14 for none),
 * 9-12 the style, 15 a whole group of parts. */
void effect_start_body_flames(char *fighter, int packed)
{
    register Effect *effect;
    register int flags;
    int one;
    register int mask;
    register int part;
    register Node *node;
    register Node *last;
    register int i;

    effect = effect_alloc(8);
    if (effect) {
        packed = (unsigned short)packed;
        flags = packed;
        effect->fighter = fighter;
        effect->part = 2;
        one = 1;
        /* A group: the whole body, or the limb that the part belongs to. */
        if (flags & 0x8000) {
            part = flags & 31;
            if (part == 30)
                part = 0x36440;
            else if (part == 0)
                part = 277;
            else if (part == 11)
                part = 0x9800;
            else {
                part = one << part;
                if (part & 0x70)
                    part = 0x70;
                else if (part & 0x700)
                    part = 0x700;
                else if (part & 0x7000)
                    part = 0x7000;
                else if (part & 0x38000)
                    part = 0x38000;
                else if (part & 0xFE00000)
                    part = 0xFE00000;
            }
            effect->parts = part;
        } else
            effect->parts = one << (flags & 31);
        effect->time = 30;
        /* Go to the first part of the set. */
        while (!(effect->parts & one)) {
            effect->parts >>= 1;
            effect->part++;
            effect->time--;
        }
        mask = 15;
        effect->style = (flags >> 9) & mask;
        part = mask & (flags >> 5);
        if (part == 14)
            effect->palette = -1;
        else
            effect->palette = g_effect_palette_table[part];
        if (!g_effect_quiet_start)
            effect->steady = 0;
        else
            effect->steady = one;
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
    }
}

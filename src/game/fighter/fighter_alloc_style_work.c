/* @unit 8c04cf60-8c04d000 -round=zero -speed */
extern void *memset(void *, int, unsigned);

typedef struct { char unk_0000[0x5C0C]; int side; char unk_5C10[0x5D40 - 0x5C10]; int kind; } Body;
extern struct { int unk_0, unk_4; char *work[2]; } g_weapon_chain_work;

char *fighter_alloc_style_work(Body *b, char *p)
{
    switch (b->kind) {
    case 4:
        g_weapon_chain_work.work[b->side] = p;
        memset(p, 0, 0x6c);
        p += 0x6c;
        break;
    case 11:
        g_weapon_chain_work.work[b->side] = p;
        memset(p, 0, 0x168);
        p += 0x168;
        break;
    default:
        g_weapon_chain_work.work[b->side] = 0;
        break;
    }
    return p;
}

/* @unit 8c01e560-8c01e6a0 -round=zero -speed */
#include "game/fighter.h"

typedef struct { int n[173]; char data[1]; } Motion;
extern int align_up_4(int n);

void moveset_bind_tables(Fighter *f, Motion *head, int side)
{
    char *p;

    f->move_counts[side] = head->n[0];
    f->move_headers[side] = head->data;
    p = head->data;
    p += head->n[0] * 32;
    f->cancel_tables[side] = p;
    p += head->n[1] * 12;
    f->link_tables[side] = p;
    p += head->n[2] * 8;
    f->unk_7B7C[side] = p;
    p += head->n[3] * 4;
    f->unk_7B84[side] = p;
    p += head->n[4] * 4;
    f->attack_tables[side] = p;
    p += head->n[5] * 36;
    f->throw_tables[side] = p;
    p += head->n[6] * 4;
    f->reaction_tables_a[side] = p;
    p += head->n[7] * 16;
    f->reaction_tables_b[side] = p;
    p += head->n[8] * 16;
    f->reaction_tables_c[side] = p;
    p += head->n[9] * 6;
    f->unk_7BB4[side] = p;
    p += head->n[10];
    f->unk_7BBC[side] = p;
    p += head->n[11];
    f->unk_7BC4[side] = align_up_4((int)p);
}

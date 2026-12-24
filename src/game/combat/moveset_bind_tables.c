/* @unit 8c01e560-8c01e6a0 -round=zero -speed */
/* Points a fighter at the tables inside its loaded motion file. */
#include "game/fighter.h"

typedef struct {
    int n[173];
    char data[1];
} Motion;
extern int align_up_4(int n);

/* Sizes of the entries in the tables of a move set. */
#define MOVE_HEADER_BYTES 32
#define CANCEL_BYTES 12
#define LINK_BYTES 8
#define ATTACK_BYTES 36
#define THROW_BYTES 4
#define REACTION_A_BYTES 16
#define REACTION_B_BYTES 16
#define REACTION_C_BYTES 6

void moveset_bind_tables(Fighter *f, Motion *head, int side)
{
    char *cursor;

    f->move_counts[side] = head->n[0];
    f->move_headers[side] = head->data;
    cursor = head->data;
    cursor += head->n[0] * MOVE_HEADER_BYTES;
    f->cancel_tables[side] = cursor;
    cursor += head->n[1] * CANCEL_BYTES;
    f->link_tables[side] = cursor;
    cursor += head->n[2] * LINK_BYTES;
    f->unk_7B7C[side] = cursor;
    cursor += head->n[3] * 4;
    f->unk_7B84[side] = cursor;
    cursor += head->n[4] * 4;
    f->attack_tables[side] = cursor;
    cursor += head->n[5] * ATTACK_BYTES;
    f->throw_tables[side] = cursor;
    cursor += head->n[6] * THROW_BYTES;
    f->reaction_tables_a[side] = cursor;
    cursor += head->n[7] * REACTION_A_BYTES;
    f->reaction_tables_b[side] = cursor;
    cursor += head->n[8] * REACTION_B_BYTES;
    f->reaction_tables_c[side] = cursor;
    cursor += head->n[9] * REACTION_C_BYTES;
    f->unk_7BB4[side] = cursor;
    cursor += head->n[10];
    f->unk_7BBC[side] = cursor;
    cursor += head->n[11];
    f->unk_7BC4[side] = align_up_4((int)cursor);
}

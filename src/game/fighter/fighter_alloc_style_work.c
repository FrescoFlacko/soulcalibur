/* @unit 8c04cf60-8c04d000 -round=zero -speed */
/* Work memory for the weapon styles that need it (nunchaku and whip sword). */
#include "game/sc_gameplay_defs.h"
extern void *memset(void *, int, unsigned);

typedef struct {
    char unk_0000[0x5C0C];
    int side;
    char unk_5C10[0x5D40 - 0x5C10];
    int body_parts_character;
} Body;
extern struct {
    int unk_0, unk_4;
    char *work[2];
} g_weapon_chain_work;

#define STYLE_WORK_1_BYTES 0x6c
#define STYLE_WORK_2_BYTES 0x168

char *fighter_alloc_style_work(Body *body, char *work)
{
    switch (body->body_parts_character) {
    case SC_CHAR_MAXI:
        g_weapon_chain_work.work[body->side] = work;
        memset(work, 0, STYLE_WORK_1_BYTES);
        work += STYLE_WORK_1_BYTES;
        break;
    case SC_CHAR_IVY:
        g_weapon_chain_work.work[body->side] = work;
        memset(work, 0, STYLE_WORK_2_BYTES);
        work += STYLE_WORK_2_BYTES;
        break;
    default:
        g_weapon_chain_work.work[body->side] = 0;
        break;
    }
    return work;
}

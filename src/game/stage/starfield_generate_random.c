/* @unit 8c087820-8c087960 @fill NOP:00 -round=zero -speed */
/* Fills a star field with random stars. */
#include "game/sc_gameplay_defs.h"

typedef struct {
    short x, y, z;
} Star;

extern int rand(void);
extern int rand_lfsr(void);

Star *starfield_generate_random(Star **pool, int count)
{
    int flat = 0;
    int start = *(int *)pool;
    Star *stars;
    Star *p;
    int i;
    int end;

    if (count < 0) {
        flat = 1;
        count = -count;
    }
    stars = (Star *)((start + SC_ALIGN_32) & ~SC_ALIGN_32);
    p = stars;
    count--;
    for (i = 0; i < count; i++, p++) {
        p->y = rand_lfsr() << 1;
        if (!flat) {
            p->x = ((rand() & 0x1FF) + 266) | ((rand_lfsr() & SC_ROLL_64) == 19 ? 0x4000 : 0);
            p->z = rand() * 0.4f + 19660.1973f;
        } else {
            p->x = ((rand_lfsr() & 0xFF) + (rand() & 0x1FF)) |
                   ((rand_lfsr() & SC_ROLL_32) == 11 ? 0x4000 : 0);
            p->z = rand() + rand_lfsr();
        }
    }
    p->x = p->y = p->z = -1;
    end = (int)stars + (count + 1) * sizeof(Star);
    *(int *)pool = end;
    return stars;
}

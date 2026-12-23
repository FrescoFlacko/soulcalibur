/* @unit 8c0641b4-8c0642e0 @fill NOP:00 -round=zero -noextra -speed */
#include "game/sh4_math.h"

extern int g_system_all_costumes_on;
extern void render_line(Vec4 *, Vec4 *, unsigned, int);

/* Draws a cross at p. */
void render_cross_marker(Vec3 *p, unsigned color)
{
    Vec4 a, b;
    a.x = p->x + -4.0f; a.y = p->y + -4.0f; a.z = p->z;
    b.x = p->x + 4.0f; b.y = p->y + 4.0f; b.z = p->z;
    render_line(&a, &b, color, 0);
    a.x = p->x + 4.0f; a.y = p->y + -4.0f; a.z = p->z;
    b.x = p->x + -4.0f; b.y = p->y + 4.0f; b.z = p->z;
    render_line(&a, &b, color, 0);
}

/* Whether a fighter of this kind has the special look for outfit `n` (0 to 3). */
int fighter_has_extra_costume(int kind, int n)
{
    if (g_system_all_costumes_on) return 1;
    else if (n & ~3) return 0;
    else if (kind == 1 || kind == 3 || kind == 18 || kind == 12 || kind == 13 || kind == 4
             || kind == 17 || kind == 6 || kind == 11 || kind == 5) return 1;
    else return 0;
}

int fighter_get_extra_costume_count(void)
{
    if (g_system_all_costumes_on) return 19;
    return 10;
}

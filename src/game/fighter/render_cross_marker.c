/* @unit 8c0641b4-8c0642e0 @fill NOP:00 -round=zero -noextra -speed */
/* Debug cross marker, and which characters have extra costumes. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

extern int g_system_all_costumes_on;
extern void render_line(Vec4 *, Vec4 *, unsigned, int);

#define MARKER_SIZE 4.0f
#define MARKER_SIZE_BACK (-4.0f)
#define EXTRA_COSTUME_MASK 3
#define ALL_COSTUMES 19
#define USUAL_COSTUMES 10

/* Draws a cross at p. */
void render_cross_marker(Vec3 *p, unsigned color)
{
    Vec4 line_start, line_end;
    line_start.x = p->x + MARKER_SIZE_BACK;
    line_start.y = p->y + MARKER_SIZE_BACK;
    line_start.z = p->z;
    line_end.x = p->x + MARKER_SIZE;
    line_end.y = p->y + MARKER_SIZE;
    line_end.z = p->z;
    render_line(&line_start, &line_end, color, 0);
    line_start.x = p->x + MARKER_SIZE;
    line_start.y = p->y + MARKER_SIZE_BACK;
    line_start.z = p->z;
    line_end.x = p->x + MARKER_SIZE_BACK;
    line_end.y = p->y + MARKER_SIZE;
    line_end.z = p->z;
    render_line(&line_start, &line_end, color, 0);
}

/* Whether a fighter of this kind has the special look for outfit `costume` (0 to 3). */
int fighter_has_extra_costume(int kind, int costume)
{
    if (g_system_all_costumes_on)
        return 1;
    else if (costume & ~EXTRA_COSTUME_MASK)
        return 0;
    else if (kind == SC_CHAR_MITSURUGI || kind == SC_CHAR_TAKI || kind == SC_CHAR_ASTAROTH ||
             kind == SC_CHAR_KILIK || kind == SC_CHAR_XIANGHUA || kind == SC_CHAR_MAXI ||
             kind == SC_CHAR_NIGHTMARE || kind == SC_CHAR_SOPHITIA || kind == SC_CHAR_IVY ||
             kind == SC_CHAR_VOLDO)
        return 1;
    else
        return 0;
}

int fighter_get_extra_costume_count(void)
{
    if (g_system_all_costumes_on)
        return ALL_COSTUMES;
    return USUAL_COSTUMES;
}

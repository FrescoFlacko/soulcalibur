/* @unit 8c05c520-8c05caa0 -round=zero -speed */
/* Mission mode: scrolls the map to a place. */
#include "game/sc_ui_defs.h"

typedef struct {
    int count;
} Page;
typedef struct {
    char pad_00[0x24];
    Page *page[1];
} Table;
typedef struct {
    int state;
    int timer;
    char pad_08[0x20];
    Table *table;
    float scroll;
    int flip;
    int cur;
    char pad_38[0xC];
    int dir;
    char pad_48[4];
    float mark;
} Menu;
typedef struct {
    char pad_00[8];
    unsigned flags;
    char pad_0C[0x34];
} Tex;
typedef struct {
    short tile;
    char pad_0002[0xA];
    float x;
    char pad_0010[4];
    float z;
    char pad_0018[0x18];
    Tex tex[224];
    char map[8][16];
} Plane;
typedef struct {
    char *image[0x14F];
    int turned_by_arrow;
    float ofs;
} Work;
typedef struct {
    char pad_000000[0x2C8000];
    char work[1];
} Net;

extern Menu g_mode_work;
extern Plane g_scroll_plane;
extern Net *g_work_ram;
extern void texture_set_page(int);
extern void scroll_load_texture(int, int, int, int, char *);

#define WORK ((Work *)(g_work_ram->work + 0x262000))

/* Scrolls the mission map to the next page: 16 frames of 40 pixels. The new page is loaded into the half of the
 * texture cells that is not in use, and its columns replace the old ones in the tile map as they come into view.
 * After a turn with the arrow the cursor moves along to the other side. */
void mission_state_scroll_map(void)
{
    int dir = g_mode_work.dir;
    int current = g_mode_work.cur + dir;
    Table *table = g_mode_work.table;
    int base = g_mode_work.flip ? 80 : 0;
    int next;
    int i = 0;
    int offset;
    int j;
    Work *v, *w;

    if (g_mode_work.timer == 0) {
        /* First frame: load the picture of the new page. */
        g_mode_work.flip ^= 1;
        next = g_mode_work.flip ? 80 : 0;
        texture_set_page((next + 15) / 16);
        g_scroll_plane.tile = next;
        for (i = 0; i < table->page[current]->count; i++) {
            scroll_load_texture(64, 64, SC_TEXTURE_PALETTE_8BIT, 1,
                                WORK->image[current] + i * 0x1000);
            g_scroll_plane.tex[next + i].flags |= 0x2000000;
        }
        WORK->ofs = 0.0f;
        return;
    }
    if (g_mode_work.timer <= 16) {
        if (dir > 0) {
            /* To the right: fill in columns at the right edge. */
            g_mode_work.scroll += 40.0f;
            g_scroll_plane.x -= 40.0f;
            WORK->ofs -= 40.0f;
            current--;
            offset = (int)(g_mode_work.scroll - (float)(current * SC_SCREEN_WIDTH));
            if (WORK->turned_by_arrow)
                g_mode_work.mark -= 33.5f;
            while (WORK->ofs <= 0.0f) {
                for (j = 0; j < 8; j++) {
                    g_scroll_plane
                        .map[j][((int)(g_mode_work.scroll + (v = WORK)->ofs) + SC_SCREEN_WIDTH) /
                                64 % 16] = ((int)v->ofs + offset) / 64 + base + j * 10;
                }
                WORK->ofs += 64.0f;
            }
        } else {
            /* To the left: fill in columns at the left edge. */
            g_mode_work.scroll -= 40.0f;
            g_scroll_plane.x += 40.0f;
            WORK->ofs += 40.0f;
            current++;
            offset = (int)(g_mode_work.scroll - (float)(current * SC_SCREEN_WIDTH));
            if (WORK->turned_by_arrow)
                g_mode_work.mark += 33.5f;
            while (WORK->ofs >= 0.0f) {
                for (j = 0; j < 8; j++) {
                    g_scroll_plane
                        .map[j][(((int)(g_mode_work.scroll + (w = WORK)->ofs) - 64) / 64 + 16) %
                                16] = ((int)w->ofs + offset + 576) / 64 + base + j * 10;
                }
                WORK->ofs -= 64.0f;
            }
        }
    } else {
        /* Done: set the exact position. */
        g_scroll_plane.z = 100.0f;
        g_mode_work.state = SC_MISSION_STATE_MOVE_CURSOR;
        g_mode_work.cur = current;
        if (WORK->turned_by_arrow)
            g_mode_work.mark = g_mode_work.dir > 0 ? 8.0f : 608.0f;
        g_scroll_plane.x = current * -640 + 512;
        g_mode_work.scroll = current * SC_SCREEN_WIDTH;
    }
}

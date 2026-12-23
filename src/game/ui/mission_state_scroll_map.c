/* @unit 8c05c520-8c05caa0 -round=zero -speed */
typedef struct { int count; } Page;
typedef struct { char pad_00[0x24]; Page *page[1]; } Table;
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
typedef struct { char pad_00[8]; unsigned flags; char pad_0C[0x34]; } Tex;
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
typedef struct { char *image[0x14F]; int turned_by_arrow; float ofs; } Work;
typedef struct { char pad_000000[0x2C8000]; char work[1]; } Net;

extern Menu g_mode_work;
extern Plane g_scroll_plane;
extern Net *g_work_ram;
extern void texture_set_page(int);
extern void scroll_load_texture(int, int, int, int, char *);

#define WORK ((Work *)(g_work_ram->work + 0x262000))

void mission_state_scroll_map(void)
{
    int dir = g_mode_work.dir;
    int cur = g_mode_work.cur + dir;
    Table *table = g_mode_work.table;
    int base = g_mode_work.flip ? 80 : 0;
    int next;
    int i = 0;
    int n;
    int j;
    Work *v, *w;

    if (g_mode_work.timer == 0) {
        g_mode_work.flip ^= 1;
        next = g_mode_work.flip ? 80 : 0;
        texture_set_page((next + 15) / 16);
        g_scroll_plane.tile = next;
        for (i = 0; i < table->page[cur]->count; i++) {
            scroll_load_texture(64, 64, 0x700, 1, WORK->image[cur] + i * 0x1000);
            g_scroll_plane.tex[next + i].flags |= 0x2000000;
        }
        WORK->ofs = 0.0f;
        return;
    }
    if (g_mode_work.timer <= 16) {
        if (dir > 0) {
            g_mode_work.scroll += 40.0f;
            g_scroll_plane.x -= 40.0f;
            WORK->ofs -= 40.0f;
            cur--;
            n = (int)(g_mode_work.scroll - (float)(cur * 640));
            if (WORK->turned_by_arrow)
                g_mode_work.mark -= 33.5f;
            while (WORK->ofs <= 0.0f) {
                for (j = 0; j < 8; j++) {
                    g_scroll_plane.map[j][((int)(g_mode_work.scroll + (v = WORK)->ofs) + 640) / 64 % 16] = ((int)v->ofs + n) / 64 + base + j * 10;
                }
                WORK->ofs += 64.0f;
            }
        } else {
            g_mode_work.scroll -= 40.0f;
            g_scroll_plane.x += 40.0f;
            WORK->ofs += 40.0f;
            cur++;
            n = (int)(g_mode_work.scroll - (float)(cur * 640));
            if (WORK->turned_by_arrow)
                g_mode_work.mark += 33.5f;
            while (WORK->ofs >= 0.0f) {
                for (j = 0; j < 8; j++) {
                    g_scroll_plane.map[j][(((int)(g_mode_work.scroll + (w = WORK)->ofs) - 64) / 64 + 16) % 16] = ((int)w->ofs + n + 576) / 64 + base + j * 10;
                }
                WORK->ofs -= 64.0f;
            }
        }
    } else {
        g_scroll_plane.z = 100.0f;
        g_mode_work.state = 2;
        g_mode_work.cur = cur;
        if (WORK->turned_by_arrow)
            g_mode_work.mark = g_mode_work.dir > 0 ? 8.0f : 608.0f;
        g_scroll_plane.x = cur * -640 + 512;
        g_mode_work.scroll = cur * 640;
    }
}

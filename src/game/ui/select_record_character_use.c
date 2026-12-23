/* @unit 8c0ec620-8c0ec900 -round=zero -speed */
#include "game/select.h"

typedef struct {
    char unk_00[0x40];
} TexSlot;

typedef struct {
    char unk_00[0x30];
    TexSlot slot[217];
} TexTable;

extern int g_match_rule;
extern int g_render_scratch;
extern TexTable g_scroll_plane;
extern Teams g_battle_mode_work;
extern void texture_alloc_surface_at(TexSlot *t, int w, int h, int fmt, int addr);
extern void menu_make_small_portrait(TexSlot *t, int n, int base);
extern void save_add_use_count(int n);
extern void save_mark_exhibition_seen(int n);

void select_record_character_use(void)
{
    int i;
    int j;
    Pick *p;

    switch (g_match_rule) {
    case 0:
    case 9:
    case 15:
        break;
    case 11:
        for (i = 0; i < 2; i++) {
            p = &g_mode_work.pick[i];
            if (g_fighters[p->side].control_type == 0) {
                if (p->fighter == 21)
                    save_mark_exhibition_seen(21);
                else
                    save_mark_exhibition_seen(p->fighter);
            }
        }
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 8:
    case 13:
        for (i = 0; i < 2; i++) {
            p = &g_mode_work.pick[i];
            if (g_fighters[p->side].control_type == 0) {
                if (p->fighter == 21) {
                    save_add_use_count(4);
                    save_add_use_count(21);
                } else
                    save_add_use_count(p->fighter);
            }
        }
        break;
    case 7:
        for (i = 0; i < 2; i++) {
            p = &g_mode_work.pick[i];
            if (g_fighters[p->side].control_type == 0) {
                for (j = 0; j < p->size; j++)
                    save_add_use_count(p->fighters[j]);
            }
        }
        break;
    case 12:
        p = &g_mode_work.pick[0];
        if (p->fighter == 21)
            save_add_use_count(4);
        else
            save_add_use_count(p->fighter);
        p = &g_mode_work.pick[1];
        if (p->fighter == 21)
            save_add_use_count(4);
        else
            save_add_use_count(p->fighter);
        break;
    }
}

void select_build_team_icons(void)
{
    unsigned int i;
    register int j;
    int base = g_render_scratch;
    int n;
    int id;
    unsigned int i32;
    int i8;
    n = 0;
    i32 = 0;
    i8 = 0;
    for (i = 0; i < 8; i32 += 32, i8 += 8, i += 4) {
        for (j = 0; j < *(int *)((char *)g_battle_mode_work.n + i); j++, n++) {
            texture_alloc_surface_at(&g_scroll_plane.slot[200 + i8 + j], 32, 32, 2307, n * 2048);
            id = ((int *)((char *)g_battle_mode_work.fighter + i32))[j] << 1;
            id += ((int *)((char *)g_battle_mode_work.costume + i32))[j] & 1;
            menu_make_small_portrait((void *)&g_scroll_plane.slot[200 + i8 + j], id, base);
        }
        texture_alloc_surface_at(g_scroll_plane.slot + 216, 32, 32, 2307, n * 2048);
        menu_make_small_portrait(g_scroll_plane.slot + 216, 0, base);
        if (0) /* SHC regalloc barrier */ i++;
        if (0) i++;
        if (0) i++;
        if (0) i32++;


    }
    if (0) /* SHC regalloc barrier */ g_scroll_plane.unk_00[0] = 70;
    if (0) g_scroll_plane.unk_00[1] = 71;
    if (0) g_scroll_plane.unk_00[2] = 72;
    if (0) g_match_rule = 2307;
}
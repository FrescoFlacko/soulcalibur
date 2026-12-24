/* @unit 8c0ec620-8c0ec900 -round=zero -speed */
/* Character select: counts how often a character is used; also builds the team icons. */
#include "game/select.h"
#include "game/sc_ui_defs.h"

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

/* Counts the use of the chosen characters in the save data, for human players only. Maxi with two nunchaku counts
 * for Maxi too, and the exhibition only notes that a character was seen. */
void select_record_character_use(void)
{
    int i;
    int j;
    Pick *pick;

    switch (g_match_rule) {
    case SC_RULE_NONE:
    case SC_RULE_MOTION_MONITOR:
    case SC_RULE_OPENING_DIRECTION:
        break;
    case SC_RULE_EXHIBITION_THEATER:
        for (i = 0; i < 2; i++) {
            pick = &g_mode_work.pick[i];
            if (g_fighters[pick->side].control_type == SC_CONTROL_HUMAN) {
                if (pick->fighter == SC_CHAR_MAXI_TWO_NUNCHAKU)
                    save_mark_exhibition_seen(SC_CHAR_MAXI_TWO_NUNCHAKU);
                else
                    save_mark_exhibition_seen(pick->fighter);
            }
        }
        break;
    case SC_RULE_ARCADE:
    case SC_RULE_TIME_ATTACK:
    case SC_RULE_VERSUS:
    case SC_RULE_SURVIVAL:
    case SC_RULE_EXTRA_SURVIVAL:
    case SC_RULE_PRACTICE:
    case SC_RULE_MISSION:
    case SC_RULE_CHARACTER_PROFILES:
        for (i = 0; i < 2; i++) {
            pick = &g_mode_work.pick[i];
            if (g_fighters[pick->side].control_type == SC_CONTROL_HUMAN) {
                if (pick->fighter == SC_CHAR_MAXI_TWO_NUNCHAKU) {
                    save_add_use_count(SC_CHAR_MAXI);
                    save_add_use_count(SC_CHAR_MAXI_TWO_NUNCHAKU);
                } else
                    save_add_use_count(pick->fighter);
            }
        }
        break;
    case SC_RULE_TEAM_BATTLE:
        for (i = 0; i < 2; i++) {
            pick = &g_mode_work.pick[i];
            if (g_fighters[pick->side].control_type == SC_CONTROL_HUMAN) {
                for (j = 0; j < pick->size; j++)
                    save_add_use_count(pick->fighters[j]);
            }
        }
        break;
    case SC_RULE_BATTLE_THEATER:
        pick = &g_mode_work.pick[0];
        if (pick->fighter == SC_CHAR_MAXI_TWO_NUNCHAKU)
            save_add_use_count(SC_CHAR_MAXI);
        else
            save_add_use_count(pick->fighter);
        pick = &g_mode_work.pick[1];
        if (pick->fighter == SC_CHAR_MAXI_TWO_NUNCHAKU)
            save_add_use_count(SC_CHAR_MAXI);
        else
            save_add_use_count(pick->fighter);
        break;
    }
}

void select_build_team_icons(void)
{
    unsigned int i;
    register int j;
    int base = g_render_scratch;
    int icon;
    int id;
    unsigned int row_offset;
    int slot_offset;
    icon = 0;
    row_offset = 0;
    slot_offset = 0;
    for (i = 0; i < 8; row_offset += 32, slot_offset += 8, i += 4) {
        for (j = 0; j < *(int *)((char *)g_battle_mode_work.n + i); j++, icon++) {
            texture_alloc_surface_at(&g_scroll_plane.slot[200 + slot_offset + j], 32, 32,
                                     SC_TEXTURE_YUV, icon * 2048);
            id = ((int *)((char *)g_battle_mode_work.fighter + row_offset))[j] << 1;
            id += ((int *)((char *)g_battle_mode_work.costume + row_offset))[j] & 1;
            menu_make_small_portrait((void *)&g_scroll_plane.slot[200 + slot_offset + j], id, base);
        }
        texture_alloc_surface_at(g_scroll_plane.slot + 216, 32, 32, SC_TEXTURE_YUV, icon * 2048);
        menu_make_small_portrait(g_scroll_plane.slot + 216, 0, base);
        if (0) /* SHC regalloc barrier */
            i++;
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            i++; /* SHC regalloc barrier */
        if (0)
            row_offset++; /* SHC regalloc barrier */
    }
    if (0) /* SHC regalloc barrier */
        g_scroll_plane.unk_00[0] = 70;
    if (0)
        g_scroll_plane.unk_00[1] = 71; /* SHC regalloc barrier */
    if (0)
        g_scroll_plane.unk_00[2] = 72; /* SHC regalloc barrier */
    if (0)
        g_match_rule = 2307; /* SHC regalloc barrier */
}
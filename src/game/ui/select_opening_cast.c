/* @unit 8c0e5720-8c0e5a60 -round=zero -speed */
#include "game/select.h"

extern Fighter g_fighters[];
extern void select_apply_costume(void);
extern int select_input_cancel(void);
extern int select_input_confirm(void);
extern void select_input_move_cursor(void);

typedef struct {
    char unk_000[0x64C];
    char fighter[0x20];
    char costume[0x20];
} SaveWork;

extern signed char g_opening_group_neighbours[8][4];
extern int g_opening_group_sizes[8];
extern int g_opening_group_first_slots[8];
extern SaveWork g_save_records;
extern void opening_cast_save_custom(void);

void select_opening_choose_group(void);
void select_opening_choose_member(void);
void select_opening_done(void);

void select_opening_wait_join(void)
{
    Pick *p = g_mode_work.cur;
    Pick *q = g_mode_work.other;

    p->state = 4;
    p->unk_8C = 0;
    p->unk_88 = 0;
    p->unk_90 = 0;
    p->stage_step = 0;
    if (g_fighters[p->side].control_type == 0 && g_mode_work.last_control_type[p->side]) {
        p->flags |= 4;
        p->flags |= 1;
        p->func = select_opening_choose_group;
        p->state = 3;
        p->team_cursor = 0;
        q->func = select_opening_done;
        q->unk_8C = 0;
        q->unk_88 = 0;
        q->unk_90 = 0;
        q->stage_step = 0;
    }
}

void select_opening_choose_group(void)
{
    Pick *p = g_mode_work.cur;
    Pad *pad = p->pad;
    int d = -1;

    g_mode_work.last_side = p->side;
    p->unk_8C = 0;
    p->unk_88 = 1;
    p->unk_90 = 0;
    p->stage_step = 0;
    p->state = 2;
    if (g_system_paused)
        return;
    if (pad->repeat & PAD_DOWN)
        d = 0;
    else if (pad->repeat & PAD_UP)
        d = 1;
    if (d != -1) {
        p->team_cursor = g_opening_group_neighbours[p->team_cursor][d];
        sound_play_se(3, p->side + 35, 0, p->side + 3);
    }
    if (pad->trigger & 0x0240) {
        sound_play_se(3, p->side + 37, 0, p->side + 5);
        if (p->team_cursor == 7) {
            g_mode_work.wait_time = 1;
            p->func = select_opening_done;
            return;
        }
        p->func = select_opening_choose_member;
        p->count = 0;
    }
}

void select_opening_choose_member(void)
{
    Pick *p = g_mode_work.cur;

    p->unk_8C = 1;
    p->unk_88 = 1;
    p->unk_90 = 1;
    p->stage_step = 0;
    p->state = 2;
    if (select_input_cancel()) {
        p->func = select_opening_choose_group;
        return;
    }
    if (select_input_confirm() <= 0) {
        select_input_move_cursor();
        if (p->pad->trigger & 0x0014)
            p->count--;
        if (p->pad->trigger & 0x0088)
            p->count++;
        if (p->count < 0)
            p->count = g_opening_group_sizes[p->team_cursor] - 1;
        if (p->count >= g_opening_group_sizes[p->team_cursor])
            p->count = 0;
        return;
    }
    if (p->team_cursor == 4 || p->team_cursor == 5) {
        p->costume = 0;
        p->locked_costume = 0;
        select_apply_costume();
    }
    g_save_records.fighter[g_opening_group_first_slots[p->team_cursor] + p->count] = p->fighter;
    g_save_records.costume[g_opening_group_first_slots[p->team_cursor] + p->count] = p->costume;
    opening_cast_save_custom();
    p->count++;
    if (p->costume == 2)
        p->costume = 0;
    if (p->count == g_opening_group_sizes[p->team_cursor]) {
        p->team_cursor = g_opening_group_neighbours[p->team_cursor][1];
        p->func = select_opening_choose_group;
    }
}

void select_opening_done(void)
{
}

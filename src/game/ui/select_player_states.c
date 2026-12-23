/* @unit 8c0e2f00-8c0e4760 -round=zero -speed */
#include "game/select.h"

extern Teams g_battle_mode_work;
extern int select_resolve_weapon(int fighter, int costume, int n);
extern int select_input_confirm(void);
extern int select_input_move_cursor(void);
extern void select_single_choose(void);
extern void select_single_confirmed(void);
extern void select_single_choose_stage(void);
extern void select_single_done(void);
extern void select_versus_choose(void);
extern void select_versus_decide(void);
extern void select_versus_confirmed(void);
extern void select_versus_choose_stage(void);
extern void select_versus_done(void);
extern void select_team_choose_size(void);
extern void select_team_choose_members(void);

/* The next function of the original file.  SHC reloads the address of a function of the same file for
   every use, and does the same for an address of plain data; it shares an external function's. */

extern const char select_team_confirmed;

#define NEXT ((void (*)(void))&select_team_confirmed)

int select_nth_open_character(int n)
{
    int i = -1;
    int k = 0;

    while (k <= n) {
        i++;
        if (i >= 22)
            i = 1;
        if (g_mode_work.open[i][0])
            k++;
    }
    return i;
}

void select_pick_random_character(void)
{
    Select *s = &g_mode_work;
    Pick *p = s->cur;
    int again = 1;
    int n;

    do {
        if (s->open[0][0])
            n = rand() % (s->nfighter - 1) + 1;
        else
            n = rand() % s->nfighter;
        n = select_nth_open_character(n);
        p->fighter = n;
        p->costume = p->side;
        if (s->usable())
            again = 0;
    } while (again);
}

void select_build_random_team(void)
{
    Teams *t = &g_battle_mode_work;
    Pick *p = g_mode_work.cur;
    int side = 1 - p->side;
    int i;
    int j;
    int id;
    int c;
    int o;
    Teams *u;

    t->n[side] = p->size;
    fighter_clear_character_history(&g_fighters[p->side]);
    for (i = 0; i < p->size; i++) {
        id = character_pick_random(&g_fighters[p->side], 0x3000);
        fighter_push_character_history(&g_fighters[p->side], id);
        if (g_mode_work.open[id][2] & 1)
            c = rand() % 3;
        else
            c = rand() % 2;
        for (j = 0; j < p->size; j++) {
            if (id == p->fighters[j]) {
                if (g_mode_work.open[id][2] & 1)
                    c = (p->costumes[j] + rand() % 2 + 1) % 3;
                else
                    c = 1 - p->costumes[j];
            }
        }
        if (id == 16)
            o = 3;
        else
            o = c == 2 ? rand() % 2 : c;
        u = t;
        u->fighter[side][i] = id;
        u->costume[side][i] = c;
        u->weapons[side][i] = o;
        u->bout_opponents[side][i] = -1;
        u->bout_results[side][i] = 0;
        u->damage_dealt[side] = 0.0f;
        u->ring_outs[side] = 0;
        u->random_start[side] = 1;
    }
}

int select_is_pick_usable(void)
{
    Pick *p = g_mode_work.cur;
    Pick *q = g_mode_work.other;

    if (!(q->flags & 4) || q->fighter != p->fighter || q->costume != p->costume) {
        if (g_mode_work.open[p->fighter][p->costume])
            return 1;
    }
    return 0;
}

int select_is_team_pick_usable(void)
{
    Pick *p = g_mode_work.cur;
    Pick *q = g_mode_work.other;
    int i;

    for (i = 0; i < q->count; i++) {
        if (p->fighter == q->fighters[i] && p->costume == q->costumes[i])
            return 0;
    }
    for (i = 0; i < p->count; i++) {
        if (p->fighter == p->fighters[i])
            return 0;
    }
    if (g_mode_work.open[p->fighter][p->costume])
        return 1;
    return 0;
}

void select_apply_costume(void)
{
    Select *s = &g_mode_work;
    Pick *p = s->cur;
    Pick *q = s->other;

    if (!(q->flags & 4) || q->fighter != p->fighter || q->costume != p->locked_costume)
        p->costume = p->locked_costume;
    else
        p->costume = 1 - q->costume;
}

void select_apply_team_costume(void)
{
    int found = 0;
    Pick *p = g_mode_work.cur;
    Pick *q = g_mode_work.other;
    int i;

    for (i = 0; i < q->count; i++) {
        if (p->fighter == q->fighters[i] && p->locked_costume == q->costumes[i]) {
            found = 1;
            i = 10;
        }
    }
    if (!found)
        p->costume = p->locked_costume;
    else
        p->costume = 1 - p->locked_costume;
}

void select_store_pick_to_fighter(Pick *p, Fighter *f)
{
    f->character = p->fighter;
    f->costume = p->costume;
    f->selected_character = p->fighter;
    f->weapon_variant = select_resolve_weapon(p->fighter, p->costume, p->weapon);
    if (p->is_metal == 1)
        f->costume |= 0x80000000;
}

int select_resolve_weapon(int fighter, int costume, int n)
{
    if (n == -1) {
        if (fighter != 16)
            return costume & 1;
        return 3;
    }
    if (n == 2)
        return 3;
    return n;
}

int select_input_team_size(void)
{
    Pick *p = g_mode_work.cur;
    Pad *pad = p->pad;

    if (g_system_paused)
        return 0;
    {
        if (pad->trigger & 0x240) {
            sound_play_se(3, p->side + 37, 0, p->side + 5);
            return 1;
        }
        {
            int d = ((pad->repeat & PAD_RIGHT) != 0) - ((pad->repeat & PAD_LEFT) != 0);

            p->team_cursor += d;
            if (p->team_cursor < 0)
                p->team_cursor = 0;
            else if (p->team_cursor > p->team_cursor_max)
                p->team_cursor = p->team_cursor_max;
            else if (d)
                sound_play_se(3, p->side + 35, 0, p->side + 3);
        }
    }
    return 0;
}

int select_input_cancel(void)
{
    Pad *pad = g_mode_work.cur->pad;

    if (g_system_paused)
        return 0;
    if (pad->trigger & 0x20) {
        sound_play_se(3, 49, 0, -1);
        return 1;
    }
    return 0;
}

int select_input_stage(void)
{
    Select *s = &g_mode_work;
    Pick *p = s->cur;
    Pad *pad = p->pad;
    int dx;
    int dy;
    int b;
    int n, col, row;

    if (g_system_paused)
        return 0;
    if (s->stage_slide_frame < 30)
        return 0;
    {
        col = (n = s->stage) % 4;
        row = s->stage / 4;
        dx = ((pad->repeat & 0x0400) != 0) - ((pad->repeat & 0x0800) != 0);
        dy = ((pad->repeat & 0x1000) != 0) - ((pad->repeat & 0x2000) != 0);
        if (pad->trigger & 0x100) {
            if (stage_is_unlocked(stage_get_variant_id(s->stage_list[n], 1 - s->stage_variant)))
                s->stage_variant = 1 - s->stage_variant;
        }
        if (dx || dy) {
            int rows = s->nstage / 4;
            int rem = s->nstage - (rows * 4);
            int max;
            if (row == rows)
                max = rem - 1;
            else
                max = 3;
            if ((col + dx) < 0) {
                dx = 0;
                col = max;
                dy = 0;
                sound_play_se(3, p->side + 35, 0, p->side + 3);
            }
            if ((col + dx) > max) {
                dx = 0;
                dy = 0;
                col = 0;
                sound_play_se(3, p->side + 35, 0, p->side + 3);
            }
            col += dx;
            if (((row + dy) > rows) || (((row + dy) == rows) && (col > (rem - 1)))) {
                row = 0;
                dy = 0;
                dx = 0;
                sound_play_se(3, p->side + 35, 0, p->side + 3);
            }
            if ((row + dy) < 0) {
                dy = 0;
                row = rows;
                dx = 0;
                sound_play_se(3, p->side + 35, 0, p->side + 3);
            }
            row += dy;
            if ((row == rows) && (col >= rem))
                row--;
            s->stage = (row * 4) + col;
            if (dx || dy) {
                sound_play_se(3, p->side + 35, 0, p->side + 3);
                s->stage_variant = 0;
            }
        }
        if (pad->trigger & 0x240) {
            sound_play_se(3, p->side + 37, 0, p->side + 5);
            return 1;
        }
    }
    return 0;
}

int select_input_weapon(void)
{
    register Pick *p = g_mode_work.cur;
    register Pad *pad = p->pad;
    if (!g_system.unk_480)
        return 0;
    if (g_system.paused)
        return 0;
    {
        int d = (pad->trigger & 0x14) != 0;
        if (d) {
            if (p->weapon == (-1))
                p->weapon = 0;
            else
            {
                p->weapon += d;
                if (p->weapon > 2)
                    p->weapon = 0;
                if (p->weapon < 0)
                    p->weapon = 2;
            }
            sound_play_se(4, rand() % 3, 0, -1);
            return 1;
        }
    }
    return 0;
}

int select_input_confirm(void)
{
    Select *s = &g_mode_work;
    Pick *p = s->cur;
    Pad *pad = p->pad;
    int any = 0;

    if (g_system_paused)
        return 0;
    if (pad->trigger & 0x100) {
        p->costume = 1 - p->locked_costume;
        if (s->usable())
            p->locked_costume = 1 - p->locked_costume;
        s->moved();
        return 0;
    }
    if (pad->trigger & 0x240) {
        if (p->fighter == 0) {
            if (s->random_allowed) {
                select_pick_random_character();
                any = 1;
            }
        }
        if (pad->held & 0x100) {
            int c = p->costume;

            p->costume = 2;
            if (!s->usable())
                p->costume = c;
        }
        if (!s->usable())
            return -1;
        if (save_is_metal_mode_unlocked() && pad->held & 0x88)
            p->is_metal = 1;
        else
            p->is_metal = 0;
        sound_play_se(3, p->side + 37, 0, p->side + 5);
        if (any)
            return 2;
        return 1;
    }
    return 0;
}

int select_input_move_cursor(void)
{
    Select *s = &g_mode_work;
    Pick *p = s->cur;
    Pad *pad = p->pad;
    int dy, dx, col, row;

    if (g_system_paused)
        return 0;
    col = p->col;
    row = p->row;
    dy = ((pad->repeat & PAD_DOWN) != 0) - ((pad->repeat & PAD_UP) != 0);
    dx = ((pad->repeat & PAD_RIGHT) != 0) - ((pad->repeat & PAD_LEFT) != 0);
    if (dy && dy + p->row >= 0 && dy + p->row < g_mode_work.nrow) {
        int nr;
        float half, x;
        float n = s->ncol[row];
        float m = s->ncol[dy + row];

        x = col - n / 2.0f;
        half = m / 2.0f;

        if ((s->ncol[0] % 2 == 1 && s->ncol[1] % 2 == 0) || (s->ncol[0] % 2 == 0 && s->ncol[1] % 2 == 1)) {
            int c;

            if (m <= n)
                c = (x < 0.0f) * 0.5f - (x > 0.0f) * 0.5f + half + x;
            else
                c = (x > 0.0f) * 0.5f - (x < 0.0f) * 0.5f + half + x;
            p->col = c;
            p->row = dy + row;
            nr = p->row;
            if (c < 0)
                p->col = 0;
            if (c > s->ncol[nr] - 1)
                p->col = s->ncol[nr] - 1;
        } else {
            nr = p->row = dy + row;
            if (x <= -m / 2.0f)
                p->col = 0;
            else if (x >= half)
                p->col = s->ncol[nr] - 1;
            else
                p->col = half + x;
        }
        p->fighter = s->grid[nr][p->col];
        sound_play_se(3, p->side + 35, 0, p->side + 3);
        if (p->weapon != -1)
            p->weapon = -1;
        s->moved();
        return 1;
    } else {
        int moved = 0;

        if (dx) {
            sound_play_se(3, p->side + 35, 0, p->side + 3);
            moved = 1;
        }
        if (dx + col == -1) {
            dx = 0;
            p->col = s->ncol[row] - 1;
        }
        if (col + dx == s->ncol[row]) {
            p->col = 0;
            dx = 0;
        }
        p->col += dx;
        p->fighter = s->grid[row][p->col];
        if (moved) {
            s->moved();
            if (p->weapon != -1)
                p->weapon = -1;
        }
        return moved;
    }
}

void select_single_wait_join(void)
{
    Select *s = &g_mode_work;
    Pick *p = s->cur;
    Pick *q = s->other;
    int side = p->side;

    p->state = 4;
    p->unk_88 = 0;
    p->unk_8C = 0;
    p->stage_step = 0;
    if (g_fighters[side].control_type == 0 && g_mode_work.last_control_type[side]) {
        s->time_left = 2401;
        if (s->wait_time >= 20)
            bgm_fade_in(333);
        if (s->wait_time >= 40) {
            showcase_unlock_pad();
            bgm_play(33);
        }
        s->wait_time = 0;
        p->flags |= 5;
        p->func = select_single_choose;
        p->state = 3;
        if (q->state == 5) {
            q->func = select_single_confirmed;
            q->state = 0;
        }
        if (p->side != g_win_streak_side) {
            p->unk_98 = 0;
            sound_play_se(3, 16, 0, -1);
        } else
            p->unk_98 = 20;
        if (!select_is_pick_usable())
            p->costume = 1 - p->costume;
    }
    s->last_control_type[side] = g_fighters[side].control_type;
}

void select_single_choose(void)
{
    Select *s = &g_mode_work;
    Pick *p = s->cur;
    int t;

    p->state = 3;
    p->unk_88 = 1;
    p->unk_8C = 1;
    p->stage_step = 0;
    if (g_system_paused)
        goto no;
    if (s->time_left)
        goto no;
    t = 1;
    goto chk;
no:
    t = 0;
chk:
    if (t) {
        if (p->fighter == 0)
            select_pick_random_character();
        sound_play_se(3, p->side + 37, 0, p->side + 5);
        p->func = select_single_confirmed;
        return;
    }
    if (select_input_confirm() <= 0) {
        select_input_move_cursor();
        select_input_weapon();
    } else
        p->func = select_single_confirmed;
}

void select_single_confirmed(void)
{
    Pick *p = g_mode_work.cur;
    Pick *q = g_mode_work.other;

    p->state = 0;
    p->unk_88 = 2;
    p->unk_8C = 2;
    p->stage_step = 0;
    if (q->state == 0 || q->state == 4) {
        select_store_pick_to_fighter(p, &g_fighters[p->side]);
        if (q->state == 0) {
            GameMode *g;
            Pick *r;

            select_store_pick_to_fighter(q, &g_fighters[q->side]);
            g = &g_match;
            g_mode_work.pick[g_match.streak_side].func = select_single_done;
            r = &g_mode_work.pick[1 - g->streak_side];
            if (g_match.unk_154)
                g_mode_work.pick[1 - g_match.streak_side].func = select_single_choose_stage;
            else {
                g_mode_work.pick[1 - g_match.streak_side].func = select_single_done;
                g_mode_work.wait_time = 1;
            }
            g_mode_work.stage = 0;
            g_mode_work.unk_050 = 0;
        } else {
            p->func = select_single_done;
            g_mode_work.wait_time = 1;
            stage_pick_random_released();
        }
    }
    if (select_input_cancel())
        p->func = select_single_choose;
}

void select_single_choose_stage(void)
{
    Select *s = &g_mode_work;
    Pick *p = s->cur;

    p->state = 6;
    p->unk_88 = 2;
    p->unk_8C = 2;
    p->stage_step = 1;
    if (select_input_stage()) {
        p->func = select_single_done;
        s->wait_time = 1;
        p->stage_step = 2;
    }
}

void select_single_done(void)
{
    Pick *p = g_mode_work.cur;

    p->state = 5;
    p->unk_88 = 2;
    p->unk_8C = 2;
}

void select_versus_begin(void)
{
    Pick *p = g_mode_work.cur;

    p->unk_8C = 0;
    p->unk_88 = 1;
    p->unk_90 = 1;
    p->stage_step = 0;
    p->team_cursor = 3;
    p->team_cursor_max = 5;
    p->flags |= 4;
    p->flags |= 1;
    p->func = select_versus_choose;
}

void select_versus_choose(void)
{
    Pick *p = g_mode_work.cur;

    p->state = 3;
    p->unk_8C = 1;
    p->unk_88 = 1;
    p->unk_90 = 1;
    p->stage_step = 0;
    if (select_input_confirm() <= 0) {
        select_input_move_cursor();
        select_input_weapon();
    } else
        p->func = select_versus_decide;
}

void select_versus_decide(void)
{
    Pick *p = g_mode_work.cur;

    p->state = 2;
    p->func = select_versus_confirmed;
}

void select_versus_confirmed(void)
{
    Pick *p = g_mode_work.cur;
    Pick *q = g_mode_work.other;

    p->state = 0;
    p->unk_88 = 2;
    p->unk_8C = 2;
    p->unk_90 = 3;
    p->stage_step = 0;
    if (select_input_cancel()) {
        p->func = select_versus_choose;
        return;
    }
    if (q->state == 0) {
        select_store_pick_to_fighter(p, &g_fighters[p->side]);
        select_store_pick_to_fighter(q, &g_fighters[q->side]);
        g_mode_work.stage = 0;
        p->func = select_versus_done;
        if (g_match.unk_154)
            q->func = select_versus_choose_stage;
        else {
            q->func = select_versus_done;
            g_mode_work.wait_time = 1;
        }
        g_mode_work.unk_050 = 0;
    }
}

void select_versus_choose_stage(void)
{
    Select *s = &g_mode_work;
    Pick *p = s->cur;

    p->state = 6;
    p->unk_88 = 2;
    p->unk_8C = 2;
    p->unk_90 = 3;
    p->stage_step = 1;
    if (select_input_stage()) {
        p->func = select_versus_done;
        s->wait_time = 1;
        p->stage_step = 2;
    }
}

void select_versus_done(void)
{
    Pick *p = g_mode_work.cur;

    p->unk_88 = 2;
    p->unk_8C = 2;
    p->unk_90 = 3;
}

void select_team_wait_join(void)
{
    Select *s = &g_mode_work;
    Pick *p = s->cur;
    Pick *q = s->other;

    p->state = 4;
    p->unk_8C = 0;
    p->unk_88 = 1;
    p->unk_90 = 0;
    p->stage_step = 0;
    if (g_fighters[p->side].control_type == 0 && g_mode_work.last_control_type[p->side]) {
        p->flags |= 4;
    p->flags |= 1;
        if (p->team_cursor == 0)
            p->team_cursor = 3;
        p->team_cursor_max = 7;
        p->func = select_team_choose_size;
        p->state = 2;
        if (s->wait_time >= 20)
            bgm_fade_in(333);
        if (s->wait_time >= 40) {
            showcase_unlock_pad();
            bgm_play(33);
        }
        s->wait_time = 0;
        if (p->side != g_win_streak_side)
            sound_play_se(3, 16, 0, -1);
        if (q->state == 5) {
            q->func = NEXT;
            q->state = 0;
        }
        if (!select_is_pick_usable())
            p->costume = 1 - p->costume;
    }
}

void select_team_choose_size(void)
{
    Select *s = &g_mode_work;
    Pick *p = s->cur;
    Pick *q = s->other;

    p->state = 2;
    p->unk_8C = 0;
    p->unk_88 = 1;
    p->unk_90 = 1;
    p->stage_step = 0;
    if (select_input_team_size()) {
        p->count = 0;
        p->func = select_team_choose_members;
    }
    p->size = p->team_cursor + 1;
    if (!(q->flags & 4)) {
        q->size = p->size;
        q->team_cursor = p->size - 1;
    }
}

void select_team_choose_members(void)
{
    Pick *p = g_mode_work.cur;
    int r;
    int i;

    p->state = 3;
    p->unk_8C = 1;
    p->unk_88 = 2;
    p->unk_90 = 0;
    p->stage_step = 0;
    if (select_input_cancel()) {
        p->weapon = -1;
        if (p->count == 0) {
            p->func = select_team_choose_size;
            goto fin;
        }
        p->count--;
        p->fighters[p->count] = -1;
        p->costumes[p->count] = p->side;
        p->weapons[p->count] = -1;
        p->metal_flags[p->count] = 0;
    }
    r = select_input_confirm();
    if (r <= 0) {
        select_input_move_cursor();
        select_input_weapon();
    } else if (r == 1) {
        p->fighters[p->count] = p->fighter;
        p->costumes[p->count] = p->costume;
        p->weapons[p->count] = p->weapon;
        p->metal_flags[p->count] = p->is_metal;
        p->count++;
        p->weapon = -1;
        if (p->count == p->size)
            p->func = NEXT;
        return;
    } else if (r == 2) {
        p->random_start = p->count;
        for (i = p->count; i < p->size; i++) {
            p->fighters[p->count] = 0;
            p->costumes[p->count] = p->side;
            p->weapons[p->count] = p->side;
            p->metal_flags[p->count] = 0;
            p->count++;
        }
        p->count = p->size;
        p->fighter = 0;
        p->weapon = -1;
        p->func = NEXT;
fin:
        return;
    }
    if (select_is_team_pick_usable())
        p->pick_unusable = 0;
    else
        p->pick_unusable = 1;
}

/* @unit 8c0e2f00-8c0e4760 -round=zero -speed */
/* Character select: input, random picks, and the steps of a player (single, versus and team). */
#include "game/select.h"
#include "game/sc_ui_defs.h"

#define FIGHTER_COUNT 22
#define COSTUME_COUNT 3
#define STAGES_PER_ROW 4
#define STAGE_SLIDE_FRAMES 30
#define PICK_TIME 2401 /* frames to choose: 40 seconds */
#define JOIN_FADE_FRAMES 20 /* the music comes back */
#define JOIN_WAIT_FRAMES 40
#define BGM_FADE_FRAMES 333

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

#define NEXT ((void (*)(void)) & select_team_confirmed)

int select_nth_open_character(int wanted)
{
    int i = -1;
    int found = 0;

    while (found <= wanted) {
        i++;
        if (i >= FIGHTER_COUNT)
            i = 1;
        if (g_mode_work.open[i][0])
            found++;
    }
    return i;
}

void select_pick_random_character(void)
{
    Select *select = &g_mode_work;
    Pick *pick = select->cur;
    int again = 1;
    int choice;

    do {
        if (select->open[0][0])
            choice = rand() % (select->nfighter - 1) + 1;
        else
            choice = rand() % select->nfighter;
        choice = select_nth_open_character(choice);
        pick->fighter = choice;
        pick->costume = pick->side;
        if (select->usable())
            again = 0;
    } while (again);
}

void select_build_random_team(void)
{
    Teams *teams = &g_battle_mode_work;
    Pick *pick = g_mode_work.cur;
    int side = 1 - pick->side;
    int i;
    int j;
    int id;
    int costume;
    int weapon;
    Teams *u;

    teams->n[side] = pick->size;
    fighter_clear_character_history(&g_fighters[pick->side]);
    for (i = 0; i < pick->size; i++) {
        id = character_pick_random(&g_fighters[pick->side], 0x3000);
        fighter_push_character_history(&g_fighters[pick->side], id);
        if (g_mode_work.open[id][2] & 1)
            costume = rand() % COSTUME_COUNT;
        else
            costume = rand() % 2;
        for (j = 0; j < pick->size; j++) {
            if (id == pick->fighters[j]) {
                if (g_mode_work.open[id][2] & 1)
                    costume = (pick->costumes[j] + rand() % 2 + 1) % COSTUME_COUNT;
                else
                    costume = 1 - pick->costumes[j];
            }
        }
        if (id == SC_CHAR_EDGE_MASTER)
            weapon = 3;
        else
            weapon = costume == 2 ? rand() % 2 : costume;
        u = teams;
        u->fighter[side][i] = id;
        u->costume[side][i] = costume;
        u->weapons[side][i] = weapon;
        u->bout_opponents[side][i] = -1;
        u->bout_results[side][i] = 0;
        u->damage_dealt[side] = 0.0f;
        u->ring_outs[side] = 0;
        u->random_start[side] = 1;
    }
}

int select_is_pick_usable(void)
{
    Pick *pick = g_mode_work.cur;
    Pick *other = g_mode_work.other;

    if (!(other->flags & 4) || other->fighter != pick->fighter || other->costume != pick->costume) {
        if (g_mode_work.open[pick->fighter][pick->costume])
            return 1;
    }
    return 0;
}

int select_is_team_pick_usable(void)
{
    Pick *pick = g_mode_work.cur;
    Pick *other = g_mode_work.other;
    int i;

    for (i = 0; i < other->count; i++) {
        if (pick->fighter == other->fighters[i] && pick->costume == other->costumes[i])
            return 0;
    }
    for (i = 0; i < pick->count; i++) {
        if (pick->fighter == pick->fighters[i])
            return 0;
    }
    if (g_mode_work.open[pick->fighter][pick->costume])
        return 1;
    return 0;
}

void select_apply_costume(void)
{
    Select *select = &g_mode_work;
    Pick *pick = select->cur;
    Pick *other = select->other;

    if (!(other->flags & 4) || other->fighter != pick->fighter ||
        other->costume != pick->locked_costume)
        pick->costume = pick->locked_costume;
    else
        pick->costume = 1 - other->costume;
}

void select_apply_team_costume(void)
{
    int found = 0;
    Pick *pick = g_mode_work.cur;
    Pick *other = g_mode_work.other;
    int i;

    for (i = 0; i < other->count; i++) {
        if (pick->fighter == other->fighters[i] && pick->locked_costume == other->costumes[i]) {
            found = 1;
            i = 10;
        }
    }
    if (!found)
        pick->costume = pick->locked_costume;
    else
        pick->costume = 1 - pick->locked_costume;
}

void select_store_pick_to_fighter(Pick *pick, Fighter *fighter)
{
    fighter->character = pick->fighter;
    fighter->costume = pick->costume;
    fighter->selected_character = pick->fighter;
    fighter->weapon_variant = select_resolve_weapon(pick->fighter, pick->costume, pick->weapon);
    if (pick->is_metal == 1)
        fighter->costume |= 0x80000000;
}

int select_resolve_weapon(int fighter, int costume, int weapon)
{
    if (weapon == -1) {
        if (fighter != SC_CHAR_EDGE_MASTER)
            return costume & 1;
        return 3;
    }
    if (weapon == 2)
        return 3;
    return weapon;
}

int select_input_team_size(void)
{
    Pick *pick = g_mode_work.cur;
    Pad *pad = pick->pad;

    if (g_system_paused)
        return 0;
    {
        if (pad->trigger & SC_PAD_DECIDE) {
            sound_play_se(SC_SE_BANK_MENU, pick->side + SC_SE_DECIDE_1P, 0,
                          pick->side + SC_SE_VOICE_DECIDE_1P);
            return 1;
        }
        {
            int direction =
                ((pad->repeat & SC_PAD_RIGHT) != 0) - ((pad->repeat & SC_PAD_LEFT) != 0);

            pick->team_cursor += direction;
            if (pick->team_cursor < 0)
                pick->team_cursor = 0;
            else if (pick->team_cursor > pick->team_cursor_max)
                pick->team_cursor = pick->team_cursor_max;
            else if (direction)
                sound_play_se(SC_SE_BANK_MENU, pick->side + SC_SE_CURSOR_1P, 0,
                              pick->side + SC_SE_VOICE_CURSOR_1P);
        }
    }
    return 0;
}

int select_input_cancel(void)
{
    Pad *pad = g_mode_work.cur->pad;

    if (g_system_paused)
        return 0;
    if (pad->trigger & SC_PAD_CANCEL) {
        sound_play_se(SC_SE_BANK_MENU, SC_SE_CANCEL, 0, SC_SE_VOICE_ANY);
        return 1;
    }
    return 0;
}

/* The player moves the cursor over the stages, four to a row, wrapping round at every edge. Y changes to the other
 * version of a stage if that is unlocked. Returns 1 when A or X confirms the choice. */
int select_input_stage(void)
{
    Select *select = &g_mode_work;
    Pick *pick = select->cur;
    Pad *pad = pick->pad;
    int dx;
    int dy;
    int unused;
    int index, column, row;

    if (g_system_paused)
        return 0;
    if (select->stage_slide_frame < STAGE_SLIDE_FRAMES)
        return 0;
    {
        column = (index = select->stage) % STAGES_PER_ROW;
        row = select->stage / STAGES_PER_ROW;
        dx = ((pad->repeat & SC_PAD_RIGHT) != 0) - ((pad->repeat & SC_PAD_LEFT) != 0);
        dy = ((pad->repeat & SC_PAD_DOWN) != 0) - ((pad->repeat & SC_PAD_UP) != 0);
        if (pad->trigger & SC_PAD_Y) {
            if (stage_is_unlocked(
                    stage_get_variant_id(select->stage_list[index], 1 - select->stage_variant)))
                select->stage_variant = 1 - select->stage_variant;
        }
        if (dx || dy) {
            int rows = select->nstage / STAGES_PER_ROW;
            int last_row_count = select->nstage - (rows * STAGES_PER_ROW);
            int max;
            if (row == rows)
                max = last_row_count - 1;
            else
                max = 3;
            if ((column + dx) < 0) {
                dx = 0;
                column = max;
                dy = 0;
                sound_play_se(SC_SE_BANK_MENU, pick->side + SC_SE_CURSOR_1P, 0,
                              pick->side + SC_SE_VOICE_CURSOR_1P);
            }
            if ((column + dx) > max) {
                dx = 0;
                dy = 0;
                column = 0;
                sound_play_se(SC_SE_BANK_MENU, pick->side + SC_SE_CURSOR_1P, 0,
                              pick->side + SC_SE_VOICE_CURSOR_1P);
            }
            column += dx;
            if (((row + dy) > rows) || (((row + dy) == rows) && (column > (last_row_count - 1)))) {
                row = 0;
                dy = 0;
                dx = 0;
                sound_play_se(SC_SE_BANK_MENU, pick->side + SC_SE_CURSOR_1P, 0,
                              pick->side + SC_SE_VOICE_CURSOR_1P);
            }
            if ((row + dy) < 0) {
                dy = 0;
                row = rows;
                dx = 0;
                sound_play_se(SC_SE_BANK_MENU, pick->side + SC_SE_CURSOR_1P, 0,
                              pick->side + SC_SE_VOICE_CURSOR_1P);
            }
            row += dy;
            if ((row == rows) && (column >= last_row_count))
                row--;
            select->stage = (row * STAGES_PER_ROW) + column;
            if (dx || dy) {
                sound_play_se(SC_SE_BANK_MENU, pick->side + SC_SE_CURSOR_1P, 0,
                              pick->side + SC_SE_VOICE_CURSOR_1P);
                select->stage_variant = 0;
            }
        }
        if (pad->trigger & SC_PAD_DECIDE) {
            sound_play_se(SC_SE_BANK_MENU, pick->side + SC_SE_DECIDE_1P, 0,
                          pick->side + SC_SE_VOICE_DECIDE_1P);
            return 1;
        }
    }
    return 0;
}

int select_input_weapon(void)
{
    register Pick *pick = g_mode_work.cur;
    register Pad *pad = pick->pad;
    if (!g_system.unk_480)
        return 0;
    if (g_system.paused)
        return 0;
    {
        int direction = (pad->trigger & SC_PAD_PAGE_LEFT) != 0;
        if (direction) {
            if (pick->weapon == (-1))
                pick->weapon = 0;
            else {
                pick->weapon += direction;
                if (pick->weapon > 2)
                    pick->weapon = 0;
                if (pick->weapon < 0)
                    pick->weapon = 2;
            }
            sound_play_se(SC_SE_BANK_WEAPON, rand() % 3, 0, SC_SE_VOICE_ANY);
            return 1;
        }
    }
    return 0;
}

int select_input_confirm(void)
{
    Select *select = &g_mode_work;
    Pick *pick = select->cur;
    Pad *pad = pick->pad;
    int any = 0;

    if (g_system_paused)
        return 0;
    if (pad->trigger & SC_PAD_Y) {
        pick->costume = 1 - pick->locked_costume;
        if (select->usable())
            pick->locked_costume = 1 - pick->locked_costume;
        select->moved();
        return 0;
    }
    if (pad->trigger & SC_PAD_DECIDE) {
        if (pick->fighter == 0) {
            if (select->random_allowed) {
                select_pick_random_character();
                any = 1;
            }
        }
        if (pad->held & SC_PAD_Y) {
            int costume = pick->costume;

            pick->costume = SC_COSTUME_EXTRA;
            if (!select->usable())
                pick->costume = costume;
        }
        if (!select->usable())
            return -1;
        if (save_is_metal_mode_unlocked() && pad->held & SC_PAD_PAGE_RIGHT)
            pick->is_metal = 1;
        else
            pick->is_metal = 0;
        sound_play_se(SC_SE_BANK_MENU, pick->side + SC_SE_DECIDE_1P, 0,
                      pick->side + SC_SE_VOICE_DECIDE_1P);
        if (any)
            return 2;
        return 1;
    }
    return 0;
}

/* The player moves the cursor over the character grid. Returns 1 if it moved.
 *
 * Left and right wrap round within the row. Up and down go to the nearest column of the other row; as the rows are
 * centred, that needs half a column of correction when one has an odd length and the other an even one. */
int select_input_move_cursor(void)
{
    Select *select = &g_mode_work;
    Pick *pick = select->cur;
    Pad *pad = pick->pad;
    int dy, dx, column, row;

    if (g_system_paused)
        return 0;
    column = pick->col;
    row = pick->row;
    dy = ((pad->repeat & SC_PAD_UP) != 0) - ((pad->repeat & SC_PAD_DOWN) != 0);
    dx = ((pad->repeat & SC_PAD_RIGHT) != 0) - ((pad->repeat & SC_PAD_LEFT) != 0);
    /* Up or down. */
    if (dy && dy + pick->row >= 0 && dy + pick->row < g_mode_work.nrow) {
        int new_row;
        float half, from_center;
        float old_length = select->ncol[row];
        float new_length = select->ncol[dy + row];

        from_center = column - old_length / 2.0f;
        half = new_length / 2.0f;

        if ((select->ncol[0] % 2 == 1 && select->ncol[1] % 2 == 0) ||
            (select->ncol[0] % 2 == 0 && select->ncol[1] % 2 == 1)) {
            int new_col;

            if (new_length <= old_length)
                new_col =
                    (from_center < 0.0f) * 0.5f - (from_center > 0.0f) * 0.5f + half + from_center;
            else
                new_col =
                    (from_center > 0.0f) * 0.5f - (from_center < 0.0f) * 0.5f + half + from_center;
            pick->col = new_col;
            pick->row = dy + row;
            new_row = pick->row;
            if (new_col < 0)
                pick->col = 0;
            if (new_col > select->ncol[new_row] - 1)
                pick->col = select->ncol[new_row] - 1;
        } else {
            new_row = pick->row = dy + row;
            if (from_center <= -new_length / 2.0f)
                pick->col = 0;
            else if (from_center >= half)
                pick->col = select->ncol[new_row] - 1;
            else
                pick->col = half + from_center;
        }
        pick->fighter = select->grid[new_row][pick->col];
        sound_play_se(SC_SE_BANK_MENU, pick->side + SC_SE_CURSOR_1P, 0,
                      pick->side + SC_SE_VOICE_CURSOR_1P);
        if (pick->weapon != -1)
            pick->weapon = -1;
        select->moved();
        return 1;
    } else {
        /* Left or right. */
        int moved = 0;

        if (dx) {
            sound_play_se(SC_SE_BANK_MENU, pick->side + SC_SE_CURSOR_1P, 0,
                          pick->side + SC_SE_VOICE_CURSOR_1P);
            moved = 1;
        }
        if (dx + column == -1) {
            dx = 0;
            pick->col = select->ncol[row] - 1;
        }
        if (column + dx == select->ncol[row]) {
            pick->col = 0;
            dx = 0;
        }
        pick->col += dx;
        pick->fighter = select->grid[row][pick->col];
        if (moved) {
            select->moved();
            if (pick->weapon != -1)
                pick->weapon = -1;
        }
        return moved;
    }
}

void select_single_wait_join(void)
{
    Select *select = &g_mode_work;
    Pick *pick = select->cur;
    Pick *other = select->other;
    int side = pick->side;

    pick->state = 4;
    pick->unk_88 = 0;
    pick->unk_8C = 0;
    pick->stage_step = 0;
    if (g_fighters[side].control_type == SC_CONTROL_HUMAN && g_mode_work.last_control_type[side]) {
        select->time_left = PICK_TIME;
        if (select->wait_time >= JOIN_FADE_FRAMES)
            bgm_fade_in(BGM_FADE_FRAMES);
        if (select->wait_time >= JOIN_WAIT_FRAMES) {
            showcase_unlock_pad();
            bgm_play(SC_BGM_SELECT);
        }
        select->wait_time = 0;
        pick->flags |= 5;
        pick->func = select_single_choose;
        pick->state = 3;
        if (other->state == 5) {
            other->func = select_single_confirmed;
            other->state = 0;
        }
        if (pick->side != g_win_streak_side) {
            pick->unk_98 = 0;
            sound_play_se(SC_SE_BANK_MENU, SC_SE_ENTER, 0, SC_SE_VOICE_ANY);
        } else
            pick->unk_98 = 20;
        if (!select_is_pick_usable())
            pick->costume = 1 - pick->costume;
    }
    select->last_control_type[side] = g_fighters[side].control_type;
}

void select_single_choose(void)
{
    Select *select = &g_mode_work;
    Pick *pick = select->cur;
    int done;

    pick->state = 3;
    pick->unk_88 = 1;
    pick->unk_8C = 1;
    pick->stage_step = 0;
    if (g_system_paused)
        goto no;
    if (select->time_left)
        goto no;
    done = 1;
    goto chk;
no:
    done = 0;
chk:
    if (done) {
        if (pick->fighter == 0)
            select_pick_random_character();
        sound_play_se(SC_SE_BANK_MENU, pick->side + SC_SE_DECIDE_1P, 0,
                      pick->side + SC_SE_VOICE_DECIDE_1P);
        pick->func = select_single_confirmed;
        return;
    }
    if (select_input_confirm() <= 0) {
        select_input_move_cursor();
        select_input_weapon();
    } else
        pick->func = select_single_confirmed;
}

void select_single_confirmed(void)
{
    Pick *pick = g_mode_work.cur;
    Pick *other = g_mode_work.other;

    pick->state = 0;
    pick->unk_88 = 2;
    pick->unk_8C = 2;
    pick->stage_step = 0;
    if (other->state == 0 || other->state == 4) {
        select_store_pick_to_fighter(pick, &g_fighters[pick->side]);
        if (other->state == 0) {
            GameMode *game_mode;
            Pick *winner;

            select_store_pick_to_fighter(other, &g_fighters[other->side]);
            game_mode = &g_match;
            g_mode_work.pick[g_match.streak_side].func = select_single_done;
            winner = &g_mode_work.pick[1 - game_mode->streak_side];
            if (g_match.unk_154)
                g_mode_work.pick[1 - g_match.streak_side].func = select_single_choose_stage;
            else {
                g_mode_work.pick[1 - g_match.streak_side].func = select_single_done;
                g_mode_work.wait_time = 1;
            }
            g_mode_work.stage = 0;
            g_mode_work.unk_050 = 0;
        } else {
            pick->func = select_single_done;
            g_mode_work.wait_time = 1;
            stage_pick_random_released();
        }
    }
    if (select_input_cancel())
        pick->func = select_single_choose;
}

void select_single_choose_stage(void)
{
    Select *select = &g_mode_work;
    Pick *pick = select->cur;

    pick->state = 6;
    pick->unk_88 = 2;
    pick->unk_8C = 2;
    pick->stage_step = 1;
    if (select_input_stage()) {
        pick->func = select_single_done;
        select->wait_time = 1;
        pick->stage_step = 2;
    }
}

void select_single_done(void)
{
    Pick *pick = g_mode_work.cur;

    pick->state = 5;
    pick->unk_88 = 2;
    pick->unk_8C = 2;
}

void select_versus_begin(void)
{
    Pick *pick = g_mode_work.cur;

    pick->unk_8C = 0;
    pick->unk_88 = 1;
    pick->unk_90 = 1;
    pick->stage_step = 0;
    pick->team_cursor = 3;
    pick->team_cursor_max = 5;
    pick->flags |= 4;
    pick->flags |= 1;
    pick->func = select_versus_choose;
}

void select_versus_choose(void)
{
    Pick *pick = g_mode_work.cur;

    pick->state = 3;
    pick->unk_8C = 1;
    pick->unk_88 = 1;
    pick->unk_90 = 1;
    pick->stage_step = 0;
    if (select_input_confirm() <= 0) {
        select_input_move_cursor();
        select_input_weapon();
    } else
        pick->func = select_versus_decide;
}

void select_versus_decide(void)
{
    Pick *pick = g_mode_work.cur;

    pick->state = 2;
    pick->func = select_versus_confirmed;
}

void select_versus_confirmed(void)
{
    Pick *pick = g_mode_work.cur;
    Pick *other = g_mode_work.other;

    pick->state = 0;
    pick->unk_88 = 2;
    pick->unk_8C = 2;
    pick->unk_90 = 3;
    pick->stage_step = 0;
    if (select_input_cancel()) {
        pick->func = select_versus_choose;
        return;
    }
    if (other->state == 0) {
        select_store_pick_to_fighter(pick, &g_fighters[pick->side]);
        select_store_pick_to_fighter(other, &g_fighters[other->side]);
        g_mode_work.stage = 0;
        pick->func = select_versus_done;
        if (g_match.unk_154)
            other->func = select_versus_choose_stage;
        else {
            other->func = select_versus_done;
            g_mode_work.wait_time = 1;
        }
        g_mode_work.unk_050 = 0;
    }
}

void select_versus_choose_stage(void)
{
    Select *select = &g_mode_work;
    Pick *pick = select->cur;

    pick->state = 6;
    pick->unk_88 = 2;
    pick->unk_8C = 2;
    pick->unk_90 = 3;
    pick->stage_step = 1;
    if (select_input_stage()) {
        pick->func = select_versus_done;
        select->wait_time = 1;
        pick->stage_step = 2;
    }
}

void select_versus_done(void)
{
    Pick *pick = g_mode_work.cur;

    pick->unk_88 = 2;
    pick->unk_8C = 2;
    pick->unk_90 = 3;
}

void select_team_wait_join(void)
{
    Select *select = &g_mode_work;
    Pick *pick = select->cur;
    Pick *other = select->other;

    pick->state = 4;
    pick->unk_8C = 0;
    pick->unk_88 = 1;
    pick->unk_90 = 0;
    pick->stage_step = 0;
    if (g_fighters[pick->side].control_type == SC_CONTROL_HUMAN &&
        g_mode_work.last_control_type[pick->side]) {
        pick->flags |= 4;
        pick->flags |= 1;
        if (pick->team_cursor == 0)
            pick->team_cursor = 3;
        pick->team_cursor_max = 7;
        pick->func = select_team_choose_size;
        pick->state = 2;
        if (select->wait_time >= JOIN_FADE_FRAMES)
            bgm_fade_in(BGM_FADE_FRAMES);
        if (select->wait_time >= JOIN_WAIT_FRAMES) {
            showcase_unlock_pad();
            bgm_play(SC_BGM_SELECT);
        }
        select->wait_time = 0;
        if (pick->side != g_win_streak_side)
            sound_play_se(SC_SE_BANK_MENU, SC_SE_ENTER, 0, SC_SE_VOICE_ANY);
        if (other->state == 5) {
            other->func = NEXT;
            other->state = 0;
        }
        if (!select_is_pick_usable())
            pick->costume = 1 - pick->costume;
    }
}

void select_team_choose_size(void)
{
    Select *select = &g_mode_work;
    Pick *pick = select->cur;
    Pick *other = select->other;

    pick->state = 2;
    pick->unk_8C = 0;
    pick->unk_88 = 1;
    pick->unk_90 = 1;
    pick->stage_step = 0;
    if (select_input_team_size()) {
        pick->count = 0;
        pick->func = select_team_choose_members;
    }
    pick->size = pick->team_cursor + 1;
    if (!(other->flags & 4)) {
        other->size = pick->size;
        other->team_cursor = pick->size - 1;
    }
}

void select_team_choose_members(void)
{
    Pick *pick = g_mode_work.cur;
    int result;
    int i;

    pick->state = 3;
    pick->unk_8C = 1;
    pick->unk_88 = 2;
    pick->unk_90 = 0;
    pick->stage_step = 0;
    if (select_input_cancel()) {
        pick->weapon = -1;
        if (pick->count == 0) {
            pick->func = select_team_choose_size;
            goto fin;
        }
        pick->count--;
        pick->fighters[pick->count] = -1;
        pick->costumes[pick->count] = pick->side;
        pick->weapons[pick->count] = -1;
        pick->metal_flags[pick->count] = 0;
    }
    result = select_input_confirm();
    if (result <= 0) {
        select_input_move_cursor();
        select_input_weapon();
    } else if (result == 1) {
        pick->fighters[pick->count] = pick->fighter;
        pick->costumes[pick->count] = pick->costume;
        pick->weapons[pick->count] = pick->weapon;
        pick->metal_flags[pick->count] = pick->is_metal;
        pick->count++;
        pick->weapon = -1;
        if (pick->count == pick->size)
            pick->func = NEXT;
        return;
    } else if (result == 2) {
        pick->random_start = pick->count;
        for (i = pick->count; i < pick->size; i++) {
            pick->fighters[pick->count] = 0;
            pick->costumes[pick->count] = pick->side;
            pick->weapons[pick->count] = pick->side;
            pick->metal_flags[pick->count] = 0;
            pick->count++;
        }
        pick->count = pick->size;
        pick->fighter = 0;
        pick->weapon = -1;
        pick->func = NEXT;
    fin:
        return;
    }
    if (select_is_team_pick_usable())
        pick->pick_unusable = 0;
    else
        pick->pick_unusable = 1;
}

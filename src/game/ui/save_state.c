/* @unit 8c035b20-8c036ac0 -round=zero -speed */
/* The scene that reads and writes the save file: the fade in, the opening of the screen and its state machine. */
typedef struct {
    char pad_0000[0xB4];
    int time;
    char pad_00B8[0xD8 - 0xB8];
    int blink;
    char pad_00DC[0x114 - 0xDC];
    int tick;
    char pad_0118[0x1EC - 0x118];
    int result;
    int autosave_on;
    int file;
    int found;
    int net;
    int state;
    int timer;
    int retry;
    int busy;
    int wait;
    int settings_changed;
    int play_points;
    char pad_021C[0x2F4 - 0x21C];
    float brightness;
    char pad_02F8[0x318 - 0x2F8];
    int fade_kind;
    float fade_level;
} System;
typedef struct {
    char pad_000000[0x78C000];
    int file[4];
} Work;
typedef struct {
    char name[26];
    char end;
} Text;
typedef struct {
    char pad_0000[0x118];
    int wind_setup;
} StageInfo;
typedef struct {
    unsigned short a;
    unsigned short b;
} Flags;

typedef struct Fight Fight;
typedef struct {
    char pad_0000[0x5C30];
    int kind;
    char pad_5C34[4];
    int part;
} Player;
struct Fight {
    int *slot[25];
    int rule;
    char pad_0068[0xD0 - 0x68];
    int side;
    Player *player;
    char pad_00D8[4];
    int item;
    char pad_00E0[0x324 - 0xE0];
    int outcome;
};
typedef struct {
    char pad_0000[0x128];
    int flags;
} Request;

extern System g_system;
extern Fight g_match;
extern Request g_scratch_work;
extern struct {
    int move;
} g_mode_work;
extern int g_system_save_reason;
extern Flags g_system_pad_merged[];
extern int g_stage_light_sets[];
extern StageInfo *g_current_stage;
extern struct {
    Work *work;
} g_work_ram;
extern struct {
    int size;
    int unk_04;
} g_autoload_size;
extern Text g_save_prompt_text;
extern int g_save_screen_shows_points, g_gallery_points, g_save_screen_fades;
extern int g_vmu_lcd_blank_image[];
extern char *g_save_messages[];
extern char *g_vmu_slot_names[];
extern char g_save_message_text[], k_fmt_save_press_start_button[], k_fmt_points_earned[], k_str_points_earned_blank[], k_fmt_save_screen_text_setup[];

extern int strcat(char *a, char *b);
extern char *strcpy(char *a, char *b);
extern int sprintf(char *text, char *fmt, ...);
extern void stage_update(void);
extern void stage_light_update(int *set);
extern void stage_update_wind(int n);
extern void hud_draw_game_over(void);
extern int sound_play_announcer(int id);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern float text_get_centered_x(float x, char *fmt, ...);
extern void text_printf(char *fmt, ...);
extern void caption_set(char *text, int n, int color, float scale);
extern void caption_set_color(int n, int color);
extern void caption_show_at(float x, float y, int n);
extern void menu_init_checker_background(int a, int b, int c, unsigned int color);
extern void fade_start(int kind, int time);
extern int save_find_target_unit(int n);
extern int vmu_check_file_exists(int file, int n);
extern int save_autosave_write(int *file, int *result);
extern int save_autoload_begin(int *file, int *result);
extern int save_autoload_finish(int *file);
extern void vmu_lcd_draw_frame(int port, int n, int *icon, int unk_r7);
extern void display_adjust_install(void);
extern void scroll_draw(void);
extern void menu_draw_green_background(void);
extern void input_set_soft_reset_enabled(int n);
extern int unlock_get_reward(int item);
extern void save_add_arcade_clear(int kind);
extern int save_count_cleared_characters(void);
extern void save_unlock_stage(int n);
extern void save_unlock_inferno(void);
extern int save_is_inferno_unlocked(void);
extern void ranking_add_character(int n);
extern void unlock_notice_init(int kind, int n, Work *work, int *slot);

/* centres line n of the message table at height y */
#define DRAW(n, y) { char *s = save_get_message(n); caption_show_at(text_get_centered_x(320.0f, s), y, n); }

int mode_gameover_run(void)
{
    System *sys;

    stage_update();
    stage_light_update(g_stage_light_sets);
    stage_update_wind(g_current_stage->wind_setup);
    sys = &g_system;
    if (sys->time > 120)
        sys->brightness *= 0.982f;
    hud_draw_game_over();
    if (sys->time == 0)
        sound_play_announcer(29);
    if (sys->time >= 300)
        return 1;
    return 0;
}

int save_prompt_start_button(void)
{
    if (g_system.blink)
        text_printf_centered(320.0f, 360.0f, k_fmt_save_press_start_button);
    if (g_system_pad_merged[0].b & 0x8000)
        return 1;
    return 0;
}

char **save_get_message_table(void)
{
    return g_save_messages;
}

char *save_get_message(int line)
{
    char **a, **b;

    b = a = save_get_message_table();
    return a[line];
}

void save_screen_open(int kind, int fade)
{
    char **line = g_save_messages;
    int i;
    if (0) g_save_screen_shows_points = 1; /* SHC regalloc barrier */
    if (g_system.play_points > 0) {
        g_save_screen_shows_points = 1;
        sprintf(g_save_message_text, k_fmt_points_earned, g_system.play_points);
        g_gallery_points += g_system.play_points;
        g_system.play_points = 0;
    } else {
        g_save_screen_shows_points = 0;
        sprintf(g_save_message_text, k_str_points_earned_blank);
    }
    if (0) g_system.play_points = kind; /* SHC regalloc barrier */
    if (0) { line++; line++; line++; }
    if (0) line++;
    for (i = 0; i < 24; i++) caption_set(*line++, i, 0xffe8e8e8, 1.2f);
    g_save_screen_fades = fade;
    g_system.timer = 0;
    if (kind == 2) g_system.net = 1;
    else g_system.net = 0;
    if (0) fade = g_gallery_points; /* SHC regalloc barrier */
    if (kind != 12) g_system.state = 0;
    else g_system.state = kind;
    if (fade) {
        menu_init_checker_background(0, 0, 26, 0x80909090);
        if (0) g_gallery_points = 0; /* SHC regalloc barrier */
        fade_start(5, 30);
    }
    g_system.result = 1;
}

int save_screen_update(void)
{
    System *sys = &g_system;
    int old;
    int n;
    int net;
    int file;
    int first, shown, failed, loaded;

    old = sys->state;
    n = save_find_target_unit(0);
    net = sys->net;
    text_printf(k_fmt_save_screen_text_setup);
    switch (sys->state) {
    case 6: case 2: case 9: case 4: case 12: case 7: case 3: case 8: case 10:
        break;
    default:
        if (0) ; /* SHC regalloc barrier */
        if (sys->file != save_find_target_unit(0)) {
            sys->file = n;
            sys->state = 0;
            sys->timer = 0;
            sys->retry = 0;
        }
        break;
    }
    if (g_save_screen_shows_points && g_system_save_reason != 12) {
        int color;

        if (sys->tick & 2)
            color = 0xFF00E8E8;
        else
            color = 0xFFE8E800;
        caption_set_color(23, color);
        DRAW(23, 300.0f);
    }
    first = 20;
    shown = 30;
    loaded = 60;
    failed = 60;
    switch (file = sys->file, sys->state) {
    case 12:
        if (--sys->wait < 0)
            sys->state = 0;
        break;
    case 0:
        if (sys->retry) {
            n = 0;
        } else {
            DRAW(0, 140.0f);
            n = first;
        }
        if (sys->timer >= n) {
            sys->file = save_find_target_unit(0);
            if (sys->file >= 0) {
                Text *text;

                strcpy((text = &g_save_prompt_text)->name, save_get_message(24));
                text->end = 0;
                strcat(text->name, g_vmu_slot_names[sys->file]);
                strcat(text->name, save_get_message(25));
                caption_set(text->name, 24, 0xFFE8E800, 1.2f);
                if (net) {
                    if (vmu_check_file_exists(sys->file, 0) == 0) {
                        sys->state = 2;
                        sys->found = 1;
                    } else {
                        sys->state = 5;
                        sys->found = 0;
                    }
                } else {
                    sys->state = 6;
                }
            } else {
                sys->found = 0;
                if (net)
                    sys->state = 1;
                else if (sys->retry == 0)
                    sys->state = 1;
                else
                    sys->state = 8;
            }
        }
        break;
    case 1:
        switch (file) {
        case -1:
            DRAW(1, 50.0f);
            break;
        case -2:
            DRAW(2, 50.0f);
            break;
        }
        DRAW(4, 140.0f);
        DRAW(5, 175.0f);
        DRAW(6, 230.0f);
        DRAW(7, 265.0f);
        if (save_prompt_start_button()) {
            sys->retry = 1;
            sys->state = 10;
        }
        break;
    case 5:
        DRAW(4, 140.0f);
        DRAW(5, 175.0f);
        DRAW(12, 230.0f);
        DRAW(13, 265.0f);
        DRAW(24, 395.0f);
        if (save_prompt_start_button())
            sys->state = 6;
        break;
    case 6:
        if (net) {
            DRAW(21, 140.0f);
        } else {
            DRAW(14, 140.0f);
        }
        DRAW(24, 395.0f);
        DRAW(20, 175.0f);
        switch (sys->timer) {
        case 0:
            sys->result = 2;
            sys->settings_changed = 0;
            save_autosave_write(g_work_ram.work->file, &sys->result);
            break;
        default:
            switch (sys->result) {
            case 0:
            case 1:
            case 2:
                break;
            case 3:
                sys->state = 7;
                sys->result = 1;
                if (!(sys->file & 1))
                    vmu_lcd_draw_frame(sys->file / 2, 0, g_vmu_lcd_blank_image, 0);
                break;
            default:
                sys->state = 9;
                sys->result = 1;
                if (!(sys->file & 1))
                    vmu_lcd_draw_frame(sys->file / 2, 0, g_vmu_lcd_blank_image, 0);
                break;
            }
        }
        break;
    case 7:
        sys->retry = 1;
        DRAW(15, 140.0f);
        if (sys->timer > shown)
            sys->state = 10;
        break;
    case 8:
        switch (file) {
        case -1:
            DRAW(1, 50.0f);
            break;
        case -2:
            DRAW(2, 50.0f);
            break;
        }
        DRAW(16, 140.0f);
        DRAW(17, 175.0f);
        if (sys->timer > failed)
            sys->state = 10;
        break;
    case 2:
        DRAW(8, 140.0f);
        DRAW(20, 175.0f);
        DRAW(24, 395.0f);
        switch (sys->timer) {
        case 0:
            sys->result = 2;
            sys->settings_changed = 0;
            save_autoload_begin(g_work_ram.work->file, &sys->result);
            break;
        default:
            switch (sys->result) {
            case 2:
                break;
            case 3:
                if ((g_autoload_size.size = save_autoload_finish(g_work_ram.work->file)) < 0) {
                    g_autoload_size.size = 0;
                    sys->state = 4;
                } else {
                    sys->state = 3;
                }
                sys->result = 1;
                if (!(sys->file & 1))
                    vmu_lcd_draw_frame(sys->file / 2, 0, g_vmu_lcd_blank_image, 0);
                break;
            default:
                sys->state = 4;
                sys->result = 1;
                if (!(sys->file & 1))
                    vmu_lcd_draw_frame(sys->file / 2, 0, g_vmu_lcd_blank_image, 0);
                break;
            }
        }
        break;
    case 3:
        sys->retry = 1;
        DRAW(9, 140.0f);
        if (sys->timer > loaded) {
            display_adjust_install();
            sys->state = 10;
        }
        break;
    case 4:
        DRAW(10, 140.0f);
        DRAW(22, 175.0f);
        DRAW(11, 230.0f);
        if (save_prompt_start_button())
            sys->state = 0;
        break;
    case 9:
        DRAW(18, 140.0f);
        DRAW(22, 175.0f);
        DRAW(19, 230.0f);
        if (save_prompt_start_button())
            sys->state = 0;
        break;
    case 10:
        switch (sys->timer) {
        case 0:
            if (sys->busy) {
                sys->timer--;
                break;
            }
            if (g_save_screen_fades) {
                fade_start(6, 30);
                break;
            }
            if (0) g_autoload_size.size = 0; /* SHC regalloc barrier */
            sys->state = 11;
            sys->result = 0;
            return 1;
        default:
            if (sys->fade_kind == 6 && sys->fade_level == 1.0f) {
                sys->state = 11;
                sys->result = 0;
                display_adjust_install();
                return 1;
            }
        }
        break;
    case 11:
        return 1;
    }
    sys->timer++;
    if (sys->state != old)
        sys->timer = 0;
    if (g_save_screen_fades) {
        scroll_draw();
        menu_draw_green_background();
    }
    return 0;
}

void save_autoload_start(void)
{
    save_screen_open(2, 1);
}

int save_autoload_run(void)
{
    return save_screen_update();
}

void save_autosave_start(void)
{
    save_screen_open(0, 1);
}

int save_autosave_run(void)
{
    return save_screen_update();
}

void save_release_start(void)
{
    Request *request = &g_scratch_work;
    int kind;

    if (request->flags) {
        g_match.side = 2;
        if (request->flags & 1) {
            request->flags &= ~1;
            g_mode_work.move = 19;
            goto done;
        }
        if (request->flags & 2) {
            request->flags &= ~2;
            g_mode_work.move = 0x4005;
            goto done;
        }
    }
    if (g_match.rule == 1 && g_match.outcome == 4) {
        Player *player = g_match.player;
        int old, item;

        kind = -1;
        save_add_arcade_clear(player->kind);
        old = unlock_get_reward(g_match.item);
        item = unlock_get_reward(save_count_cleared_characters());
        if (old != item) {
            kind = item;
        } else if (old == 16 && player->kind == 13 && player->part == 2 && !save_is_inferno_unlocked()) {
            kind = 19;
            save_unlock_inferno();
        }
        g_mode_work.move = kind;
    } else {
        g_mode_work.move = -1;
    }
done:
    input_set_soft_reset_enabled(0);
    save_screen_open(12, 1);
    if (g_mode_work.move != -1) {
        int n = g_mode_work.move;

        if (n & 0x8000) {
            kind = 1;
            save_unlock_stage(n & 0xFFF);
        } else if (n & 0x4000) {
            kind = 5;
        } else {
            kind = 0;
            ranking_add_character(n);
        }
        unlock_notice_init(kind, g_mode_work.move & 0xFFF, g_work_ram.work, g_match.slot[g_match.side]);
        g_system.wait = 60;
    } else {
        g_system.wait = 0;
    }
}

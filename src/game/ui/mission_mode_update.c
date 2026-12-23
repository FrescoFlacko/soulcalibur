/* @unit 8c05caa0-8c05e9a0 @fill NOP:00 -round=zero -speed */
typedef struct
{
  int title;
  int count;
  int items;
  float x;
  float y;
  float w;
  float h;
  int opened;
  int draw;
  int centered;
  unsigned color;
  int unk_2C;
  int flags;
  int hidden;
} Panel;
typedef struct
{
  int win;
  int state;
  int unk_08;
  Panel panel;
} Dialog;
typedef struct
{
  char unk_000[0x54];
  Dialog dialog;
  char unk_098[0x124 - 0x98];
  char *line[256];
  int lines;
  char unk_528[0x544 - 0x528];
  int task;
} Work;
typedef struct
{
  char pad_000000[0x2C8000];
  char work[1];
} Net;
typedef struct
{
  int state;
  int timer;
  char unk_08[0xC];
  int unk_14;
} Menu;
typedef struct
{
  unsigned short held;
  unsigned short pressed;
} Pad;
typedef struct
{
  char unk_00[18];
  short wait;
} Task;
typedef struct
{
  char unk_00[4];
  signed char glyph[4];
} Glyphs;
extern Net *g_work_ram;
extern Menu g_mode_work;
extern int g_system_language;
extern int g_system_tick;
extern int g_task_current;
extern int g_mission_farewell_shown;
typedef struct { char *text[4]; } Lines;
extern Lines g_mission_chaos_gate_texts;
extern Lines g_mission_farewell_texts;
extern Pad *g_match_pads[];
extern char k_task_name_mission_fade_from_black[];
extern char k_fmt_farewell_text_line[];
extern char k_fmt_farewell_press_start_button[];
extern int g_command_button_display;
extern int g_main_player_side;
extern Glyphs g_cmdlist_button_glyphs;
extern char k_button_mark_chars[];
extern int menu_window_open(Panel *panel, int a, int b, Pad *pad);
extern void menu_window_close(int win);
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern void mission_fade_from_black_task(void);
extern void sound_play_se(int, int, int, int);
extern void bgm_play(int);
extern void cmdlist_build_button_glyphs(int);
extern void text_set_font(int);
extern void text_set_proportional(int);
extern void text_set_color(unsigned);
extern void text_set_depth(float);
extern void text_printf(char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern float text_measure(char *fmt, ...);
char *text_copy_line(char *to, char *from);
int text_wrap_lines(char *text, char **line, int width, int font);
int text_line_length(char *s);
typedef struct { int v, sel; } Status;
typedef struct { int handle; Status st; char unk_0C[56]; } Window;
typedef struct { char unk_00[16]; Window window[4]; } Screen;
typedef struct { int unk_00, plays; char unk_08[2]; short page, x, y; char unk_10[504]; unsigned short count[206]; char at, step; } Flags;
typedef struct { char *name; char unk_04[104]; } Chara;
extern int g_mission_page_slide;
extern int g_mission_page_slide_count;
extern int g_mission_page_index;
extern float g_mission_cursor_x, g_mission_cursor_y;
extern float g_text_depth, g_text_scale_x, g_text_scale_y;
extern float k_mission_window_depths[];
extern Flags g_mission_save;
extern Chara g_character_profile_table[];
extern void (*g_mission_state_table[])(void);
extern char k_fmt_mission_hud_points[], k_fmt_mission_hud_character_name[];
extern Status menu_window_update(int id, float z);
extern void task_run_all(void);
#define SCREEN ((Screen *)(g_work_ram->work + 0x262000))
#define DIGIT(x, y, no) mission_draw_icon(x, y, 100.0f, 64.0f, 32.0f, no, 36, 0, 0xffffffff, 1)

typedef struct { char pad_0000[0x5C30]; int character; char pad_5C34[0x100]; int opponent_side; char pad_5D38[0x787A - 0x5D38]; unsigned short pressed; } Player;

extern int g_mission_state_timer;
extern Player *g_main_player;
extern void ending_load_start(Player *p);
extern int ending_load_poll(void);
extern void ending_play_bgm(Player *p);
extern void ending_load_script(int a);
extern int ending_update(void);
extern void mode_change(int n);

typedef struct { char pad_00[0x58]; unsigned int a[1]; unsigned int b[8]; } Bits;

#define prefetch(p) _builtin_prefetch(p)
#define QACR0 (*(unsigned *)0xff000038)
#define QACR1 (*(unsigned *)0xff00003c)

typedef struct {
    unsigned pcw, isp, tsp, tcw;
    unsigned color, offset;
    unsigned pad[2];
} Header;
typedef struct {
    unsigned pcw;
    float x0, y0, z0;
    float x1, y1, z1;
    float x2, y2, z2;
    float x3, y3;
    int unk_30;
    int uv0, uv1, uv2;
} Sprite;
typedef struct { char pad_00[28]; unsigned addr; char pad_20[32]; } Tex;

extern unsigned *g_vertex_buffer_desc;
extern Tex g_texture_table[];
extern int render_pack_uv16(float u, float v);
extern void menu_draw_bevel_box(float x, float y, float w, float h, float z, unsigned color);

typedef struct {
    signed char reload, finished, mission, to_ending;
    int prize, bonus;
    int win;
    int id;
    short place, step;
    Panel panel;
    Status st;
    int answer;
    char *line[16];
    int lines;
    char text[1];
} Notice;
typedef struct { int handle; Panel panel; Status st; } Box;
typedef struct { int sel, timer; Box box[2]; char text[1]; } Choice;
typedef struct { char unk_00[12]; Pad *pad; char unk_10[96]; int unk_70, unk_74; } Game;
typedef struct { char unk_000[576]; int load_done; char unk_244[60]; int load_request; } Boot;
typedef struct { char unk_00[224]; char text[1]; } Texts;
typedef struct { char unk_00[40]; unsigned color; } Frame;
typedef struct { int state, unk_04, unk_08; Frame *frame; } Entry;
extern int g_system_game_frame;
extern int g_match_result;
extern int g_round_winner_side;
extern int g_mission_defeat_count;
extern Notice g_mission_notice;
extern Game g_match;
extern int g_pause_menu_handle;
extern Texts *g_battle_mode_work;
extern Boot g_system;
extern Lines g_mission_result_earned_formats;
extern Lines g_mission_result_prize_formats;
extern Lines g_mission_result_continue_formats;
extern char k_str_mission_to_ending_tag[];
extern char g_mission_entry_tag[];
extern void menu_window_free(int);
extern Entry *menu_window_get(int id);
extern int archive_read_file(int, int, int, int, int, int *);
extern void strcpy(char *, char *);
extern void sprintf(char *, char *, ...);
extern float math_sin_angle16(int);

void mission_state_ending(void);
void mission_draw_icon(float x, float y, float z, float w, float ht, int no, int pal, int flip, unsigned color, int mode);

void mission_state_chaos_gate_message(void)
{
  char text[256];
  Dialog *d = &((Work *) (g_work_ram->work + 0x262000))->dialog;
  int i;
  int n;
  int widest;
  unsigned color;
  Task *t;
  if (g_mode_work.timer == 0)
  {
    ((Work *) (g_work_ram->work + 0x262000))->lines = text_wrap_lines(g_mission_chaos_gate_texts.text[g_system_language - 1], ((Work *) (g_work_ram->work + 0x262000))->line, -1, 0);
    d->panel.title = 0;
    d->panel.count = 0;
    d->panel.items = 0;
    widest = 0;
    for (i = 0; i < ((Work *) (g_work_ram->work + 0x262000))->lines; i++)
    {
      n = text_line_length(((Work *) (g_work_ram->work + 0x262000))->line[i]);
      if (widest < n)
        widest = n;
    }

    d->panel.w = (float) ((widest * 12) + 16);
    d->panel.h = (float) ((((Work *) (g_work_ram->work + 0x262000))->lines * 18) + 16);
    d->panel.x = (640.0f - d->panel.w) / 2.0f;
    d->panel.y = 300.0f;
    d->panel.opened = 0;
    d->panel.draw = 0;
    d->panel.centered = 1;
    d->panel.color = 0xd0202060;
    d->panel.flags = 1;
    d->panel.hidden = 0;

    d->win = menu_window_open(&d->panel, 0, -2, g_match_pads[0]);
    d->state = 1;
    g_task_current = ((Work *) (g_work_ram->work + 0x262000))->task;
    t = task_create(8, 1, mission_fade_from_black_task, k_task_name_mission_fade_from_black);
    t->wait = 540;
    sound_play_se(3, 44, 0, -1);
  }
  if (d->state == 2)
  {
    if (g_mode_work.timer < 180)
      color = (g_mode_work.timer & 4) ? (0xffe80000) : (0xffe8e800);
    else
      color = 0xffe8e8e8;
    text_set_font(4);
    text_set_color(color);
    text_set_depth(700.0f);
    for (i = 0; i < ((Work *) (g_work_ram->work + 0x262000))->lines; i++)
      text_printf_centered(d->panel.x + (d->panel.w / 2.0f), (d->panel.y + ((float) (i * 18))) + 8.0f, text_copy_line(text, ((Work *) (g_work_ram->work + 0x262000))->line[i]));

  }
  if (g_mode_work.timer == 180)
    bgm_play(52);
  if (g_mode_work.timer > 540)
  {
    menu_window_close(d->win);
    g_mode_work.state = 1;
  }
}

void mission_state_farewell_message(void)
{
    char text[256];
    int i;
    Dialog *d = &((Work *) (g_work_ram->work + 0x262000))->dialog;
  if (g_mode_work.timer == 0)
  {
    ((Work *) (g_work_ram->work + 0x262000))->lines = text_wrap_lines(g_mission_farewell_texts.text[g_system_language - 1], ((Work *) (g_work_ram->work + 0x262000))->line, -1, 0);
    d->panel.title = 0;
    d->panel.count = 0;
    d->panel.items = 0;
    d->panel.w = 520.0f;
    d->panel.h = (float) ((((Work *) (g_work_ram->work + 0x262000))->lines * 18) + 16);
    d->panel.x = (640.0f - d->panel.w) / 2.0f;
    d->panel.y = (480.0f - d->panel.h) / 2.0f;
    d->panel.opened = 0;
    d->panel.draw = 0;
    d->panel.centered = 1;
    if (0) d = 0; /* SHC regalloc barrier */
    d->panel.color = 0xd0202060;
    d->panel.flags = 1;
    d->panel.hidden = 0;
    d->win = menu_window_open(&d->panel, 0, -2, g_match_pads[0]);
    d->state = 1;
    g_mission_farewell_shown = 1;
  }
  if (d->state == 2)
  {
    text_set_font(4);
    text_set_color(0xffe8e8e8);
    text_set_depth(700.0f);
    text_set_proportional(0);
    text_printf_centered(d->panel.x + (d->panel.w / 2.0f), d->panel.y + 8.0f, text_copy_line(text, ((Work *) (g_work_ram->work + 0x262000))->line[0]));
    for (i = 1; i < ((Work *) (g_work_ram->work + 0x262000))->lines; i++)
      text_printf(k_fmt_farewell_text_line, d->panel.x + 8.0f, (d->panel.y + ((float) (i * 18))) + 8.0f, text_copy_line(text, ((Work *) (g_work_ram->work + 0x262000))->line[i]));

  }
  if (g_mode_work.timer > 300)
  {
    if (g_match_pads[0]->pressed & 0x8000)
    {
      menu_window_close(d->win);
      g_mode_work.state = 1;
if (0) d->win = 0; /* SHC regalloc barrier */
if (1) ; else return;
    }
    else
    {
      g_mode_work.timer--;
      if (16 < (g_system_tick & 63))
        text_printf_centered(320.0f, (d->panel.y + d->panel.h) + 16.0f, k_fmt_farewell_press_start_button, 700.0f, 0xffe8e8e8);
    }
  }
}

void mission_state_ending(void)
{
    Player *p = g_main_player;
    int mode = g_mission_state_timer;
    int save;

    if (mode == 0) {
        save = p->opponent_side;
        p->opponent_side = 0;
        ending_load_start(p);
        p->opponent_side = save;
        return;
    }
    if (mode == 1) {
        if (ending_load_poll() == 0) {
            (*(volatile int *)&g_mission_state_timer)--;
            return;
        }
        ending_load_script(p->character);
        ending_play_bgm(p);
        return;
    }
    if (ending_update())
        mode_change(62);
}

void mission_mode_update(void)
{
    int busy = 0;
    int state;
    int i;
    int n;
    int h;
    float one;

    one = 1.0f; g_text_scale_x = one; g_text_scale_y = one;
    state = g_mode_work.state;
    if (state == 12) {
        mission_state_ending();
        g_mission_state_timer++;
        return;
    }
    for (i = 0; i < 4; i++) { if ((h = SCREEN->window[i].handle) >= 0) { SCREEN->window[i].st = menu_window_update(h, k_mission_window_depths[i]); if (!SCREEN->window[i].st.v) SCREEN->window[i].handle = -1; } }
    if (g_mode_work.state == 8) busy = 1;
    task_run_all();
    g_mission_state_table[state]();
    if (state != g_mode_work.state) {
        g_mission_state_timer = 0;
        g_mission_page_slide = 0;
        g_mission_page_slide_count = 0;
    } else g_mission_state_timer++;
    if (!busy) {
        switch (g_mode_work.state) {
        case 1:
        case 2:
        case 0:
            g_mission_save.x = (short)g_mission_cursor_x;
            g_mission_save.y = (short)g_mission_cursor_y;
            g_mission_save.page = g_mission_page_index;
            break;
        }
    }
    n = g_mission_save.plays;
    if (n > 999999) n = 999999;
    text_printf(k_fmt_mission_hud_points, 0xffe8e8e8, 200.0f, n);
    DIGIT(488.0f, 428.0f, 165);
    DIGIT(552.0f, 428.0f, 166);
    DIGIT(616.0f, 428.0f, 167);
    DIGIT(680.0f, 428.0f, 168);
    text_set_proportional(1);
    text_printf_centered(88.0f, 50.0f, k_fmt_mission_hud_character_name, 0xffe8e8e8, 200.0f, g_character_profile_table[g_main_player->character].name);
    text_set_proportional(0);
    DIGIT(44.0f, 58.0f, 165);
    DIGIT(108.0f, 58.0f, 166);
    DIGIT(172.0f, 58.0f, 167);
    DIGIT(236.0f, 58.0f, 168);
    g_text_depth = 2000.0f;
}

char *text_copy_line(char *to, char *from)
{
  char *start = to;
  char c;
  while ((c = *(from++)) != 0)
  {
    if ((c == 13) || (c == 10))
      break;
    *(to++) = c;
  }

  *to = 0;
  return start;
}

int text_wrap_lines(char *text, char **line, int width, int font)
{
  float limit;
  int n;
  char *start;
  char *space;
  char *at;
  char c;
  space = start = text; n = 0; limit = (float)width;
if (0) text++; /* SHC regalloc barrier */
  if ((text == 0) || ((*text) == 0))
    return 0;
  if (limit < 0.0f)
    limit = 1000000.0f;
  text_set_font(4);
if (0) space++; /* SHC regalloc barrier */
  text_set_proportional(font);
  while ((c = *(text++)) != 0)
  {
    at = text - 1;
if (0) start++; /* SHC regalloc barrier */
if (0) space = start;
    if (c == 13)
    {
      *(text - 1) = 32; c = 32;
    }
    if (c == 32)
    {
if (0) *at = 13; /* SHC regalloc barrier */
      *at = 0;
      if (text_measure(start) > limit)
      {
        *at = 32;
        *(line++) = start;
        n++;
        if (space != start)
        {
          *space = 13;
          text = space + 1;
        }
        else
        {
          *at = 13; space = text;
        }
        start = text;
      }
      else
      {
        *at = 32;
        space = at;
      }
    }
    else
      if (c == 10)
    {
      *(line++) = start; space = (start = text); n++;
    }
  }
  text_set_proportional(0);
  return n;
}

void mission_text_remap_buttons(char *s)
{
  int alt = g_command_button_display;
  Glyphs *g = &g_cmdlist_button_glyphs;
  char *t = k_button_mark_chars;
  if (alt)
    cmdlist_build_button_glyphs(g_main_player_side);
  t = k_button_mark_chars;
  g = &g_cmdlist_button_glyphs;
  while ((((*s) != 0) && ((*s) != 10)) && ((*s) != 13))
  {
    int c = *s;
    switch (c)
    {
      case -128:

      case -127:

      case -126:

      case -125:
        if (alt == 0)
        *s = t[c - (-128)];
      else
        *s = g->glyph[c - (-128)] & 223;
        break;

    }

    s++;
  }

}

void mission_text_parse_line_colors(char **s, int *col, int n)
{
    while (n-- > 0) {
        switch (**s) {
        case 1: *s += 1; *col = 0xffe88b17; do { break; } while (1); break;
        case 2: *s += 1; *col = 0xffe8e800; do { break; } while (1); break;
        case -16: *s += 1; *col = 1; break;
        default: *col = 0xffe8e8e8; break;
        }
        col++; s++;
    }
}

int text_line_length(char *s)
{
  char *p = s;
  while (((*p) != 0) && ((*p) != 10))
    p++;

  return p - s;
}

void mission_set_place_flag(Bits *f, int n, int on)
{
    int k;

    if (n >= 0 && n < 20) {
        k = n >> 5;
        n = 1 << (n & 31);
        if (on)
            f->a[k] |= n;
        else
            f->a[k] &= ~n;
    }
}

int mission_is_place_open(Bits *f, int n)
{
    int k;

    if (n >= 0 && n < 20) {
        k = n >> 5;
        n = 1 << (n & 31);
        k = f->a[k] & n;
    } else
        k = 0;
    return k != 0;
}

void mission_set_unlock_flag(Bits *f, int n, int on)
{
    int k;

    if (n >= 0 && n < 200) {
        k = n >> 5;
        n = 1 << (n & 31);
        if (on)
            f->b[k] |= n;
        else
            f->b[k] &= ~n;
    }
}

int mission_is_unlocked(Bits *f, int n)
{
    int k;

    if (n >= 0 && n < 200) {
        k = n >> 5;
        n = 1 << (n & 31);
        k = f->b[k] & n;
    } else
        k = 0;
    return k != 0;
}

void mission_draw_stage_picture(float x, float y, float z, float scale)
{
    float x0, y0, w, ht;
    unsigned *sq;
    Header *h;
    Sprite *p;
    register unsigned end;

    w = scale * 256.0f;
    ht = scale * 96.0f;
    x0 = x - w / 2.0f;
    y0 = y - ht / 2.0f;
    sq = g_vertex_buffer_desc;
    QACR0 = QACR1 = *sq >> 24;
    h = (Header *)((*sq & 0x3ffffff) | 0xe0000000);
    h->pcw = 0xa0840009;
    h->isp = 0x82400000;
    h->tsp = 0x2081806d;
    h->tcw = (g_texture_table[163].addr >> 3 & 0x1fffff) | 0x1c000000;
    h->color = 0xffe8e8e8;
    h->offset = 0;
    prefetch(h);
    p = (Sprite *)(h + 1);
    p->pcw = 0xf0000000;
    p->z0 = p->z1 = p->z2 = z;
    p->x0 = x0;
    p->y0 = y0;
    p->x1 = x0 + w;
    p->y1 = y0;
    p->x2 = x0 + w;
    p->y2 = y0 + ht;
    p->x3 = x0;
    p->y3 = y0 + ht;
    p->uv0 = 0;
    p->uv1 = 0x3f800000;
    p->uv2 = render_pack_uv16(1.0f, 0.375f);
    prefetch(p);
    prefetch((char *)p + 32);
    p++;
    end = 0xfc000000;
    end &= *sq;
    end |= (unsigned)p & 0x3ffffff;
    *sq = end;
    menu_draw_bevel_box(x0 - 4.0f, y0 - 4.0f, w + 8.0f, ht + 8.0f, z - 10.0f, 0xffe8e8e8);
}

void mission_draw_icon(float x, float y, float z, float w, float ht, int no, int pal, int flip, unsigned color, int mode)
{
    unsigned *sq;
    Header *h;
    Sprite *p;
    register unsigned end;

    x -= w / 2.0f;
    y -= ht / 2.0f;
    sq = g_vertex_buffer_desc;
    sq += 2;
    QACR0 = QACR1 = *sq >> 24;
    h = (Header *)((*sq & 0x3ffffff) | 0xe0000000);
    h->pcw = 0xa2840009;
    h->isp = 0x82400000;
    h->tcw = (g_texture_table[no].addr >> 3 & 0x1fffff) | pal << 21 | 0x28000000;
    h->color = color;
    h->offset = 0;
    switch (mode) {
    case 0:
        h->tsp = 0x949180db;
        break;
    case 1:
        h->tsp = 0x0c9180db;
        break;
    case 2:
        h->tsp = 0x849180db;
        break;
    }
    prefetch(h);
    p = (Sprite *)(h + 1);
    p->pcw = 0xf0000000;
    p->z0 = p->z1 = p->z2 = z;
    p->x0 = x;
    p->y0 = y;
    p->x1 = x + w - 0.0f;
    p->y1 = y;
    p->x2 = x + w - 0.0f;
    p->y2 = y + ht - 0.0f;
    p->x3 = x;
    p->y3 = y + ht - 0.0f;
    if (flip == 0) {
        p->uv0 = 0;
        p->uv1 = render_pack_uv16((w - 0.0f) / 64.0f, 0.0f);
        p->uv2 = render_pack_uv16((w - 0.0f) / 64.0f, (ht - 0.0f) / 64.0f);
    } else {
        p->uv0 = render_pack_uv16((w - 0.0f) / 64.0f, 0.0f);
        p->uv1 = 0;
        p->uv2 = render_pack_uv16(0.0f, (ht - 0.0f) / 64.0f);
    }
    prefetch(p);
    prefetch((char *)p + 32);
    p++;
    end = 0xfc000000;
    end &= *sq;
    end |= (unsigned)p & 0x3ffffff;
    *sq = end;
}

void mission_request_data_load(void)
{
  int n;
  g_system.load_done = 0;
  n = (((int) g_work_ram) + 31) & (~31);
  g_system.load_request = archive_read_file(9, 0, 0, n, 0, &g_system.load_done);
}

void mission_notice_init(void)
{
  Notice *p = &g_mission_notice;
  p->reload = 0;
  p->finished = 0;
  p->win = -1;
  p->st.v = 0;
  p->id = 0;
  p->lines = text_wrap_lines(g_battle_mode_work->text, p->line, -1, 0);
}

void mission_notice_close(void)
{
  Notice *p = &g_mission_notice;
  int win = p->win;
  if (win >= 0)
    menu_window_free(win);
  p->win = -1;
  if ((p->finished == 0) || (p->to_ending == 0))
    return;
  strcpy(g_mission_entry_tag, k_str_mission_to_ending_tag);
  p->to_ending = 0;
}

void mission_notice_update(void)
{
  char text[256];
  Notice *p = &g_mission_notice;
  Game *g = &g_match;
  int old = p->id;
  Entry *entry = 0;
  int i;
  int no;
  int win;
  if (g->unk_74 == 24)
    return;
  if (p->reload)
  {
    p->reload = 0;
    p->lines = text_wrap_lines(g_battle_mode_work->text, p->line, -1, 0);
  }
  no = g_pause_menu_handle;
  win = p->win;
  if (no >= 0)
  {
    entry = menu_window_get(no);
    if ((entry->state) != old)
    {
      switch (entry->state)
      {
        case 1:
          open:
        p->panel.title = 0;

          p->panel.count = 0;
          p->panel.items = 0;
          p->panel.opened = 0;
          p->panel.draw = 0;
          p->panel.color = 0xff202060;
          p->panel.flags = 0;
          p->panel.hidden = 0;
          p->panel.w = 544.0f;
          p->panel.h = (float) ((p->lines * 18) + 16);
          p->panel.x = (640.0f - p->panel.w) / 2.0f;
          p->panel.y = 290.0f;
          p->win = menu_window_open(&p->panel, 0, -2, g->pad);
          break;

        case 4:
          menu_window_close(p->win);
          break;

      }

    }
    if (entry)
      p->id = entry->state;
  }
  else
  {
    no = g->unk_74;
    if (((no == 0) || (no == 4)) && (g->unk_70 == 1))
    {
      if (win < 0)
        goto open;
      if (0) { text_set_font(4); p->id = no; } /* SHC regalloc barrier */
    }
    else
      if ((no == 1) && (win >= 0))
    {
      if ((p->st.v == 2) || (p->st.v == 1))
        menu_window_close(win);
    }
    else
      p->id = 0;
  }
  win = p->win;
  if (win >= 0)
  {
    p->st = menu_window_update(win, 2100.0f);
    if (p->st.v == 0)
      p->win = -1;
    else
      if (p->st.v == 2)
    {
      text_set_color(0xffe8e8e8);
      text_set_font(4);
      text_set_depth(2101.0f);
      for (i = 0; i < p->lines; i++)
        text_printf_centered(320.0f, (p->panel.y + ((float) (i * 18))) + 8.0f, text_copy_line(text, p->line[i]));

    }
  }
}

int mission_result_update(int busy)
{
    char text[256];
    Notice *p;
    Choice *m;
    int res;
    int i, k, n;
    int state;
    char *t;
    unsigned short *count;
    unsigned color;
    Entry *e;

    if (0) { p = &g_mission_notice; goto draw; } /* SHC regalloc barrier */
    if (0) n = 0;
    p = &g_mission_notice;
    if (busy == 0 && g_match_result != 2) return 0;
    if (0) n = 0; /* SHC regalloc barrier */
    if (busy != 0 && g_main_player_side != g_round_winner_side) return 0;
    m = (Choice *)g_work_ram;
    if (state = p->reload, busy == 0) {
        res = 0;
        if (state == 0) {
        p->reload = 1;
open:
        g_mission_save.plays += p->prize;
        g_mission_save.at = p->place;
        g_mission_save.step = p->step;
        p->finished = 1;
        if (p->bonus) {
            n = g_mission_defeat_count - 5;
            if (n > 0) {
                n *= p->bonus;
                g_mission_save.plays += n;
                p->prize += n;
            }
        }
        count = &g_mission_save.count[p->mission];
        n = *count + 1;
        if (n > 65535) n = 65535;
        *count = n;
        n = g_mission_save.plays;
        if (0) k = 0; /* SHC regalloc barrier */
        if (n > 999999) n = 999999;
        sprintf(p->text, g_mission_result_earned_formats.text[g_system_language - 1], p->prize, n);
        p->lines = text_wrap_lines(p->text, p->line, -1, 0);
        p->panel.title = 0;
        p->panel.count = 0;
        p->panel.items = 0;
        p->panel.opened = 0;
        p->panel.draw = 0;
        p->panel.color = 0xff202060;
        p->panel.flags = 0;
        p->panel.hidden = 0;
        p->panel.w = 424.0f;
        p->panel.h = (float)(p->lines * 18 + 16);
        p->panel.x = (640.0f - p->panel.w) / 2.0f;
        p->panel.y = 320.0f;
        p->win = menu_window_open(&p->panel, 0, -2, g_match_pads[0]);
        }
    } else {
    switch (state) {
    case 0:
        sprintf(p->text, g_mission_result_prize_formats.text[g_system_language - 1], p->prize, p->prize * 2);
        p->lines = text_wrap_lines(p->text, p->line, -1, 0);
        p->panel.title = 0;
        p->panel.count = 0;
        p->panel.items = 0;
        p->panel.opened = 0;
        p->panel.draw = 0;
        p->panel.color = 0xff202060;
        p->panel.flags = 0;
        p->panel.hidden = 0;
        p->panel.w = 496.0f;
        p->panel.h = (float)(p->lines * 18 + 16);
        p->panel.x = (640.0f - p->panel.w) / 2.0f;
        p->panel.y = 220.0f;
        p->win = menu_window_open(&p->panel, 0, -2, g_match_pads[0]);
        m->box[0].panel.title = 0;
        m->box[0].panel.count = 0;
        m->box[0].panel.items = 0;
        m->box[0].panel.opened = 0;
        m->box[0].panel.draw = 0;
        m->box[0].panel.color = 0xff202060;
        m->box[0].panel.flags = 0;
        m->box[0].panel.hidden = 0;
        m->box[0].panel.w = 280.0f;
        m->box[0].panel.h = 52.0f;
        m->box[0].panel.x = 310.0f - m->box[0].panel.w;
        m->box[0].panel.y = 320.0f;
        m->box[0].handle = -1;
        m->box[1].panel.title = 0;
        m->box[1].panel.count = 0;
        m->box[1].panel.items = 0;
        m->box[1].panel.opened = 0;
        m->box[1].panel.draw = 0;
        m->box[1].panel.color = 0xff202060;
        m->box[1].panel.flags = 0;
        m->box[1].panel.hidden = 0;
        m->box[1].panel.w = 280.0f;
        m->box[1].panel.h = 52.0f;
        m->box[1].panel.x = 330.0f;
        m->box[1].panel.y = 320.0f;
        m->box[1].handle = -1;
        t = m->text;
        sprintf(t, g_mission_result_continue_formats.text[g_system_language - 1], p->prize * 2, p->prize);
        text_wrap_lines(t, &p->line[p->lines], -1, 0);
        p->reload = 1;
        m->sel = 0;
        m->timer = 0;
        res = 1;
        break;
    case 1:
        if (m->timer++ == 150) {
            m->box[0].handle = menu_window_open(&m->box[0].panel, 0, -2, g_match_pads[0]);
            if (1) ; else goto draw;
            m->box[1].handle = menu_window_open(&m->box[1].panel, 0, -2, g_match_pads[0]);
        }
        if (m->box[0].st.v == 2) p->reload = 2;
        res = 1;
        break;
    case 2:
        k = g_main_player->pressed;
        i = m->sel;
        if (k & 576) {
            p->reload = 3;
            menu_window_close(m->box[m->sel == 0].handle);
            menu_window_close(p->win);
            m->timer = 0;
            sound_play_se(3, 37, 0, 5);
        } else if (k & 2048) m->sel = 0;
        else if (k & 1024) m->sel = 1;
        if (i != m->sel) sound_play_se(3, 35, 0, 3);
        res = 1;
        break;
    case 3:
        if (m->timer++ == 90) {
            menu_window_close(m->box[m->sel].handle);
            if (m->sel) p->reload = 4;
            else p->reload = 5;
        }
        res = 1;
        break;
    case 4:
        break;
    case 5:
        if (m->box[m->sel].handle < 0) {
            p->reload = 6;
            if (m->sel == 0) {
                p->prize *= 2;
                p->answer = 2;
            } else p->answer = 3;
        }
        res = 1;
        break;
    case 6:
        res = p->answer;
        break;
    }
    if (p->reload < 6) {
        for (i = 0; i <= 1; i++) {
            if (m->box[i].handle < 0) continue;
            e = menu_window_get(m->box[i].handle);
            if (e == 0 || e->frame == 0) {
                m->box[i].handle = -1;
                m->box[i].st.v = 0;
                continue;
            }
            if (m->sel == i) {
                n = g_system_game_frame;
                if (p->reload >= 3) n <<= 1;
                if (0) p->panel.x = 640.0f; /* SHC regalloc barrier */
                n = (int)(math_sin_angle16(n * 0xf0000 / 360) * 48.0f + 128.0f);
                color = 0xffe8e8e8;
                e->frame->color = (n << 8 | n) | 0xff000000;
            } else {
                color = 0xff8b8b8b;
                e->frame->color = 0xff002020;
            }
            m->box[i].st = menu_window_update(m->box[i].handle, 2200.0f);
            if (m->box[i].st.v == 0) {
                m->box[i].handle = -1;
                continue;
            }
            if (m->box[i].st.v == 2) {
                text_set_font(4);
                text_set_depth(2201.0f);
                for (k = 0; k < 2; k++) {
                    text_set_color(color);
                    text_printf_centered(m->box[i].panel.x + m->box[i].panel.w / 2.0f, m->box[i].panel.y + (float)(k * 18) + 8.0f, text_copy_line(text, p->line[p->lines + i * 2 + k]));
                }
            }
        }
    }
    if (p->reload == 4) {
        p->reload = 5;
        goto open;
    }
    }
draw:
    k = p->win;
    if (k >= 0) {
        p->st = menu_window_update(k, 2100.0f);
        if (p->st.v == 0) p->win = -1;
        else if (p->st.v == 2) {
            text_set_font(4);
            text_set_color(0xffe8e8e8);
            text_set_depth(2101.0f);
            for (k = 0, t = text; k < p->lines; k++)
                text_printf_centered(320.0f, p->panel.y + (float)(k * 18) + 8.0f, text_copy_line(t, p->line[k]));
        }
    }
    return res;
}

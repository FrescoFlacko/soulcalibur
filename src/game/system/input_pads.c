/* @unit 8c0611a0-8c062500 -round=zero -speed */

extern unsigned short g_texture_twiddle_table[];
typedef struct { char unk_000000[0x93c2a0]; char buffer[32]; } Stage;
extern Stage *g_work_ram;
extern char *g_title_picture_data;
extern char *g_pad_layouts[2][4], *g_stick_layouts[2][4];
extern unsigned short g_button_map[2][8], g_button_map_second[2][8], g_button_action_masks[];
extern char g_pad_default_layout[], g_stick_default_layout[];
extern unsigned texture_twiddle_index(unsigned, unsigned, unsigned);
extern int archive_get_entry_size(int, int), archive_get_entry(int, int);
extern void opponent_clear_style_history(void), jpeg_init_cosine_table(void);
extern void mem_copy_aligned(char *, int, int);

/* The order of the texels of a twiddled 64 by 64 texture. */
void texture_build_twiddle_table(void)
{
    int x, y;
    unsigned short *p = g_texture_twiddle_table;
    for (y = 0; y < 64; y++) {
        for (x = 0; x < 64; x++) *p++ = texture_twiddle_index(x, y, 64);
    }
}

void title_load_picture(int file)
{
    int buffer = (int)g_work_ram->buffer;
    int size;
    opponent_clear_style_history();
    size = archive_get_entry_size(file, 0);
    g_title_picture_data = (char *)(((int)buffer + 31) & ~31);
    mem_copy_aligned(g_title_picture_data, archive_get_entry(file, 0), size);
    jpeg_init_cosine_table();
    texture_build_twiddle_table();
}

/* Makes the button map of a port from one of its layouts. */
void input_apply_button_layout(int port, int second, int layout)
{
    unsigned char *from;
    unsigned short *to;
    int i;
    if (!second) {
        to = g_button_map[port];
        from = (unsigned char *)g_pad_layouts[port][layout];
    } else {
        to = g_button_map_second[port];
        from = (unsigned char *)g_stick_layouts[port][layout];
    }
    for (i = 0; i < 8; i++) *to++ = g_button_action_masks[*from++];
}

char *input_get_button_layout(int port, int second, int layout)
{
    char *map;
    if (!second) map = g_pad_layouts[port][layout];
    else map = g_stick_layouts[port][layout];
    return map;
}

/* Sets the layout the player can change back to the standard one. */
void input_reset_custom_layout(int port, int second)
{
    int i;
    char *to;
    char *to_72;
    if (!second) {
        to_72 = g_pad_layouts[port][3];
        to = g_pad_default_layout;
    } else {
        to_72 = g_stick_layouts[port][3];
        to = g_stick_default_layout;
    }
    for (i = 0; i < 8; i++) *to_72++ = *to++;
}

typedef struct { unsigned char key; unsigned short mask; } KeyMap;
typedef struct { char unk_0000[0x5c0c]; int side; char unk_5C10[0x1c68]; unsigned short pad[4]; } Player;
extern int g_keyboard_player_index, g_player_button_slots[];
extern unsigned short g_keyboard_play_button_masks[];
extern char g_keyboard_key_states[][152];
extern KeyMap g_keyboard_play_key_map[];
#pragma inline(mapPad, playPad)
static void mapPad(unsigned short *pad, int *slot, register int *keys, register int con, register int set)
{
    register int raw; register int j; register unsigned short *q; register unsigned short *map; register unsigned mask; register int out;
    if (con & 128) map = g_button_map_second[set]; else map = g_button_map[set];
    for (j = 3; j > 0; j--) {
        out = *pad++; raw = out; out &= 0xbc00; q = map; mask = 0x200; for (; mask >= 4; mask >>= 1, q++) if ((int)mask & raw) out |= *q;
        keys[*slot++] = out;
    }
}
static void playPad(register unsigned short *pad, int *slot, register int *keys)
{
    register int bit; int j; register unsigned short *q; register KeyMap *e; register unsigned mask; int out; register int k; register int raw;
    for (j = 3, bit = 1; j > 0; j--, bit <<= 1) {
        out = *pad++; q = g_keyboard_play_button_masks; raw = out; out &= 0xbc00;
        for (mask = 0x200; mask >= 4; mask >>= 1, q++) if (mask & raw) out |= *q;

        for (e = g_keyboard_play_key_map, k = 8; k > 0; e++, k--) if (bit & g_keyboard_key_states[g_keyboard_player_index][e->key]) out |= e->mask;
        keys[*slot++] = out;
    }
    g_keyboard_player_index++;
}
/* Reads one player's buttons (or, for controller 5, the keyboard) into the three words at g_player_button_slots. */
void input_read_player_buttons(Player *p, int con)
{
    int set = p->side; register unsigned short *pad = p->pad; int *slot = g_player_button_slots;
    if (0) { set++; set++; } /* SHC regalloc barrier */
    if (con != 5) mapPad(pad, slot, (int *)p, con, set); else playPad(pad, slot, (int *)p);
}
#include "game/sh4_math.h"

extern char *g_peripheral_names[];
extern char *g_keyboard_peripheral_name[];
extern int text_has_prefix_nocase(char *, char *);

/* The number of the name in the table: 1 to 6, or 7 if it is not there. */
int input_identify_peripheral(char *name)
{
    int i;
    prefetch(g_peripheral_names);
    for (i = 1; i < 7; i++) {
        if (text_has_prefix_nocase(name, g_peripheral_names[i])) {
            if (i == 2) i |= 128;
            return i;
        }
    }
    return 7;
}

int input_is_name_in_first_entry(char *name)
{
    if (text_has_prefix_nocase(name, g_keyboard_peripheral_name[0])) return 1;
    return 0;
}

typedef struct PdPeripheral PdPeripheral;
struct PdPeripheral {
    unsigned id, support, on, off, press, release;
    unsigned short r, l; short x1, y1, x2, y2;
    char *name; void *extend; unsigned old; void *info;
};
typedef struct { unsigned short held, pushed, released, repeat, last; short timer; signed char stick[4]; } PadState;
typedef struct {
    PadState pad[6];
    unsigned char kind[4];
    int type[4];
    unsigned flags;
    PdPeripheral *per[4];
    char unk_0088[0x2e2];
    unsigned short delay, unk_036C, pos;
    unsigned short ring[6][16];
} PadWork;
typedef struct { int first, second, third; } Limits;
extern PadWork g_system;
extern int g_peripheral_port_ids[], g_input_frame_wraps;
extern Limits g_input_frame_phases;
extern void syTmrGenSetClock(int), syTmrGenStart(void);
extern PdPeripheral *pdGetPeripheral(int);
#define SZ ((char *)&((PadWork *)0)->per[0] - (char *)&((PadWork *)0)->kind[0])
/* Clears the pad work, finds the four peripherals and sets the standard button layouts. */
void input_init(void)
{
    register PadWork *w = &g_system;
    int *q;
    int i;
    register int j; register int n;
    int *src;
    register unsigned char *kind; register int *type; register PdPeripheral **pp;
    PdPeripheral *per;
    syTmrGenSetClock(0);
    syTmrGenStart();
    n = (SZ + 3) / 4; q = (int *)w; while (n) { *q++ = 0; n--; }
    for (i = 0; i < 6; i++) {
        for (j = 0; j < 16; j++) g_system.ring[i][j] = 0;
    }
    g_system.unk_036C = 0; g_system.pos = 0; g_system.delay = 0;
    pp = w->per; type = w->type; kind = w->kind;
    src = g_peripheral_port_ids;
    for (i = 0; i < 4; i++) {
        per = pdGetPeripheral(g_peripheral_port_ids[i]);
        *pp++ = per; *type++ = -1; *kind++ = 0;

    }

    for (n = 0; n < 2; n++) { input_reset_custom_layout(n, 0); input_reset_custom_layout(n, 128); input_apply_button_layout(n, 0, 0); input_apply_button_layout(n, 128, 0); }

    g_input_frame_wraps = 0; g_input_frame_phases.first = 1; g_input_frame_phases.second = 2; g_input_frame_phases.third = 0;

}

typedef struct { unsigned char key; signed char rep; unsigned char mods; unsigned char down; unsigned char first; unsigned char shift; unsigned char lastDown; unsigned char last; unsigned short buttons; unsigned short unk_0A; } Out;
extern unsigned short g_keyboard_count;
extern unsigned char g_keyboard_ascii_table[];
extern Out g_system_keyboard_ports[];
extern int g_key_repeat_delay, g_key_repeat_interval;
#define KT signed char
typedef struct { unsigned short lo, hi; } WordPair;

/* Updates one keyboard: marks the keys of the 6-byte report as down, runs the repeat timer, ages all 152 key states. */
void input_update_keyboard(unsigned char *rep)
{
    register unsigned codes;
    register KT *keys;
    register KT *p;
    register unsigned c;
    register unsigned i;
    register unsigned bit;
    register unsigned k;
    register int down;
    register int first;
    unsigned m;
    register unsigned cur;
    register int r; register int t;
    register int z; unsigned short *w; unsigned v;
    int x;
    register Out *o;
    register signed char ch;
    register signed char *q;
    if (0) p++; /* SHC regalloc barrier */
    if (0) { k++; k++; }
    first = 0; down = first;
    keys = ((signed char (*)[152])g_keyboard_key_states)[g_keyboard_count]; w = (unsigned short *)(rep + 2); v = w[0] | ((WordPair *)w)->hi << 16; codes = v;
    for (i = 4; i != 0; i--, codes = codes >> 8) {
        c = codes & 255;
    if (0) codes = (int)k; /* SHC regalloc barrier */
        if (c > 1) {
            k = g_keyboard_ascii_table[c];
            p = &keys[k];
            bit = *p; bit = (1 ^ bit) & 1;
            down = k; if (bit) first = k;
            bit <<= 1; bit |= 129; *p = bit;
        }
    if (0) k = (int)p; /* SHC regalloc barrier */
    }
    p = &keys[17]; m = *rep;
    c = 17; for (i = 8; i != 0; i--, m >>= 1, c++, p++) {
        if (m & 1) {
            bit = *p; bit = (1 ^ bit) & 1;
            if (down == 0) down = c;
            if (bit && first == 0) first = c;
            bit <<= 1; bit |= 129; *p = bit;
        }
    }
    o = &g_system_keyboard_ports[g_keyboard_count];
    cur = o->last;
    o->down = down;
    o->first = first;
    x = 0; z = x;
    if (first) {
        o->rep = g_key_repeat_delay; cur = first; o->last = first;
    } else if (down == cur) {
        r = o->rep;
        if (r < 0) r++;
        else if (r > 0) r--;
        if (r != 0) cur = z;
        else r = g_key_repeat_interval;
        o->rep = r;
    } else {
        o->last = z;
    }
    o->key = cur;
    {
        register unsigned b = z; register unsigned a; a = o->lastDown;
        if (down == 0 && a != 0) b = a;
        o->shift = b;
    }
    o->lastDown = down;
    o->mods = *rep;
    q = ((signed char (*)[152])g_keyboard_key_states)[g_keyboard_count]; for (i = 152; i != 0; i--) {
        ch = *q++;
        if (ch != 0) {
            if (0 < ch) {
    if (0) codes = (int)x; /* SHC regalloc barrier */
                if (1 & ch) ch = 4; else ch = z;
            } else ch &= 127;
            q[-1] = ch;
        }
    }
}

/* Takes one of two opposite directions away when both are held. */
int input_cancel_opposite_keys(int buttons, int last)
{
    if ((buttons & 0x30) == 0x30) {
        if (last == 30) buttons &= ~0x10;
        else buttons &= ~0x20;
    }
    if ((buttons & 0xc0) == 0xc0) {
        if (last == 28) buttons &= ~0x40;
        else buttons &= ~0x80;
    }
    return buttons;
}

int input_cancel_opposite_directions(int buttons, int last)
{
    if ((buttons & 0x3000) == 0x3000) {
        if (last & 0x1000) buttons &= ~0x2000;
        else buttons &= ~0x1000;
    }
    if ((buttons & 0xc00) == 0xc00) {
        if (last & 0x400) buttons &= ~0x800;
        else buttons &= ~0x400;
    }
    return buttons;
}

/* Joins the entries of a table of 16 whose bit is set in mask. */
int input_map_button_bits(unsigned short *table, unsigned mask)
{
    int i;
    int result = 0;
    i = 16;
    do {
        i--;
        if (mask & 1) result |= *table;
        mask >>= 1;
        table += 1;
    } while (i);
    return result;
}

/* How many of the 2 ports are in use. */
int input_count_connected_pads(void)
{
    int i, n;
    n = 0;
    for (i = 0; i < 2; i++) n += g_system.kind[i] != 0;
    return n;
}

typedef struct { signed char x, y, r, l; } Stick;
typedef struct { int key, mask; } KeyBit;
extern unsigned short g_peripheral_button_maps[][16], g_stick_angle_steps[], g_stick_direction_bits[];
extern KeyBit g_keyboard_pad_key_map[];
extern float math_atan2_turns(float, float);
extern int abs(int);
#define sqrtf(x) _builtin_sqrtf(x)
#define C98 g_keyboard_count
/* Reads the four ports and the two merged pads: names the peripheral, maps its buttons and
   keeps the pressed, released and repeating buttons. The if (0) lines hold SHC's register picks. */
void input_poll_peripherals(void)
{
    register PadWork *w = &g_system;
    register PadState *pad;
    register PdPeripheral *per;
    PdPeripheral **pp = w->per;
    register int *type = w->type;
    register unsigned char *kind = w->kind;
    unsigned i;
    register unsigned flags; register unsigned now;
    unsigned two; register int btn; int v2; int one;
    now = 0;
    flags = w->flags;
    C98 = 0;
    for (i = 0; i < 6; i++, kind++, type++) {
        if (0) flags = 0;
        pad = &w->pad[i];
        switch (i) {
        case 0: case 1: case 2: case 3:
            per = *pp++;
            if (per->id == 0 && per->extend != 0 && input_is_name_in_first_entry(per->name)) per->id = 0x76503150;
            if (*type != per->id) {
                register unsigned sup; unsigned m;
                *type = per->id;
                sup = per->support;
                *kind = input_identify_peripheral(per->name);
                if ((*kind & 63) == 7) {
                    m = ((sup & 0xc0000) == 0xc0000) << 1 | ((sup & 240) == 240);
                    if (m && (sup & 1542) == 1542) {
                        if (m & 2) *kind = 8;
                        if (sup & 256) *kind |= 128;
                    } else {
                        *kind = 0;
                        if (0) *type ^= per->id;
                        if (0) { } else { }
                    }
                }
            }
            one = flags & 1; now >>= 4; two = flags & 2;
            switch (*kind & 63) {
            case 0:
                btn = 0; *(int *)pad->stick = 0;
                if (0) two++;
                break;
            case 1: {
                float fx; register int on; register Stick *st; int ang; register float mag; register float fy; register unsigned short *t; register int x; register int y; register unsigned short *q; int v; register int lim;
                v = per->on; st = (Stick *)pad->stick; on = (unsigned short)v;
                v = per->r;
                if (one) { if (v > 28) { on |= 1; now |= 4096; } } else if (v > 48) { on |= 1; now |= 4096; }
                st->r = v;
                v = per->l;
                if (two) { if (v > 28) { on |= 256; now |= 8192; } } else if (v > 48) { on |= 256; now |= 8192; }
                st->l = v;
                x = per->x1; y = per->y1; st->x = x; st->y = y;
                if (!(on & 240) || (flags & 4)) {
                    on &= ~240;
                    if (x || y) {
                        fx = x; fy = y; ang = (int)(math_atan2_turns(fy, fx) * 65536.0f) & 0xffff; ang = (unsigned short)ang;
                        x *= x; mag = fy * fy; mag += x; mag = sqrtf(mag);
                    } else { ang = 0; mag = 0.0f; }
                    if (0) { mag += 0.0f; mag *= 65536.0f; }
                    if (50.0f < mag || ((flags & 4) && mag > 40)) {
                        t = g_stick_angle_steps; q = g_stick_direction_bits; now |= 16384;
                        lim = *t++;
                        while (ang > lim) { lim += *t++; q++; }
                        on |= *q;
                    }
                }
                btn = input_map_button_bits(g_peripheral_button_maps[1], on);
                break; }
            case 2:
                { unsigned v; register unsigned on; v = per->on; on = (unsigned short)v; btn = input_map_button_bits(g_peripheral_button_maps[2], on); } *(int *)pad->stick = 0;
                if (0) flags++;
                break;
            case 3:
                { register int v; unsigned on; v = per->on; on = (unsigned short)v; btn = input_map_button_bits(g_peripheral_button_maps[3], on); } *(int *)pad->stick = 0;
                break;
            case 4: {
                register unsigned on; register Stick *st; register int v;
                v = per->on; st = (Stick *)pad->stick; on = (unsigned short)v;
                while (0) ;
                v = per->r;
                if (one) { if (v > 28) { on |= 512; now |= 4096; } } else if (v > 48) { on |= 1; now |= 4096; }
                st->r = v;
                v = per->l;
                if (two) { if (v > 28) { on |= 1024; now |= 8192; } } else if (v > 48) { on |= 256; now |= 8192; }
                if (0) i++;
                st->l = v;
                st->x = per->x1; st->y = per->y1;
                btn = input_map_button_bits(g_peripheral_button_maps[1], on);
                break; }
            case 5:
                if (C98 < 2) {
                    Out *k; register int m; int bits; register signed char *keys; int old; register int n; register int mask; unsigned short *b; register KeyBit *t; register unsigned key; register unsigned bt2;
                    input_update_keyboard(per->extend);
                    t = g_keyboard_pad_key_map, keys = ((signed char (*)[152])g_keyboard_key_states)[C98];
                    for (bits = 0, n = 0; n < 33; n++) { key = t->key; mask = t->mask; t++; if (1 & keys[key]) bits |= mask; }
                    k = &g_system_keyboard_ports[C98];
                    b = &k->buttons; old = *b;
                    bt2 = input_cancel_opposite_keys(bits, k->last);
                    *b = bt2;
                    if (bt2 & 0x10000) { per->r = 128; bt2 |= 2048; } else per->r = 0;
                    if (bt2 & 0x20000) { per->l = 128; bt2 |= 4096; } else per->l = 0;
                    m = bt2 & ~6144; old ^= bt2;
                    per->on = m; per->press = (unsigned)old & m; per->release = old & ~m; per->old = m;
                    btn = input_map_button_bits(g_peripheral_button_maps[5], bt2);
                    C98++;
                } else btn = 0;
                *(int *)pad->stick = 0;
                break;
            case 6: {
                register int on; int v; int f8; register int x; int a; register unsigned y; register int ay; register int d; register Stick *st;
                v = per->on; st = (Stick *)pad->stick; on = (unsigned short)v;
                x = per->x2; d = st->x;
                if (g_key_repeat_delay - pad->timer > -6 && (pad->last & 512)) x = d;
                d ^= x; st->x = x;
                if (d < 0) v = 0; else v = abs(x);
                f8 = flags & 8;
                if (f8) { if (v > 75) { on |= 1024; now |= 0x8000; } } else if (v > 90) { on |= 1024; now |= 0x8000; }
                if (0) { now++; now++; }
                d = st->y; x = per->y2;
                if (g_key_repeat_delay - pad->timer > -6 && (pad->last & 256)) x = d;
                d ^= x; st->y = x;
                if (d < 0) ay = 0; else ay = abs(x);
                y = 0;
                if (f8) { if (ay > 75) y = 1; } else if (ay > 90) y = 1;
                if (y) {
                    if (now & 8) {
                        a = abs(st->x);
                        if (a > ay) { if ((float)ay / (float)a < 0.93f) y = 0; }
                        else if ((float)a / (float)ay < 0.93f) on &= ~1024;
                    }
                    if (y) { on |= 512; now |= 0x8000; }
                }
                v = per->r; st->r = v;
                if (one) { if (v > 28) { on |= 1; now |= 4096; } } else if (v > 48) { on |= 1; now |= 4096; }
                st->l = 0; on &= ~256;
                btn = input_map_button_bits(g_peripheral_button_maps[1], on);
                break; }
            case 7: {
                register Stick *st; register int v;
                st = (Stick *)pad->stick;
                v = per->r;
                if (one) { if (v > 28) now |= 4096; } else if (v > 48) now |= 4096;
                st->r = v;
                v = per->l;
                if (two) { if (v > 28) now |= 8192; } else if (v > 48) now |= 8192;
                st->l = v;
                { register int v; register unsigned on; v = per->on; on = (unsigned short)v; btn = input_map_button_bits(g_peripheral_button_maps[5], on); } *(int *)pad->stick = 0;
                if (0) now++;
                break; }
            case 8: {
                register int on; float fx; register int y; int v; register Stick *st; register float mag; register int lim; int ang; register int x; register unsigned short *t; register unsigned short *q; register float fy;
                v = per->on; st = (Stick *)pad->stick; on = (unsigned short)v;
                if (!(per->support & 240)) on &= ~240;
                v = per->r;
                if (one) { if (v > 28) { on |= 1; now |= 4096; } } else if (v > 48) { on |= 1; now |= 4096; }
                st->r = v;
                v = per->l;
                if (two) { if (v > 28) { on |= 256; now |= 8192; } } else if (v > 48) { on |= 256; now |= 8192; }
                st->l = v;
                x = per->x1; y = per->y1; st->x = x; st->y = y;
                if (!(on & 240) || (flags & 4)) {
                    on &= ~240;
                    if (x || y) {
                        fx = x; fy = y; ang = (int)(math_atan2_turns(fy, fx) * 65536.0f) & 0xffff; ang = (unsigned short)ang;
                        x *= x; mag = fy * fy; mag += x; mag = sqrtf(mag);
                    } else { ang = 0; mag = 0.0f; }
                    if (50.0f < mag || ((flags & 4) && mag > 40)) {
                        t = g_stick_angle_steps; q = g_stick_direction_bits; now |= 16384;
                        lim = *t++;
                        while (ang > lim) { lim += *t++; q++; }
                        on |= *q;
                    }
                }
                btn = input_map_button_bits(g_peripheral_button_maps[5], on);
                break; }
            }
            break;
        case 4:
            v2 = w->pad[0].held | w->pad[1].held; btn = input_cancel_opposite_directions(v2, pad->held); *(int *)pad->stick = 0;
            break;
        case 5:
            if (0) i++;
            v2 = w->pad[2].held | w->pad[3].held | w->pad[4].held; btn = input_cancel_opposite_directions(v2, pad->held); *(int *)pad->stick = 0;
            break;
        }
        {
            register int push; register unsigned pos; int t; register unsigned short *row; unsigned old; int idx;
            row = g_system.ring[i];
            pos = g_system.pos;
            idx = (pos - g_system.delay) & 15;
            row[idx] = btn;
            btn = row[pos];
            old = pad->last;
            pad->held = btn;
            pad->last = btn;
            old ^= btn;
            push = (pad->last, btn) & old;
            pad->released = old & ~btn;
            pad->pushed = push;
            if (push) {
                pad->timer = g_key_repeat_delay;
                btn = push;
            } else if (btn) {
                t = pad->timer;
                if (t < 0) t++; else if (t > 0) t--;
                if (t) btn = 0; else t = g_key_repeat_interval;
                pad->timer = t;
            } else {
                t = pad->timer;
                if (t < -1) { t++; pad->timer = t; }
            }
            pad->repeat = btn;
        }
        if (i != 2 && i != 5) flags >>= 4;
    }
    w->flags = now;
    v2 = g_system.pos; v2 = (v2 + 1) & 15; g_system.pos = v2;
}

void input_set_key_repeat(int a, int b)
{
    if (a == 0 || b == 0) {
        g_key_repeat_delay = -18;
        g_key_repeat_interval = 4;
    } else {
        g_key_repeat_delay = -a;
        g_key_repeat_interval = b;
    }
}

int input_get_keyboard_count(void)
{
    return g_keyboard_count;
}

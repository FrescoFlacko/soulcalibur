/* @unit 8c0611a0-8c062500 -round=zero -speed */
/* Controllers and keyboards: which kind is in each port, button layouts, key repeat and polling. */
#include "game/sc_ui_defs.h"

/* Dreamcast controller buttons, as the peripheral library reports them. */
#define BUTTON_C 0x001
#define BUTTON_Z 0x100
#define BUTTON_Y 0x200
#define BUTTON_X 0x400
#define BUTTON_DIRECTIONS 0x0F0
/* What a player did with the analog parts; the four bits of a port move down one place per port. */
#define RIGHT_TRIGGER_HELD 0x1000
#define LEFT_TRIGGER_HELD 0x2000
#define STICK_USED 0x4000
#define ROD_HELD 0x8000
#define WAS_STICK_USED 4 /* the same bits of the frame before, for this port */
#define WAS_ROD_HELD 8
/* A trigger or stick must go further to count as pressed than to stay pressed. */
#define TRIGGER_PRESS 48
#define TRIGGER_KEEP 28
#define STICK_PRESS 50.0f
#define STICK_KEEP 40
#define ROD_PRESS 90
#define ROD_KEEP 75
#define ROD_DIAGONAL 0.93f /* how even two axes are in a diagonal */
#define ROD_HOLD_FRAMES -6 /* the stick is kept this long after a press */
/* Peripheral support bits. */
#define SUPPORT_STICK 0xc0000
#define SUPPORT_DIRECTIONS 0x0F0
#define SUPPORT_ABXY 0x606
#define SUPPORT_Z 0x100
#define KIND_MASK 63
#define KIND_HAS_Z 128 /* pad with C and Z buttons */
#define KEY_COUNT 152
#define KEY_STATE_HELD 129
#define PLAYER_PORTS 6 /* four ports and two keyboards */
#define BUTTON_COUNT 8 /* buttons that can be assigned */
#define FIXED_BUTTONS 0xbc00 /* Start and the directions, which cannot be assigned */
#define FIRST_ASSIGNED_BUTTON 0x200
#define LAST_ASSIGNED_BUTTON 4
#define DELAY_RING_MASK 15 /* the input delay ring has 16 frames */
#define TWIDDLE_SIZE 64

extern unsigned short g_texture_twiddle_table[];
typedef struct {
    char unk_000000[0x93c2a0];
    char buffer[32];
} Stage;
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
    unsigned short *entry = g_texture_twiddle_table;
    for (y = 0; y < TWIDDLE_SIZE; y++) {
        for (x = 0; x < TWIDDLE_SIZE; x++)
            *entry++ = texture_twiddle_index(x, y, TWIDDLE_SIZE);
    }
}

void title_load_picture(int file)
{
    int buffer = (int)g_work_ram->buffer;
    int size;
    opponent_clear_style_history();
    size = archive_get_entry_size(file, 0);
    g_title_picture_data = (char *)(((int)buffer + SC_ALIGN_32) & ~SC_ALIGN_32);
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
    for (i = 0; i < BUTTON_COUNT; i++)
        *to++ = g_button_action_masks[*from++];
}

char *input_get_button_layout(int port, int second, int layout)
{
    char *map;
    if (!second)
        map = g_pad_layouts[port][layout];
    else
        map = g_stick_layouts[port][layout];
    return map;
}

/* Sets the layout the player can change back to the standard one. */
void input_reset_custom_layout(int port, int second)
{
    int i;
    char *to;
    char *layout_end;
    if (!second) {
        layout_end = g_pad_layouts[port][3];
        to = g_pad_default_layout;
    } else {
        layout_end = g_stick_layouts[port][3];
        to = g_stick_default_layout;
    }
    for (i = 0; i < BUTTON_COUNT; i++)
        *layout_end++ = *to++;
}

typedef struct {
    unsigned char key;
    unsigned short mask;
} KeyMap;
typedef struct {
    char unk_0000[0x5c0c];
    int side;
    char unk_5C10[0x1c68];
    unsigned short pad[4];
} Player;
extern int g_keyboard_player_index, g_player_button_slots[];
extern unsigned short g_keyboard_play_button_masks[];
extern char g_keyboard_key_states[][152];
extern KeyMap g_keyboard_play_key_map[];
#pragma inline(mapPad, playPad)
static void mapPad(unsigned short *pad, int *slot, register int *keys, register int con,
                   register int set)
{
    register int raw;
    register int j;
    register unsigned short *button_mask;
    register unsigned short *map;
    register unsigned mask;
    register int out;
    if (con & KIND_HAS_Z)
        map = g_button_map_second[set];
    else
        map = g_button_map[set];
    for (j = 3; j > 0; j--) {
        out = *pad++;
        raw = out;
        out &= FIXED_BUTTONS;
        button_mask = map;
        mask = FIRST_ASSIGNED_BUTTON;
        for (; mask >= LAST_ASSIGNED_BUTTON; mask >>= 1, button_mask++)
            if ((int)mask & raw)
                out |= *button_mask;
        keys[*slot++] = out;
    }
}
static void playPad(register unsigned short *pad, int *slot, register int *keys)
{
    register int bit;
    int j;
    register unsigned short *button_mask;
    register KeyMap *key_map;
    register unsigned mask;
    int out;
    register int k;
    register int raw;
    for (j = 3, bit = 1; j > 0; j--, bit <<= 1) {
        out = *pad++;
        button_mask = g_keyboard_play_button_masks;
        raw = out;
        out &= FIXED_BUTTONS;
        for (mask = FIRST_ASSIGNED_BUTTON; mask >= LAST_ASSIGNED_BUTTON; mask >>= 1, button_mask++)
            if (mask & raw)
                out |= *button_mask;

        for (key_map = g_keyboard_play_key_map, k = 8; k > 0; key_map++, k--)
            if (bit & g_keyboard_key_states[g_keyboard_player_index][key_map->key])
                out |= key_map->mask;
        keys[*slot++] = out;
    }
    g_keyboard_player_index++;
}
/* Reads one player's buttons (or, for controller 5, the keyboard) into the three words at g_player_button_slots. */
void input_read_player_buttons(Player *player, int con)
{
    int set = player->side;
    register unsigned short *pad = player->pad;
    int *slot = g_player_button_slots;
    if (0) {
        set++;
        set++;
    } /* SHC regalloc barrier */
    if (con != 5)
        mapPad(pad, slot, (int *)player, con, set);
    else
        playPad(pad, slot, (int *)player);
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
            if (i == 2)
                i |= KIND_HAS_Z;
            return i;
        }
    }
    return 7;
}

int input_is_name_in_first_entry(char *name)
{
    if (text_has_prefix_nocase(name, g_keyboard_peripheral_name[0]))
        return 1;
    return 0;
}

typedef struct PdPeripheral PdPeripheral;
struct PdPeripheral {
    unsigned id, support, on, off, press, release;
    unsigned short r, l;
    short x1, y1, x2, y2;
    char *name;
    void *extend;
    unsigned old;
    void *info;
};
typedef struct {
    unsigned short held, pushed, released, repeat, last;
    short timer;
    signed char stick[4];
} PadState;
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
typedef struct {
    int first, second, third;
} Limits;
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
    int *word;
    int i;
    register int j;
    register int words_left;
    int *source;
    register unsigned char *kind;
    register int *type;
    register PdPeripheral **handles;
    PdPeripheral *per;
    syTmrGenSetClock(0);
    syTmrGenStart();
    words_left = (SZ + 3) / 4;
    word = (int *)w;
    while (words_left) {
        *word++ = 0;
        words_left--;
    }
    for (i = 0; i < PLAYER_PORTS; i++) {
        for (j = 0; j < 16; j++)
            g_system.ring[i][j] = 0;
    }
    g_system.unk_036C = 0;
    g_system.pos = 0;
    g_system.delay = 0;
    handles = w->per;
    type = w->type;
    kind = w->kind;
    source = g_peripheral_port_ids;
    for (i = 0; i < 4; i++) {
        per = pdGetPeripheral(g_peripheral_port_ids[i]);
        *handles++ = per;
        *type++ = -1;
        *kind++ = 0;
    }

    for (words_left = 0; words_left < 2; words_left++) {
        input_reset_custom_layout(words_left, 0);
        input_reset_custom_layout(words_left, 128);
        input_apply_button_layout(words_left, 0, 0);
        input_apply_button_layout(words_left, 128, 0);
    }

    g_input_frame_wraps = 0;
    g_input_frame_phases.first = 1;
    g_input_frame_phases.second = 2;
    g_input_frame_phases.third = 0;
}

typedef struct {
    unsigned char key;
    signed char rep;
    unsigned char mods;
    unsigned char down;
    unsigned char first;
    unsigned char shift;
    unsigned char lastDown;
    unsigned char last;
    unsigned short buttons;
    unsigned short unk_0A;
} Out;
extern unsigned short g_keyboard_count;
extern unsigned char g_keyboard_ascii_table[];
extern Out g_system_keyboard_ports[];
extern int g_key_repeat_delay, g_key_repeat_interval;
#define KT signed char
typedef struct {
    unsigned short lo, hi;
} WordPair;

/* Updates one keyboard: marks the keys of the 6-byte report as down, runs the repeat timer, ages all 152 key states. */
void input_update_keyboard(unsigned char *report)
{
    register unsigned codes;
    register KT *keys;
    register KT *key;
    register unsigned code;
    register unsigned i;
    register unsigned bit;
    register unsigned k;
    register int down;
    register int first;
    unsigned modifiers;
    register unsigned repeat_key;
    register int countdown;
    register int unused;
    register int z;
    unsigned short *w;
    unsigned v;
    int x;
    register Out *port;
    register signed char key_state;
    register signed char *state;
    if (0)
        key++; /* SHC regalloc barrier */
    if (0) {
        k++;
        k++;
    } /* SHC regalloc barrier */
    first = 0;
    down = first;
    keys = ((signed char(*)[152])g_keyboard_key_states)[g_keyboard_count];
    w = (unsigned short *)(report + 2);
    v = w[0] | ((WordPair *)w)->hi << 16;
    codes = v;
    for (i = 4; i != 0; i--, codes = codes >> 8) {
        code = codes & 255;
        if (0)
            codes = (int)k; /* SHC regalloc barrier */
        if (code > 1) {
            k = g_keyboard_ascii_table[code];
            key = &keys[k];
            bit = *key;
            bit = (1 ^ bit) & 1;
            down = k;
            if (bit)
                first = k;
            bit <<= 1;
            bit |= KEY_STATE_HELD;
            *key = bit;
        }
        if (0)
            k = (int)key; /* SHC regalloc barrier */
    }
    key = &keys[17];
    modifiers = *report;
    code = 17;
    for (i = 8; i != 0; i--, modifiers >>= 1, code++, key++) {
        if (modifiers & 1) {
            bit = *key;
            bit = (1 ^ bit) & 1;
            if (down == 0)
                down = code;
            if (bit && first == 0)
                first = code;
            bit <<= 1;
            bit |= KEY_STATE_HELD;
            *key = bit;
        }
    }
    port = &g_system_keyboard_ports[g_keyboard_count];
    repeat_key = port->last;
    port->down = down;
    port->first = first;
    x = 0;
    z = x;
    if (first) {
        port->rep = g_key_repeat_delay;
        repeat_key = first;
        port->last = first;
    } else if (down == repeat_key) {
        countdown = port->rep;
        if (countdown < 0)
            countdown++;
        else if (countdown > 0)
            countdown--;
        if (countdown != 0)
            repeat_key = z;
        else
            countdown = g_key_repeat_interval;
        port->rep = countdown;
    } else {
        port->last = z;
    }
    port->key = repeat_key;
    {
        register unsigned repeat = z;
        register unsigned last_down;
        last_down = port->lastDown;
        if (down == 0 && last_down != 0)
            repeat = last_down;
        port->shift = repeat;
    }
    port->lastDown = down;
    port->mods = *report;
    state = ((signed char(*)[152])g_keyboard_key_states)[g_keyboard_count];
    for (i = KEY_COUNT; i != 0; i--) {
        key_state = *state++;
        if (key_state != 0) {
            if (0 < key_state) {
                if (0)
                    codes = (int)x; /* SHC regalloc barrier */
                if (1 & key_state)
                    key_state = 4;
                else
                    key_state = z;
            } else
                key_state &= 127;
            state[-1] = key_state;
        }
    }
}

/* Takes one of two opposite directions away when both are held. */
int input_cancel_opposite_keys(int buttons, int last)
{
    if ((buttons & 0x30) == 0x30) {
        if (last == 30)
            buttons &= ~0x10;
        else
            buttons &= ~0x20;
    }
    if ((buttons & 0xc0) == 0xc0) {
        if (last == 28)
            buttons &= ~0x40;
        else
            buttons &= ~0x80;
    }
    return buttons;
}

int input_cancel_opposite_directions(int buttons, int last)
{
    if ((buttons & SC_PAD_UP_DOWN) == SC_PAD_UP_DOWN) {
        if (last & SC_PAD_DOWN)
            buttons &= ~SC_PAD_UP;
        else
            buttons &= ~SC_PAD_DOWN;
    }
    if ((buttons & SC_PAD_LEFT_RIGHT) == SC_PAD_LEFT_RIGHT) {
        if (last & SC_PAD_RIGHT)
            buttons &= ~SC_PAD_LEFT;
        else
            buttons &= ~SC_PAD_RIGHT;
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
        if (mask & 1)
            result |= *table;
        mask >>= 1;
        table += 1;
    } while (i);
    return result;
}

/* How many of the 2 ports are in use. */
int input_count_connected_pads(void)
{
    int i, count;
    count = 0;
    for (i = 0; i < 2; i++)
        count += g_system.kind[i] != 0;
    return count;
}

typedef struct {
    signed char x, y, r, l;
} Stick;
typedef struct {
    int key, mask;
} KeyBit;
extern unsigned short g_peripheral_button_maps[][16], g_stick_angle_steps[],
    g_stick_direction_bits[];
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
    register PdPeripheral *peripheral;
    PdPeripheral **next_peripheral = w->per;
    register int *type = w->type;
    register unsigned char *kind = w->kind;
    unsigned i;
    register unsigned flags;
    register unsigned result_flags;
    unsigned two;
    register int mapped;
    int held;
    int one;
    result_flags = 0;
    flags = w->flags;
    C98 = 0;
    for (i = 0; i < PLAYER_PORTS; i++, kind++, type++) {
        if (0)
            flags = 0; /* SHC regalloc barrier */
        pad = &w->pad[i];
        switch (i) {
        /* The four controller ports. */
        case 0:
        case 1:
        case 2:
        case 3:
            peripheral = *next_peripheral++;
            if (peripheral->id == 0 && peripheral->extend != 0 &&
                input_is_name_in_first_entry(peripheral->name))
                peripheral->id = 0x76503150;
            /* A different device was plugged in: work out what it is. */
            if (*type != peripheral->id) {
                register unsigned support;
                unsigned layout_kind;
                *type = peripheral->id;
                support = peripheral->support;
                *kind = input_identify_peripheral(peripheral->name);
                if ((*kind & KIND_MASK) == 7) {
                    layout_kind = ((support & SUPPORT_STICK) == SUPPORT_STICK) << 1 |
                                  ((support & SUPPORT_DIRECTIONS) == SUPPORT_DIRECTIONS);
                    if (layout_kind && (support & SUPPORT_ABXY) == SUPPORT_ABXY) {
                        if (layout_kind & 2)
                            *kind = 8;
                        if (support & SUPPORT_Z)
                            *kind |= KIND_HAS_Z;
                    } else {
                        *kind = 0;
                        if (0)
                            *type ^= peripheral->id; /* SHC regalloc barrier */
                        if (0) {
                        } else {
                        } /* SHC regalloc barrier */
                    }
                }
            }
            one = flags & 1;
            result_flags >>= 4;
            two = flags & 2;
            /* Turn the device state into button bits. */
            switch (*kind & KIND_MASK) {
            case SC_DEVICE_NONE:
                mapped = 0;
                *(int *)pad->stick = 0;
                if (0)
                    two++; /* SHC regalloc barrier */
                break;
            case SC_DEVICE_PAD: {
                float stick_x;
                register int buttons_on;
                register Stick *stick;
                int angle;
                register float mag;
                register float stick_y;
                register unsigned short *limits;
                register int x;
                register int y;
                register unsigned short *direction;
                int v;
                register int limit;
                v = peripheral->on;
                stick = (Stick *)pad->stick;
                buttons_on = (unsigned short)v;
                /* Triggers count as buttons, with a lower limit while already held. */
                v = peripheral->r;
                if (one) {
                    if (v > TRIGGER_KEEP) {
                        buttons_on |= BUTTON_C;
                        result_flags |= RIGHT_TRIGGER_HELD;
                    }
                } else if (v > TRIGGER_PRESS) {
                    buttons_on |= BUTTON_C;
                    result_flags |= RIGHT_TRIGGER_HELD;
                }
                stick->r = v;
                v = peripheral->l;
                if (two) {
                    if (v > TRIGGER_KEEP) {
                        buttons_on |= BUTTON_Z;
                        result_flags |= LEFT_TRIGGER_HELD;
                    }
                } else if (v > TRIGGER_PRESS) {
                    buttons_on |= BUTTON_Z;
                    result_flags |= LEFT_TRIGGER_HELD;
                }
                stick->l = v;
                x = peripheral->x1;
                y = peripheral->y1;
                stick->x = x;
                stick->y = y;
                /* The analog stick gives directions when the pad gives none. */
                if (!(buttons_on & BUTTON_DIRECTIONS) || (flags & WAS_STICK_USED)) {
                    buttons_on &= ~BUTTON_DIRECTIONS;
                    if (x || y) {
                        stick_x = x;
                        stick_y = y;
                        angle = (int)(math_atan2_turns(stick_y, stick_x) * SC_ANGLE_UNITS) & 0xffff;
                        angle = (unsigned short)angle;
                        x *= x;
                        mag = stick_y * stick_y;
                        mag += x;
                        mag = sqrtf(mag);
                    } else {
                        angle = 0;
                        mag = 0.0f;
                    }
                    if (0) {
                        mag += 0.0f;
                        mag *= 65536.0f;
                    } /* SHC regalloc barrier */
                    if (STICK_PRESS < mag || ((flags & WAS_STICK_USED) && mag > STICK_KEEP)) {
                        limits = g_stick_angle_steps;
                        direction = g_stick_direction_bits;
                        result_flags |= STICK_USED;
                        limit = *limits++;
                        while (angle > limit) {
                            limit += *limits++;
                            direction++;
                        }
                        buttons_on |= *direction;
                    }
                }
                mapped = input_map_button_bits(g_peripheral_button_maps[1], buttons_on);
                break;
            }
            case SC_DEVICE_ARCADE_STICK: {
                unsigned v;
                register unsigned buttons_on;
                v = peripheral->on;
                buttons_on = (unsigned short)v;
                mapped = input_map_button_bits(g_peripheral_button_maps[2], buttons_on);
            }
                *(int *)pad->stick = 0;
                if (0)
                    flags++; /* SHC regalloc barrier */
                break;
            case SC_DEVICE_POPN_MUSIC: {
                register int v;
                unsigned buttons_on;
                v = peripheral->on;
                buttons_on = (unsigned short)v;
                mapped = input_map_button_bits(g_peripheral_button_maps[3], buttons_on);
            }
                *(int *)pad->stick = 0;
                break;
            case SC_DEVICE_RACING: {
                register unsigned buttons_on;
                register Stick *stick;
                register int v;
                v = peripheral->on;
                stick = (Stick *)pad->stick;
                buttons_on = (unsigned short)v;
                while (0)
                    ; /* SHC regalloc barrier */
                v = peripheral->r;
                if (one) {
                    if (v > TRIGGER_KEEP) {
                        buttons_on |= BUTTON_Y;
                        result_flags |= RIGHT_TRIGGER_HELD;
                    }
                } else if (v > TRIGGER_PRESS) {
                    buttons_on |= BUTTON_C;
                    result_flags |= RIGHT_TRIGGER_HELD;
                }
                stick->r = v;
                v = peripheral->l;
                if (two) {
                    if (v > TRIGGER_KEEP) {
                        buttons_on |= BUTTON_X;
                        result_flags |= LEFT_TRIGGER_HELD;
                    }
                } else if (v > TRIGGER_PRESS) {
                    buttons_on |= BUTTON_Z;
                    result_flags |= LEFT_TRIGGER_HELD;
                }
                if (0)
                    i++; /* SHC regalloc barrier */
                stick->l = v;
                stick->x = peripheral->x1;
                stick->y = peripheral->y1;
                mapped = input_map_button_bits(g_peripheral_button_maps[1], buttons_on);
                break;
            }
            case SC_DEVICE_KEYBOARD:
                /* Up to two keyboards: collect the mapped keys and fill in the pad data. */
                if (C98 < 2) {
                    Out *k;
                    register int direction_keys;
                    int bits;
                    register signed char *keys;
                    int old;
                    register int code;
                    register int mask;
                    unsigned short *buttons;
                    register KeyBit *limits;
                    register unsigned key;
                    register unsigned filtered;
                    input_update_keyboard(peripheral->extend);
                    limits = g_keyboard_pad_key_map,
                    keys = ((signed char(*)[152])g_keyboard_key_states)[C98];
                    for (bits = 0, code = 0; code < 33; code++) {
                        key = limits->key;
                        mask = limits->mask;
                        limits++;
                        if (1 & keys[key])
                            bits |= mask;
                    }
                    k = &g_system_keyboard_ports[C98];
                    buttons = &k->buttons;
                    old = *buttons;
                    filtered = input_cancel_opposite_keys(bits, k->last);
                    *buttons = filtered;
                    if (filtered & 0x10000) {
                        peripheral->r = 128;
                        filtered |= 2048;
                    } else
                        peripheral->r = 0;
                    if (filtered & 0x20000) {
                        peripheral->l = 128;
                        filtered |= 4096;
                    } else
                        peripheral->l = 0;
                    direction_keys = filtered & ~6144;
                    old ^= filtered;
                    peripheral->on = direction_keys;
                    peripheral->press = (unsigned)old & direction_keys;
                    peripheral->release = old & ~direction_keys;
                    peripheral->old = direction_keys;
                    mapped = input_map_button_bits(g_peripheral_button_maps[5], filtered);
                    C98++;
                } else
                    mapped = 0;
                *(int *)pad->stick = 0;
                break;
            case SC_DEVICE_FISHING: {
                register int buttons_on;
                int v;
                int stick_only;
                register int x;
                int size_x;
                register unsigned y;
                register int size_y;
                register int difference;
                register Stick *stick;
                v = peripheral->on;
                stick = (Stick *)pad->stick;
                buttons_on = (unsigned short)v;
                /* Swinging the rod sideways or up and down presses X or Y. */
                x = peripheral->x2;
                difference = stick->x;
                if (g_key_repeat_delay - pad->timer > ROD_HOLD_FRAMES && (pad->last & BUTTON_Y))
                    x = difference;
                difference ^= x;
                stick->x = x;
                if (difference < 0)
                    v = 0;
                else
                    v = abs(x);
                stick_only = flags & WAS_ROD_HELD;
                if (stick_only) {
                    if (v > ROD_KEEP) {
                        buttons_on |= BUTTON_X;
                        result_flags |= ROD_HELD;
                    }
                } else if (v > ROD_PRESS) {
                    buttons_on |= BUTTON_X;
                    result_flags |= ROD_HELD;
                }
                if (0) {
                    result_flags++;
                    result_flags++;
                } /* SHC regalloc barrier */
                difference = stick->y;
                x = peripheral->y2;
                if (g_key_repeat_delay - pad->timer > ROD_HOLD_FRAMES && (pad->last & BUTTON_Z))
                    x = difference;
                difference ^= x;
                stick->y = x;
                if (difference < 0)
                    size_y = 0;
                else
                    size_y = abs(x);
                y = 0;
                if (stick_only) {
                    if (size_y > ROD_KEEP)
                        y = 1;
                } else if (size_y > ROD_PRESS)
                    y = 1;
                if (y) {
                    if (result_flags & 8) {
                        size_x = abs(stick->x);
                        if (size_x > size_y) {
                            if ((float)size_y / (float)size_x < ROD_DIAGONAL)
                                y = 0;
                        } else if ((float)size_x / (float)size_y < ROD_DIAGONAL)
                            buttons_on &= ~BUTTON_X;
                    }
                    if (y) {
                        buttons_on |= BUTTON_Y;
                        result_flags |= ROD_HELD;
                    }
                }
                v = peripheral->r;
                stick->r = v;
                if (one) {
                    if (v > TRIGGER_KEEP) {
                        buttons_on |= BUTTON_C;
                        result_flags |= RIGHT_TRIGGER_HELD;
                    }
                } else if (v > TRIGGER_PRESS) {
                    buttons_on |= BUTTON_C;
                    result_flags |= RIGHT_TRIGGER_HELD;
                }
                stick->l = 0;
                buttons_on &= ~BUTTON_Z;
                mapped = input_map_button_bits(g_peripheral_button_maps[1], buttons_on);
                break;
            }
            case SC_DEVICE_UNKNOWN: {
                register Stick *stick;
                register int v;
                stick = (Stick *)pad->stick;
                v = peripheral->r;
                if (one) {
                    if (v > TRIGGER_KEEP)
                        result_flags |= RIGHT_TRIGGER_HELD;
                } else if (v > TRIGGER_PRESS)
                    result_flags |= RIGHT_TRIGGER_HELD;
                stick->r = v;
                v = peripheral->l;
                if (two) {
                    if (v > TRIGGER_KEEP)
                        result_flags |= LEFT_TRIGGER_HELD;
                } else if (v > TRIGGER_PRESS)
                    result_flags |= LEFT_TRIGGER_HELD;
                stick->l = v;
                {
                    register int v;
                    register unsigned buttons_on;
                    v = peripheral->on;
                    buttons_on = (unsigned short)v;
                    mapped = input_map_button_bits(g_peripheral_button_maps[5], buttons_on);
                }
                *(int *)pad->stick = 0;
                if (0)
                    result_flags++; /* SHC regalloc barrier */
                break;
            }
            case SC_DEVICE_GENERIC_PAD: {
                register int buttons_on;
                float stick_x;
                register int y;
                int v;
                register Stick *stick;
                register float mag;
                register int limit;
                int angle;
                register int x;
                register unsigned short *limits;
                register unsigned short *direction;
                register float stick_y;
                v = peripheral->on;
                stick = (Stick *)pad->stick;
                buttons_on = (unsigned short)v;
                /* Unknown pads: ignore direction bits the device does not have. */
                if (!(peripheral->support & SUPPORT_DIRECTIONS))
                    buttons_on &= ~BUTTON_DIRECTIONS;
                v = peripheral->r;
                if (one) {
                    if (v > TRIGGER_KEEP) {
                        buttons_on |= BUTTON_C;
                        result_flags |= RIGHT_TRIGGER_HELD;
                    }
                } else if (v > TRIGGER_PRESS) {
                    buttons_on |= BUTTON_C;
                    result_flags |= RIGHT_TRIGGER_HELD;
                }
                stick->r = v;
                v = peripheral->l;
                if (two) {
                    if (v > TRIGGER_KEEP) {
                        buttons_on |= BUTTON_Z;
                        result_flags |= LEFT_TRIGGER_HELD;
                    }
                } else if (v > TRIGGER_PRESS) {
                    buttons_on |= BUTTON_Z;
                    result_flags |= LEFT_TRIGGER_HELD;
                }
                stick->l = v;
                x = peripheral->x1;
                y = peripheral->y1;
                stick->x = x;
                stick->y = y;
                if (!(buttons_on & BUTTON_DIRECTIONS) || (flags & WAS_STICK_USED)) {
                    buttons_on &= ~BUTTON_DIRECTIONS;
                    if (x || y) {
                        stick_x = x;
                        stick_y = y;
                        angle = (int)(math_atan2_turns(stick_y, stick_x) * SC_ANGLE_UNITS) & 0xffff;
                        angle = (unsigned short)angle;
                        x *= x;
                        mag = stick_y * stick_y;
                        mag += x;
                        mag = sqrtf(mag);
                    } else {
                        angle = 0;
                        mag = 0.0f;
                    }
                    if (STICK_PRESS < mag || ((flags & WAS_STICK_USED) && mag > STICK_KEEP)) {
                        limits = g_stick_angle_steps;
                        direction = g_stick_direction_bits;
                        result_flags |= STICK_USED;
                        limit = *limits++;
                        while (angle > limit) {
                            limit += *limits++;
                            direction++;
                        }
                        buttons_on |= *direction;
                    }
                }
                mapped = input_map_button_bits(g_peripheral_button_maps[5], buttons_on);
                break;
            }
            }
            break;
        /* Ports 1 and 2 merged. */
        case 4:
            held = w->pad[0].held | w->pad[1].held;
            mapped = input_cancel_opposite_directions(held, pad->held);
            *(int *)pad->stick = 0;
            break;
        /* All ports merged. */
        case 5:
            if (0)
                i++; /* SHC regalloc barrier */
            held = w->pad[2].held | w->pad[3].held | w->pad[4].held;
            mapped = input_cancel_opposite_directions(held, pad->held);
            *(int *)pad->stick = 0;
            break;
        }
        {
            register int push;
            register unsigned write_index;
            int limits;
            register unsigned short *row;
            unsigned old;
            int read_index;
            /* Input delay ring, then pushed, released and repeated buttons. */
            row = g_system.ring[i];
            write_index = g_system.pos;
            read_index = (write_index - g_system.delay) & DELAY_RING_MASK;
            row[read_index] = mapped;
            mapped = row[write_index];
            old = pad->last;
            pad->held = mapped;
            pad->last = mapped;
            old ^= mapped;
            push = (pad->last, mapped) & old;
            pad->released = old & ~mapped;
            pad->pushed = push;
            if (push) {
                pad->timer = g_key_repeat_delay;
                mapped = push;
            } else if (mapped) {
                limits = pad->timer;
                if (limits < 0)
                    limits++;
                else if (limits > 0)
                    limits--;
                if (limits)
                    mapped = 0;
                else
                    limits = g_key_repeat_interval;
                pad->timer = limits;
            } else {
                limits = pad->timer;
                if (limits < -1) {
                    limits++;
                    pad->timer = limits;
                }
            }
            pad->repeat = mapped;
        }
        if (i != 2 && i != 5)
            flags >>= 4;
    }
    /* Remember the analog states and advance the delay ring. */
    w->flags = result_flags;
    held = g_system.pos;
    held = (held + 1) & DELAY_RING_MASK;
    g_system.pos = held;
}

void input_set_key_repeat(int delay, int interval)
{
    if (delay == 0 || interval == 0) {
        g_key_repeat_delay = -18;
        g_key_repeat_interval = 4;
    } else {
        g_key_repeat_delay = -delay;
        g_key_repeat_interval = interval;
    }
}

int input_get_keyboard_count(void)
{
    return g_keyboard_count;
}

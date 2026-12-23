/* @unit 8c062ec0-8c063100 -round=zero -speed */

typedef struct { short s[8]; } Pad;
typedef struct { Pad pads[6]; unsigned char connected[4]; } Input;
typedef struct {
    char unk_0000[0x7878]; int pad[4]; int unk_7888, unk_788C, unk_7890, unk_7894; char unk_7898[0xe44];
} Player;
typedef struct { char unk_00[8]; int unk_08; float depth; } View;
extern unsigned g_palette_active[], g_palette_dirty_banks;
extern short g_player_ports[];
extern Input g_system;
extern Player g_fighters[];
extern struct { unsigned a : 32; } g_keyboard_player_index;
extern int  g_system_paused, g_input_frame_wraps;
extern int g_input_frame_phases[3];
extern View g_text_layout;
typedef int PaletteArg;
extern int kmSetPaletteBankData(PaletteArg, PaletteArg, unsigned *);
extern void input_read_player_buttons(Player *, int), text_reset(void), pdExecPeripheralServer(void), input_poll_peripherals(void);

/* Sends the changed palette banks to the hardware. */
void palette_flush_dirty(void)
{
    register unsigned bit;
    register int n;
    register unsigned dirty = g_palette_dirty_banks;
    register unsigned count;
    register unsigned first;
    register unsigned *pal;
    if (dirty) {
        pal = g_palette_active;
        n = 0;
        bit = 1;
        do {
            if (dirty & bit) {
                first = n;
                count = 0;
                do {
                    bit <<= 1;
                    count += 32;
                    n += 32;
                } while (dirty & bit);
                kmSetPaletteBankData(first, count, pal);
            }
            bit <<= 1;
            n += 32;
        } while (bit);
    }
}

int input_get_player_port(int player)
{
    return g_player_ports[player & 1];
}

/* Gives both players their controllers' input. */
void input_update_players(void)
{
    int i;
    Player *p;
    unsigned char *con = g_system.connected;
    for (i = 0; i < 2; i++) {
        if (g_system.connected[i] == 0)
            g_player_ports[i] = i | 0x8000;
        else
            g_player_ports[i] = i;
    }
    p = g_fighters;
    if (0) p = 0; /* SHC regalloc barrier */
    g_keyboard_player_index.a = 0;
    for (i = 0; i < 2; i++, p++) {
        register int k = g_player_ports[i];
        int *w = p->pad;
        if (k >= 0) {
            *(Pad *)w = g_system.pads[k];
            input_read_player_buttons(p, con[k]);
        } else {
            int j; int *q = w;
            for (j = 0; j < 4; j++) *q++ = 0;
            p->unk_7894 = 0;
            p->unk_7890 = 0;
            p->unk_7888 = 0;
        }
    }
}

void input_frame_update(void)
{
    int *a, *b, *c;
    int n, two;
    palette_flush_dirty();
    if (!g_system_paused) {
        two = 2; a = g_input_frame_phases;
        b = &g_input_frame_phases[1];
        c = &g_input_frame_phases[2];
        n = *a; n++;
        switch (n) {
        case 1:
            *a = n;
            *b = two;
            *c = 0;
            break;
        case 2:
            *a = n;
            *b = 0;
            *c = 1;
            break;
        case 3:
            *a = 0;
            *b = 1;
            *c = two;
            g_input_frame_wraps++;
            break;
        }
    }
    g_text_layout.depth = 2000.0002f;
    g_text_layout.unk_08 = 0;
    text_reset();
    pdExecPeripheralServer();
    input_poll_peripherals();
    input_update_players();
    g_palette_dirty_banks = 0;
}

/* @unit 8c062ec0-8c063100 -round=zero -speed */
/* Reads the pads once a frame and hands them to the two players; also sends changed palettes. */

typedef struct {
    short s[8];
} Pad;
typedef struct {
    Pad pads[6];
    unsigned char connected[4];
} Input;
typedef struct {
    char unk_0000[0x7878];
    int pad[4];
    int buttons_held, unk_788C, buttons_pressed, buttons_released;
    char unk_7898[0xe44];
} Player;
typedef struct {
    char unk_00[8];
    int unk_08;
    float depth;
} View;
extern unsigned g_palette_active[], g_palette_dirty_banks;
extern short g_player_ports[];
extern Input g_system;
extern Player g_fighters[];
extern struct {
    unsigned a : 32;
} g_keyboard_player_index;
extern int g_system_paused, g_input_frame_wraps;
extern int g_input_frame_phases[3];
extern View g_text_layout;
typedef int PaletteArg;
extern int kmSetPaletteBankData(PaletteArg, PaletteArg, unsigned *);
extern void input_read_player_buttons(Player *, int), text_reset(void),
    pdExecPeripheralServer(void), input_poll_peripherals(void);

/* Sends the changed palette banks to the hardware. */
void palette_flush_dirty(void)
{
    register unsigned bit;
    register int bank;
    register unsigned dirty = g_palette_dirty_banks;
    register unsigned count;
    register unsigned first;
    register unsigned *palette;
    if (dirty) {
        palette = g_palette_active;
        bank = 0;
        bit = 1;
        do {
            if (dirty & bit) {
                first = bank;
                count = 0;
                do {
                    bit <<= 1;
                    count += 32;
                    bank += 32;
                } while (dirty & bit);
                kmSetPaletteBankData(first, count, palette);
            }
            bit <<= 1;
            bank += 32;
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
    Player *player;
    unsigned char *con = g_system.connected;
    for (i = 0; i < 2; i++) {
        if (g_system.connected[i] == 0)
            g_player_ports[i] = i | 0x8000;
        else
            g_player_ports[i] = i;
    }
    player = g_fighters;
    if (0)
        player = 0; /* SHC regalloc barrier */
    g_keyboard_player_index.a = 0;
    for (i = 0; i < 2; i++, player++) {
        register int k = g_player_ports[i];
        int *w = player->pad;
        if (k >= 0) {
            *(Pad *)w = g_system.pads[k];
            input_read_player_buttons(player, con[k]);
        } else {
            int j;
            int *word = w;
            for (j = 0; j < 4; j++)
                *word++ = 0;
            player->buttons_released = 0;
            player->buttons_pressed = 0;
            player->buttons_held = 0;
        }
    }
}

void input_frame_update(void)
{
    int *phase, *on_second, *on_third;
    int next_phase, two;
    palette_flush_dirty();
    if (!g_system_paused) {
        two = 2;
        phase = g_input_frame_phases;
        on_second = &g_input_frame_phases[1];
        on_third = &g_input_frame_phases[2];
        next_phase = *phase;
        next_phase++;
        switch (next_phase) {
        case 1:
            *phase = next_phase;
            *on_second = two;
            *on_third = 0;
            break;
        case 2:
            *phase = next_phase;
            *on_second = 0;
            *on_third = 1;
            break;
        case 3:
            *phase = 0;
            *on_second = 1;
            *on_third = two;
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

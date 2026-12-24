/* @unit 8c031420-8c031800 @fill NOP:00 -round=zero -speed */
/* Entry of the game: starts the hardware, runs the main loop and handles the vertical blank. */
#include "game/fighter.h"

#define CABLE_TV_60HZ 0 /* syCblCheck() */
#define CABLE_VGA 1
#define CABLE_TV_50HZ 2

extern System g_system;
extern Fighter g_fighters[2];
extern Camera g_camera_state;
extern GameState g_match;
extern Pvr g_render_state;
extern int g_draw_scene_args[];
extern int _mp_SemaphoreAddress;
extern int g_common_data_buffer;
extern int g_work_ram;
typedef struct {
    char data[0x78f800];
    char tail;
} Arena;
extern void game_init_system(void);
extern void game_reset_display_counters(System *sys);
extern void render_set_camera_matrix(int *p);
extern int game_update_frame(void);
extern void render_draw_scene(int *p);
extern void njSetBorderColor(int color);
extern void fade_update(void);
extern void kmRender(void);
extern void kmFlipFrameBuffer(void);
extern void input_frame_update(void);
extern void render_shutdown_display(void);
extern void system_shutdown_hardware(void);
extern void syBtExit(void);
extern int syCblCheck(void);
extern void system_init_hardware(int mode, int a, int b);
extern int syMalloc_default_malloc(int size);
extern void syCfgInit(int p);
extern void syCfgGetLanguage(int *p);
extern void render_init_display(int p);
extern void kmSetAutoSortMode(int mode);
extern void srand(int n);
extern void njSetVSyncFunction(void (*f)(void));
extern void input_init(void);
extern void text_load_fonts(void);
extern void kanji_build_twiddle_table(void);
extern void kanji_reserve_textures(void);
extern void file_work_init(void);
extern void file_queue_clear(void);
extern void archive_init(void);
extern void menu_window_clear_all(void);
extern void game_init_state(void);
extern void game_init_settings(void);
extern void mode_change_to_setup(void);
extern void camera_reset(void);
extern void vmu_init(void);
extern void vmu_lcd_clear_buffer(void);
extern void option_init_pages(void);
extern void kmSetColorClampValue(Argb max, Argb min);
extern void sound_update(void);
extern void sdSysServer(void);
void game_vblank_handler(void);

void game_exit_to_system(void);
int game_main(void)
{
    Fighter *unused_fighter1, *unused_fighter2;
    GameState *game;

    _mp_SemaphoreAddress |= 0xa0000000;
    game_init_system();

    for (;;) {
        render_set_camera_matrix(&g_camera_state.view_matrix);
        if (game_update_frame() < 0)
            break;
        render_draw_scene(g_draw_scene_args);
        njSetBorderColor(0);
        fade_update();
        kmRender();
        kmFlipFrameBuffer();
        input_frame_update();
        g_match.gamepad_pressed = g_fighters[0].gamepad_pressed | g_fighters[1].gamepad_pressed;
        g_match.gamepad_held = g_fighters[0].gamepad_held | g_fighters[1].gamepad_held;
        g_match.gamepad_repeat = g_fighters[0].gamepad_repeat | g_fighters[1].gamepad_repeat;
        g_match.unk_0018 = g_fighters[0].unk_787C | g_fighters[1].unk_787C;
    }
    game_exit_to_system();
}

void game_init_system(void)
{
    int cable = syCblCheck();
    int work;

    g_system.unk_00A0 = g_system.unk_00A4 = 0;
    switch (cable) {
    case CABLE_VGA:
        g_system.unk_00A0 = 1;
        system_init_hardware(1, 4, 1);
        g_render_state.screen_scale_x = 1.0f;
        g_render_state.screen_scale_y = 1.0f;
        break;
    case CABLE_TV_60HZ:
    default:
        system_init_hardware(48, 4, 1);
        g_render_state.screen_scale_x = 1.0f;
        g_render_state.screen_scale_y = 0.92f;
        break;
    case CABLE_TV_50HZ:
        g_system.unk_00A4 = 1;
        system_init_hardware(50, 4, 1);
        g_render_state.screen_scale_x = 1.0f;
        g_render_state.screen_scale_y = 1.1f;
        break;
    }
    work = syMalloc_default_malloc(0xbcbfa0);
    g_common_data_buffer = work;
    g_work_ram = work + 0x1dac00;
    syCfgInit(g_work_ram + 0x9ed3a0);
    syCfgGetLanguage(&g_system.language);
    render_init_display((int)&((Arena *)g_work_ram)->tail);
    kmSetAutoSortMode(1);
    njSetBorderColor(0);
    srand(0);
    njSetVSyncFunction(game_vblank_handler);
    game_reset_display_counters(&g_system);
    input_init();
    g_system.unk_036A = 0;
    text_load_fonts();
    kanji_build_twiddle_table();
    kanji_reserve_textures();
    file_work_init();
    file_queue_clear();
    archive_init();
    menu_window_clear_all();
    game_init_state();
    game_init_settings();
    mode_change_to_setup();
    camera_reset();
    vmu_init();
    vmu_lcd_clear_buffer();
    option_init_pages();
}

void game_vblank_handler(void)
{
    System *sys = &g_system;

    sys->vblank_count++;
    sys->vblank_odd = sys->vblank_count ^ 1;
    kmSetColorClampValue(sys->clamp_max, sys->clamp_min);
    if (sys->sound_ready) {
        sound_update();
        sdSysServer();
    }
}

void game_exit_to_system(void)
{
    render_shutdown_display();
    system_shutdown_hardware();
    syBtExit();
}

void game_reset_display_counters(System *sys)
{
    sys->unk_0470 = 0;
    sys->unk_0474 = 0;
    sys->vblank_count = 0;
    sys->vblank_odd = sys->vblank_count ^ 1;
}

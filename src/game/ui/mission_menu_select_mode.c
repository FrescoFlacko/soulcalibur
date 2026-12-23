/* @unit 8c057540-8c0575c0 -round=zero -speed */
extern int g_mode_work;
extern void menu_window_close(void);
extern void sound_play_se(int, int, int, int);

void mission_menu_select_move(void)
{
    menu_window_close();
    g_mode_work = 2;
    if (0) /* SHC regalloc barrier */
        sound_play_se(3, 37, 0, 5);
}

void mission_menu_select_gallery(void)
{
    menu_window_close();
    g_mode_work = 3;
    sound_play_se(3, 37, 0, 5);
}

void mission_menu_select_character(void)
{
    menu_window_close();
    g_mode_work = 4;
    sound_play_se(3, 37, 0, 5);
}

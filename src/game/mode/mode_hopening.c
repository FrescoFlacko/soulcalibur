/* @unit 8c033640-8c033860 -round=zero -speed */
/* Mode HOPENING, the opening, and the start of its theater version. */
#include "game/fighter.h"
#include "game/sc_gameplay_defs.h"

extern System g_system;
extern Fighter g_fighters[2];
extern float g_start_prompt_text;
extern unsigned char g_start_prompt_texts[];
#define SET_SYS_MODE(n)                                   \
    {                                                     \
        int mode = (n);                                   \
        sys->start_prompt = mode;                         \
        g_start_prompt_text = g_start_prompt_texts[mode]; \
    }
#define SET_MODE(n)                                       \
    {                                                     \
        int mode = (n);                                   \
        g_system.unk_00F4 = mode;                         \
        g_start_prompt_text = g_start_prompt_texts[mode]; \
    }

extern int g_mode_work[2];
extern void battle_reset_fighters(void);
extern void pose_overlay_clear();
extern void pose_clear_limb_goals();
extern void effect_set_pool_active();
extern void showcase_unlock_pad(void);
extern void opening_init(void);
extern void mode_change();
extern void sound_play_announcer();
extern int opening_update(void);
extern void menu_prepare_title(void);

void mode_hopening_init(void)
{
    Fighter *first;
    Fighter *second;
    System *sys;
    battle_reset_fighters();
    second = &g_fighters[1];
    first = &g_fighters[0];
    first->look_mode = (second->look_mode = 0);
    first->pose_blend_source = (second->pose_blend_source = 0);
    pose_overlay_clear(first);
    pose_overlay_clear(second);
    pose_clear_limb_goals(first);
    pose_clear_limb_goals(second);
    effect_set_pool_active(0);
    first->tumble_matrix = (second->tumble_matrix = 0);
    sys = &g_system;
    sys->face_detail = 1;
    showcase_unlock_pad();
    {
        int mode = -1;
        sys->start_prompt = mode;
        g_start_prompt_text = *(mode + g_start_prompt_texts);
    };
    sys->unk_01EC = 2;
    opening_init();
    mode_change(SC_MODE_OPENING);
}

#define PROMPT_FRAME 10
#define TITLE_CALL_FRAME 60
#define ANNOUNCE_OPENING 56

void mode_hopening_update(void)
{
    System *sys = &g_system;

    if (sys->mode_time > PROMPT_FRAME) {
        SET_SYS_MODE(2);
        sys->unk_01EC = 0;
    }
    if (sys->mode_time == TITLE_CALL_FRAME)
        sound_play_announcer(ANNOUNCE_OPENING);
    if (opening_update()) {
        menu_prepare_title();
        mode_change(SC_MODE_TITLE_INIT);
    }
}

void mode_openingwatch_init(void)
{
    unsigned short no_look;
    Fighter *first;
    Fighter *second;
    battle_reset_fighters();
    second = &g_fighters[1];
    first = &g_fighters[0];
    no_look = 0;
    first->look_mode = (second->look_mode = no_look);
    first->rounds_since_entry = 0;
    first->pose_blend_source = (second->pose_blend_source = 0);
    pose_overlay_clear(first);
    pose_overlay_clear(second);
    pose_clear_limb_goals(first);
    pose_clear_limb_goals(second);
    effect_set_pool_active(0);
    first->tumble_matrix = (second->tumble_matrix = 0);
    g_mode_work[0] = first->control_type;
    g_mode_work[1] = second->control_type;
    showcase_unlock_pad();
    {
        int mode = -1;
        g_system.start_prompt = mode;
        g_start_prompt_text = *(mode + g_start_prompt_texts);
    };
    opening_init();
    mode_change(SC_MODE_OPENING_THEATER);
}

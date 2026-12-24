/* Named constants for menus, drawing, effects, sound and the opening.
 *
 * The constants the whole game shares (modes, rules, scenes, characters, stages, pad buttons) are in
 * sc_gameplay_defs.h, which this file includes. A few numbers have a name in both files because they are used for
 * different things: the middle of the screen (SC_SCREEN_CENTER_*) is also the middle of the view (SC_VIEW_CENTER_*).
 * The PowerVR section below says which of its words have a second name there.
 *
 * Only #defines: no types and no enums, because the width of a type changes what SHC generates.
 * Hardware addresses are not here on purpose: tools/dc_gcc_prepare.py has to see those in the .c file itself. */
#ifndef SC_UI_DEFS_H
#define SC_UI_DEFS_H

#include "game/sc_gameplay_defs.h"

/* ---- Costumes ---- */
#define SC_COSTUME_EXTRA 2 /* the third costume, which has to be unlocked */

/* ---- Pad buttons the menus add to sc_gameplay_defs.h ----
 * C and Z are only on the arcade stick, L and R only on the pad: menus accept one or the other. */
#define SC_PAD_C 0x0010
#define SC_PAD_Z 0x0080

#define SC_PAD_CANCEL SC_PAD_B
#define SC_PAD_DECIDE 0x0240 /* A or X */
#define SC_PAD_PAGE_LEFT 0x0014 /* L or C */
#define SC_PAD_PAGE_RIGHT 0x0088 /* R or Z */
#define SC_PAD_FACE 0x0360 /* A, B, X and Y */
#define SC_PAD_BUTTONS 0x03FC /* all but Start and the directions */

/* ---- Controllers: input_identify_peripheral(), in the order of g_peripheral_names ---- */
#define SC_DEVICE_NONE 0
#define SC_DEVICE_PAD 1
#define SC_DEVICE_ARCADE_STICK 2
#define SC_DEVICE_POPN_MUSIC 3
#define SC_DEVICE_RACING 4
#define SC_DEVICE_KEYBOARD 5
#define SC_DEVICE_FISHING 6
#define SC_DEVICE_UNKNOWN 7
#define SC_DEVICE_GENERIC_PAD 8 /* unknown name, but it has a stick, triggers and buttons */
#define SC_DEVICE_KIND_MASK 63
#define SC_DEVICE_STICK_LAYOUT 0x80 /* uses the arcade stick's button layouts */

/* ---- Sound effects: sound_play_se(bank, number, pitch, voice) ---- */
#define SC_SE_BANK_WEAPON 4 /* notes of the MIDI driver, not one-shot samples */

#define SC_SE_ENTER 16 /* a player joins the character select, or a display area is picked */
#define SC_SE_CURSOR_2P 36 /* option screens use it when a value changes */
#define SC_SE_DECIDE_2P 38
#define SC_SE_MISSION_START 39
#define SC_SE_MISSION_NOTICE 44
#define SC_SE_WINDOW_OPEN 47
#define SC_SE_WINDOW_CLOSE 48
#define SC_SE_CANCEL 49
#define SC_SE_REFUSED 50

#define SC_SE_VOICE_ANY -1 /* no fixed voice: take a free one */
#define SC_SE_VOICE_CURSOR_1P 3 /* menu sounds cut off the last one of their kind */
#define SC_SE_VOICE_CURSOR_2P 4
#define SC_SE_VOICE_DECIDE_1P 5
#define SC_SE_VOICE_DECIDE_2P 6

/* ---- Music: bgm_play() ---- */
#define SC_BGM_SELECT 33
#define SC_BGM_OPENING_1 43
#define SC_BGM_OPENING_2 44
#define SC_BGM_OPENING_3 45
#define SC_BGM_UNLOCK_NOTICE 48
#define SC_BGM_GALLERY_SLIDESHOW 50
#define SC_BGM_MISSION 52
#define SC_BGM_OPENING_CAST 53

/* ---- Volume groups: sound_set_volume_level() ---- */
#define SC_VOLUME_MASTER 0
#define SC_VOLUME_MIDI 1
#define SC_VOLUME_STREAM 2
#define SC_VOLUME_EFFECTS 3
#define SC_VOLUME_SHOT 4

/* ---- Screen fades: fade_start(), fade_set_level(). The CLAMP ones use the colour clamp, the others a box. ---- */
#define SC_FADE_NONE 0
#define SC_FADE_CLAMP_TO_BLACK 2
#define SC_FADE_CLAMP_FROM_WHITE 3
#define SC_FADE_CLAMP_TO_WHITE 4

/* ---- Menu windows (menu_window.c) ---- */
#define SC_WINDOW_FREE 0
#define SC_WINDOW_OPENING 1
#define SC_WINDOW_ACTIVE 2
#define SC_WINDOW_IN_CHILD 3 /* a child window has the input */
#define SC_WINDOW_CLOSING 4
#define SC_WINDOW_HIDING 5 /* shrinks while a child opens in its place */
#define SC_WINDOW_HIDDEN 6

/* what an entry of a menu window does */
#define SC_ITEM_END 0
#define SC_ITEM_OPEN_WINDOW 1
#define SC_ITEM_CLOSE_WINDOW 2
#define SC_ITEM_NUMBER 3
#define SC_ITEM_CHOICE 4
#define SC_ITEM_SETTING 6
#define SC_ITEM_CALL 7

/* ---- Save screen (save_state.c): g_system.state ---- */
#define SC_SAVE_FIND_CARD 0
#define SC_SAVE_NO_CARD 1
#define SC_SAVE_LOADING 2
#define SC_SAVE_LOADED 3
#define SC_SAVE_LOAD_FAILED 4
#define SC_SAVE_NO_FILE 5
#define SC_SAVE_SAVING 6
#define SC_SAVE_SAVED 7
#define SC_SAVE_SKIPPED 8 /* still no card on the second try */
#define SC_SAVE_SAVE_FAILED 9
#define SC_SAVE_CLOSING 10
#define SC_SAVE_DONE 11
#define SC_SAVE_WAIT 12

/* ---- Unlock notice (unlock_notice.c) ---- */
#define SC_UNLOCK_CHARACTER 0
#define SC_UNLOCK_STAGE 1
#define SC_UNLOCK_COSTUME 2
#define SC_UNLOCK_EXHIBITION 4
#define SC_UNLOCK_FEATURE 5

/* What the arcade mode or a loaded file gives: a character number, or one of these with a number. */
#define SC_REWARD_ID 0x0FFF /* mask of the number */
#define SC_REWARD_FEATURE 0x4000
#define SC_REWARD_STAGE 0x8000

/* ---- Mission mode: g_mode_work.state, in the order of g_mission_state_table ---- */
#define SC_MISSION_STATE_POPUP_WAIT 0
#define SC_MISSION_STATE_POPUP_MENU 1
#define SC_MISSION_STATE_MOVE_CURSOR 2
#define SC_MISSION_STATE_GOTO_GALLERY 3
#define SC_MISSION_STATE_GOTO_SELECT 4
#define SC_MISSION_STATE_SELECT 5
#define SC_MISSION_STATE_SCROLL_MAP 6
#define SC_MISSION_STATE_START_BATTLE 7
#define SC_MISSION_STATE_QUIT_TO_TITLE 8
#define SC_MISSION_STATE_SAVE 9
#define SC_MISSION_STATE_CHAOS_GATE 10
#define SC_MISSION_STATE_FAREWELL 11
#define SC_MISSION_STATE_ENDING 12

/* ---- Ranking tables: ranking_find_rank(), ranking_insert_score() ---- */
#define SC_RANKING_ARCADE 0
#define SC_RANKING_UNUSED 1
#define SC_RANKING_TIME_ATTACK 2
#define SC_RANKING_SURVIVAL 3
#define SC_RANKING_EXTRA_SURVIVAL 4

/* The ranking screens show the tables in their own order: g_ranking_state.board */
#define SC_BOARD_SURVIVAL 0
#define SC_BOARD_EXTRA_SURVIVAL 1
#define SC_BOARD_ARCADE 2
#define SC_BOARD_TIME_ATTACK 3

/* ---- Tasks (task_pool.c, task_run_all.c) ----
 * The kinds, the first argument of task_create(), are SC_TASK_KIND_* in sc_gameplay_defs.h. */

/* task->state: what happens while task->wait counts down */
#define SC_TASK_RUNS 0 /* runs every frame */
#define SC_TASK_WAITS 1 /* runs after the time is over */
#define SC_TASK_RUNS_FOR_TIME 2 /* runs until the time is over, then ends */
#define SC_TASK_WAITS_DRAWN 3 /* draws, but runs only after the time is over */

/* task_destroy() */
#define SC_TASK_END 0
#define SC_TASK_END_TREE 1 /* with the tasks under it */
#define SC_TASK_END_CHILDREN 3 /* only the tasks under it */

/* ---- Items of the main menu: the result of menu_update_main() ---- */
#define SC_MENU_NOTHING 0
#define SC_MENU_ARCADE 1
#define SC_MENU_VERSUS 2
#define SC_MENU_TEAM_BATTLE 3
#define SC_MENU_TIME_ATTACK 4
#define SC_MENU_TIME_ATTACK_2 5 /* starts the same mode */
#define SC_MENU_SURVIVAL 6
#define SC_MENU_EXTRA_SURVIVAL 7
#define SC_MENU_MISSION 8
#define SC_MENU_GALLERY 9
#define SC_MENU_BATTLE_THEATER 10
#define SC_MENU_EXHIBITION 11
#define SC_MENU_OPENING 12
#define SC_MENU_ENDINGS 13
#define SC_MENU_PROFILES 14
#define SC_MENU_PRACTICE 15
#define SC_MENU_MOTION_MONITOR 16
#define SC_MENU_OPTIONS 17
#define SC_MENU_CONFIRMING 18 /* the choice is being shown */
#define SC_MENU_CONFIRMED 19

/* ---- Pause view: g_system.pause_view ---- */
#define SC_PAUSE_VIEW_STILL 0
#define SC_PAUSE_VIEW_HOLD 1 /* runs while a button is held */
#define SC_PAUSE_VIEW_SLOW 2 /* one frame in eight */
#define SC_PAUSE_VIEW_RUNNING 3

/* ---- Transfer to or from a memory card; negative after an error ---- */
#define SC_TRANSFER_BUSY 2
#define SC_TRANSFER_DONE 3

/* ---- Features that can be unlocked: the id with SC_UNLOCK_FEATURE and SC_REWARD_FEATURE ---- */
#define SC_FEATURE_EXTRA_SURVIVAL 1
#define SC_FEATURE_PROFILES 2
#define SC_FEATURE_OPENING_DIRECTION 3
#define SC_FEATURE_WEAPON_SELECT 4
#define SC_FEATURE_METAL_MODE 5

/* ---- Art gallery: g_mode_work.state, in the order of g_gallery_state_table ---- */
#define SC_GALLERY_CATEGORY_LIST 1
#define SC_GALLERY_CARD_LIST 2
#define SC_GALLERY_CARD_VIEW 3
#define SC_GALLERY_UNLOCK_MESSAGE 4
#define SC_GALLERY_SLIDESHOW 5
#define SC_GALLERY_COLLECTION_DATA 6

/* ---- Character select: g_mode_work.screen_kind ---- */
#define SC_SELECT_SINGLE 0
#define SC_SELECT_VERSUS 1
#define SC_SELECT_TEAM 2
#define SC_SELECT_OPENING 3 /* the cast of the opening */

/* ---- Cast of the opening: g_opening_cast_type ---- */
#define SC_OPENING_CAST_DEFAULT 0
#define SC_OPENING_CAST_EMPTY 1
#define SC_OPENING_CAST_SAVED 2

/* ---- Rows of the ranking boards ---- */
#define SC_RANKING_ROW_SLIDING 0
#define SC_RANKING_ROW_IN_PLACE 2

/* ---- Text and icons ---- */
#define SC_ALIGN_LEFT 0 /* menu_message_init() */
#define SC_ALIGN_CENTER 1
#define SC_ALIGN_RIGHT 2
#define SC_ICON_ALPHA 0 /* the blending of mission_draw_icon() */
#define SC_ICON_SHADE 1
#define SC_ICON_ADD 2

/* ---- Sound streams: stream->state ---- */
#define SC_STREAM_FREE 0
#define SC_STREAM_ALLOCATED 1
#define SC_STREAM_OPEN 2
#define SC_STREAM_PLAYING 3
#define SC_STREAM_STOPPED 5
#define SC_STREAM_ENDED 6 /* everything has been played */

/* ---- PowerVR parameter words ----
 * For menus, the HUD, effects and the opening. The stages mostly use the SC_PVR_* words of sc_gameplay_defs.h, and
 * these are the same words under both names:
 *   SC_BLEND_ALPHA, _ADD, _OPAQUE   SC_PVR_BLEND_ALPHA, _ADD, _OPAQUE
 *   SC_PCW_SPRITE, _SPRITE_PAIR     SC_PVR_TA_SPRITE, SC_PVR_TA_SPRITE_STRIPS_2
 *   SC_ISP_DEPTH_GEQUAL             SC_PVR_ISP_NEAREST
 *   SC_ISP_SPRITE_GEQUAL            SC_PVR_ISP_SPRITE
 *   SC_TCW_ADDRESS                  SC_PVR_TEXTURE_ADDRESS */
#define SC_TA_VERTEX 0xE0000000
#define SC_TA_VERTEX_END 0xF0000000 /* the last vertex of a strip */

/* Blend bits of a drawing mode (source factor, target factor). */
#define SC_BLEND_ALPHA 0x94000000 /* source alpha, one minus source alpha */
#define SC_BLEND_ADD 0x84000000 /* source alpha, one: light */
#ifndef SC_BLEND_OPAQUE
#define SC_BLEND_OPAQUE 0x20000000 /* one, zero */
#endif
#ifndef SC_BLEND_SHADE
#define SC_BLEND_SHADE 0x0C000000 /* zero, one minus source colour: darkens */
#endif

/* Header words of a strip. */
#ifndef SC_CACHE_LINE
#define SC_CACHE_LINE 32 /* bytes */
#endif
#ifndef SC_PCW_COLOR_STRIP
#define SC_PCW_COLOR_STRIP 0x80880002 /* smooth colours, no texture */
#endif
#ifndef SC_PCW_COLOR_STRIP_CLIPPED
#define SC_PCW_COLOR_STRIP_CLIPPED 0x808A0002 /* the same inside the clip rectangle */
#endif
#ifndef SC_PCW_TEXTURE_STRIP
#define SC_PCW_TEXTURE_STRIP 0x8288000A /* smooth colours and a texture */
#endif
#ifndef SC_PCW_SPRITE
#define SC_PCW_SPRITE 0xA0800009 /* textured rectangle */
#endif
#ifndef SC_PCW_SPRITE_PAIR
#define SC_PCW_SPRITE_PAIR 0xA0840009 /* the same, stored in strips of two */
#endif
#ifndef SC_PCW_SPRITE_PAIR_TRANSLUCENT
#define SC_PCW_SPRITE_PAIR_TRANSLUCENT 0xA2840009 /* the same in the translucent list */
#endif
#ifndef SC_PCW_SPRITE_OFFSET_COLOR
#define SC_PCW_SPRITE_OFFSET_COLOR 0xA084000D /* strips of two with an added colour */
#endif
#ifndef SC_ISP_DEPTH_GREATER
#define SC_ISP_DEPTH_GREATER 0x88000000 /* draw what is nearer */
#endif
#ifndef SC_ISP_DEPTH_GEQUAL
#define SC_ISP_DEPTH_GEQUAL 0xC8000000 /* draw what is nearer or as near */
#endif
#ifndef SC_ISP_DEPTH_ALWAYS
#define SC_ISP_DEPTH_ALWAYS 0xE8000000 /* draw whatever the depth */
#endif
#ifndef SC_ISP_SPRITE_GREATER
#define SC_ISP_SPRITE_GREATER 0x82400000 /* textured sprite, nearer only */
#endif
#ifndef SC_ISP_SPRITE_GEQUAL
#define SC_ISP_SPRITE_GEQUAL 0xCA400000 /* textured sprite, nearer or as near */
#endif
#ifndef SC_ISP_SPRITE_NO_DEPTH_WRITE
#define SC_ISP_SPRITE_NO_DEPTH_WRITE 0x8E400000 /* textured sprite that hides nothing behind it */
#endif
#ifndef SC_TSP_ALPHA_COLOR
#define SC_TSP_ALPHA_COLOR 0x949000C0 /* plain colour, blended by its alpha */
#endif
#ifndef SC_TSP_OPAQUE_COLOR
#define SC_TSP_OPAQUE_COLOR 0x20800000 /* plain colour, opaque */
#endif
#ifndef SC_TCW_PALETTE_4BIT
#define SC_TCW_PALETTE_4BIT 0x28000000 /* texture of 4-bit palette indices */
#endif
#ifndef SC_TCW_ADDRESS
#define SC_TCW_ADDRESS 0x1FFFFF /* the texture address, in units of 8 bytes */
#endif

/* Drawing lists: the index into g_vertex_buffer_desc. */
#ifndef SC_LIST_OPAQUE
#define SC_LIST_OPAQUE 0
#endif
#ifndef SC_LIST_TRANSLUCENT
#define SC_LIST_TRANSLUCENT 2
#endif

/* ---- Textures and palettes ---- */
#ifndef SC_TEXTURE_PALETTE_4BIT
#define SC_TEXTURE_PALETTE_4BIT 0x500 /* 16 colours, twiddled */
#endif
#ifndef SC_TEXTURE_PALETTE_8BIT
#define SC_TEXTURE_PALETTE_8BIT 0x700 /* 256 colours, twiddled */
#endif
#ifndef SC_TEXTURE_TWIDDLED_1555
#define SC_TEXTURE_TWIDDLED_1555 0x100 /* 1 bit of alpha */
#endif
#ifndef SC_TEXTURE_TWIDDLED_4444
#define SC_TEXTURE_TWIDDLED_4444 0x102 /* 4 bits of alpha */
#endif
#ifndef SC_TEXTURE_TWIDDLED_YUV
#define SC_TEXTURE_TWIDDLED_YUV 0x103
#endif
#ifndef SC_TEXTURE_YUV
#define SC_TEXTURE_YUV 0x903 /* YUV 4:2:2 in rows, for photographs and drawings */
#endif
#ifndef SC_PALETTE_OPAQUE
#define SC_PALETTE_OPAQUE 0x18000 /* palette_load() sets bit 15 of every colour but 0 */
#endif

/* ---- Colours: alpha, red, green, blue ----
 * SC_COLOR_BLACK is a colour to draw with; SC_COLOR_OPAQUE is the same number used as a mask or an alpha part. */
#ifndef SC_COLOR_BLACK
#define SC_COLOR_BLACK 0xFF000000
#endif
#ifndef SC_COLOR_LIGHT_GREY
#define SC_COLOR_LIGHT_GREY 0xFFE0E0E0
#endif
#ifndef SC_COLOR_GREY
#define SC_COLOR_GREY 0xFFD0D0D0
#endif
#ifndef SC_COLOR_OPAQUE
#define SC_COLOR_OPAQUE 0xFF000000 /* only the alpha byte, to combine with a colour */
#endif
#ifndef SC_COLOR_MAX
#define SC_COLOR_MAX 255 /* a full alpha, red, green or blue part */
#endif
#ifndef SC_COLOR_MAX_F
#define SC_COLOR_MAX_F 255.0f
#endif

/* ---- Screen ---- */
#ifndef SC_SCREEN_WIDTH
#define SC_SCREEN_WIDTH 640
#endif
#ifndef SC_SCREEN_HEIGHT
#define SC_SCREEN_HEIGHT 480
#endif
#ifndef SC_SCREEN_WIDTH_F
#define SC_SCREEN_WIDTH_F 640.0f
#endif
#ifndef SC_SCREEN_HEIGHT_F
#define SC_SCREEN_HEIGHT_F 480.0f
#endif
#ifndef SC_SCREEN_CENTER_X
#define SC_SCREEN_CENTER_X 320.0f
#endif
#ifndef SC_SCREEN_CENTER_Y
#define SC_SCREEN_CENTER_Y 240.0f
#endif
#ifndef SC_WINDOW_DEPTH_FRONT
#define SC_WINDOW_DEPTH_FRONT 2100.0f /* menu_window_update(): in front of a running match */
#endif

/* ---- Units ---- */
#ifndef SC_BONE_POSITION_ONE
#define SC_BONE_POSITION_ONE 16000.0f /* 1.0 in the bone positions of a model file */
#endif
#ifndef SC_RECORD_MAX
#define SC_RECORD_MAX 9999 /* the records stop counting here */
#endif
#ifndef SC_OPENING_SCENE_FRAMES
#define SC_OPENING_SCENE_FRAMES 355 /* how long a character scene of the opening waits */
#endif

#endif

#ifndef SC_GAMEPLAY_DEFS_H
#define SC_GAMEPLAY_DEFS_H

/* Names for the numbers the fight code uses.
   Only #define: an enum could change the integer types SHC sees and so the code it writes. */

/* System modes. g_system.mode, the row of g_mode_table. The even row of a pair sets the mode up, the odd row
   runs it each frame. */
#define SC_MODE_GAME_INIT 0 /* the match */
#define SC_MODE_GAME 1
#define SC_MODE_SELECT_INIT 2 /* empty handlers */
#define SC_MODE_SELECT 3
#define SC_MODE_SETUP_INIT 4 /* boot set-up */
#define SC_MODE_SETUP 5
#define SC_MODE_TITLE_LOGO_INIT 6
#define SC_MODE_TITLE_LOGO 7
#define SC_MODE_TITLE_INIT 8
#define SC_MODE_TITLE 9
#define SC_MODE_GAME_START_INIT 10 /* the main menu */
#define SC_MODE_GAME_START 11
#define SC_MODE_GAME_OVER_INIT 12
#define SC_MODE_GAME_OVER 13
#define SC_MODE_CHARACTER_SELECT_INIT 14
#define SC_MODE_CHARACTER_SELECT 15
#define SC_MODE_DATA_READ_INIT 16 /* loads fighters and stage */
#define SC_MODE_DATA_READ 17
#define SC_MODE_NAMCO_LOGO_INIT 18
#define SC_MODE_NAMCO_LOGO 19
#define SC_MODE_DEMO_INIT 20 /* attract fights */
#define SC_MODE_DEMO 21
#define SC_MODE_ENBU_INIT 22 /* weapon exhibition */
#define SC_MODE_ENBU 23
#define SC_MODE_RANKING_INIT 24
#define SC_MODE_RANKING 25
#define SC_MODE_NOTICE_INIT 26
#define SC_MODE_NOTICE 27
#define SC_MODE_STAGE_MONITOR_INIT 28
#define SC_MODE_STAGE_MONITOR 29
#define SC_MODE_AUTOLOAD_INIT 30
#define SC_MODE_AUTOLOAD 31
#define SC_MODE_AUTOSAVE_INIT 32
#define SC_MODE_AUTOSAVE 33
#define SC_MODE_INFORMATION_INIT 34
#define SC_MODE_INFORMATION 35
#define SC_MODE_ENDING_INIT 36
#define SC_MODE_ENDING 37
#define SC_MODE_RESULT_INIT 38
#define SC_MODE_RESULT 39
#define SC_MODE_RESET_INIT 40
#define SC_MODE_RESET 41
#define SC_MODE_ENDING_THEATER_INIT 42
#define SC_MODE_ENDING_THEATER 43
#define SC_MODE_ENBU_THEATER_INIT 44
#define SC_MODE_ENBU_THEATER 45
#define SC_MODE_OPENING_THEATER_INIT 46
#define SC_MODE_OPENING_THEATER 47
#define SC_MODE_OPTION_INIT 48
#define SC_MODE_OPTION 49
#define SC_MODE_COMING_SOON_INIT 50
#define SC_MODE_COMING_SOON 51
#define SC_MODE_RELEASE_INIT 52 /* frees everything, then enters the return mode */
#define SC_MODE_RELEASE 53
#define SC_MODE_COMMAND_DEMO_INIT 54
#define SC_MODE_COMMAND_DEMO 55
#define SC_MODE_FIGHTER_TEST_INIT 56
#define SC_MODE_FIGHTER_TEST 57
#define SC_MODE_FONT_TEST_INIT 58
#define SC_MODE_FONT_TEST 59
#define SC_MODE_GALLERY_INIT 60
#define SC_MODE_GALLERY 61
#define SC_MODE_MISSION_INIT 62
#define SC_MODE_MISSION 63
#define SC_MODE_OPENING_INIT 70
#define SC_MODE_OPENING 71
#define SC_MODE_VIEW_TEST_INIT 72
#define SC_MODE_VIEW_TEST 73

/* Match scenes. g_match.scene, the step a match is in. 19 is what the unused demo kind 2 would
   play, and no code found so far sets 20. */
#define SC_SCENE_READY 0 /* round call */
#define SC_SCENE_FIGHT 1
#define SC_SCENE_CONTINUE 2
#define SC_SCENE_GAME_OVER 3
#define SC_SCENE_INTRO_BOTH 4
#define SC_SCENE_INTRO_NEW_FIGHTER 5
#define SC_SCENE_CHALLENGER 6 /* a second player joined */
#define SC_SCENE_RELOAD_FIGHTERS 8
#define SC_SCENE_INTRO_RIVAL 9
#define SC_SCENE_INTRO_INFERNO 10
#define SC_SCENE_INFERNO_DEFEAT 12
#define SC_SCENE_MODE_CLEAR 13
#define SC_SCENE_ENBU 14
#define SC_SCENE_PROFILE 15
#define SC_SCENE_NAME_ENTRY 16
#define SC_SCENE_DEMO_FIGHT 17
#define SC_SCENE_DEMO_SHOWCASE 18
#define SC_SCENE_DEMO_KIND_2 19
#define SC_SCENE_HELD_POSE 20 /* fighters look straight ahead; their motion is not blended */
#define SC_SCENE_CHALLENGER_IN_REPLAY 21
#define SC_SCENE_KO 22
#define SC_SCENE_REPLAY 23
#define SC_SCENE_RESULT 24
#define SC_SCENE_CHALLENGER_AFTER_KO 25

/* Match rules. g_match.rule: which game the player picked. */
#define SC_RULE_NONE 0
#define SC_RULE_ARCADE 1
#define SC_RULE_TIME_ATTACK 2
#define SC_RULE_VERSUS 3
#define SC_RULE_SURVIVAL 4
#define SC_RULE_EXTRA_SURVIVAL 5
#define SC_RULE_PRACTICE 6
#define SC_RULE_TEAM_BATTLE 7
#define SC_RULE_MISSION 8
#define SC_RULE_MOTION_MONITOR 9
#define SC_RULE_DEMO_BATTLE 10
#define SC_RULE_EXHIBITION_THEATER 11
#define SC_RULE_BATTLE_THEATER 12
#define SC_RULE_CHARACTER_PROFILES 13
#define SC_RULE_ENDING_THEATER 14
#define SC_RULE_OPENING_DIRECTION 15

/* Characters. Used by character, style (whose moves are used) and selected_character. */
#define SC_CHAR_RANDOM 0
#define SC_CHAR_MITSURUGI 1
#define SC_CHAR_SEUNG_MINA 2
#define SC_CHAR_TAKI 3
#define SC_CHAR_MAXI 4
#define SC_CHAR_VOLDO 5
#define SC_CHAR_SOPHITIA 6
#define SC_CHAR_SIEGFRIED 7
#define SC_CHAR_ROCK 8
#define SC_CHAR_HWANG 9
#define SC_CHAR_ARTHUR 10
#define SC_CHAR_IVY 11
#define SC_CHAR_KILIK 12
#define SC_CHAR_XIANGHUA 13
#define SC_CHAR_LIZARDMAN 14
#define SC_CHAR_YOSHIMITSU 15
#define SC_CHAR_EDGE_MASTER 16 /* borrows another character's style */
#define SC_CHAR_NIGHTMARE 17
#define SC_CHAR_ASTAROTH 18
#define SC_CHAR_INFERNO 19 /* borrows another character's style */
#define SC_CHAR_CERVANTES 20
#define SC_CHAR_MAXI_TWO_NUNCHAKU 21 /* Maxi with a nunchaku in each hand */

/* Stages. g_match.stage_id, the row of g_stage_data_table. Ids 23 and 25 are more Kunpaetku Shrine rows, 24 a
   second Palgaea Shrine. */
#define SC_STAGE_DEBUG 0
#define SC_STAGE_TAKAMATSU_CASTLE 1
#define SC_STAGE_HOKO_TEMPLE 2
#define SC_STAGE_HARBOR_OF_SOULS 3
#define SC_STAGE_MONEY_PIT 4
#define SC_STAGE_EURYDICE_SHRINE 5
#define SC_STAGE_OSTRHEINSBURG_CASTLE 6
#define SC_STAGE_PROVING_GROUNDS 7
#define SC_STAGE_SILK_ROAD_RUINS 8
#define SC_STAGE_CITY_OF_WATER 9
#define SC_STAGE_PALGAEA_SHRINE 10
#define SC_STAGE_EMPERORS_GARDEN 11
#define SC_STAGE_WATER_LABYRINTH 12
#define SC_STAGE_COLOSSEUM 13
#define SC_STAGE_CHAOS 14
#define SC_STAGE_VALENTINE_MANSION 15
#define SC_STAGE_TAKAMATSU_CASTLE_WINTER 16
#define SC_STAGE_SILK_ROAD_RUINS_NIGHT 17
#define SC_STAGE_KUNPAETKU_SHRINE 18
#define SC_STAGE_EMPERORS_GARDEN_AUTUMN 19
#define SC_STAGE_PROVING_GROUNDS_TWILIGHT 20
#define SC_STAGE_ADRIAN 21
#define SC_STAGE_MAZE_OF_THE_DEAD 22
#define SC_STAGE_KUNPAETKU_SHRINE_2 23

/* Stage rows. g_match.stage_base_index, the row of g_stage_variant_table. Rows 0 to 15 equal the stage id;
   these three do not. */
#define SC_STAGE_ROW_ADRIAN 16
#define SC_STAGE_ROW_MAZE_OF_THE_DEAD 17
#define SC_STAGE_ROW_KUNPAETKU_SHRINE 18

/* Pad buttons. As the pad reports them (GamePad.held and .pressed). Fighter.buttons_held and .buttons_pressed
   keep the directions and Start. */
#define SC_PAD_START 0x8000
#define SC_PAD_UP 0x2000
#define SC_PAD_DOWN 0x1000
#define SC_PAD_LEFT 0x0800
#define SC_PAD_RIGHT 0x0400
#define SC_PAD_X 0x0200
#define SC_PAD_Y 0x0100
#define SC_PAD_A 0x0040
#define SC_PAD_B 0x0020
#define SC_PAD_R 0x0008
#define SC_PAD_L 0x0004
#define SC_PAD_LEFT_RIGHT 0x0C00
#define SC_PAD_UP_DOWN 0x3000
#define SC_PAD_UP_RIGHT 0x2400
#define SC_PAD_UP_LEFT 0x2800
#define SC_PAD_DOWN_RIGHT 0x1400
#define SC_PAD_DOWN_LEFT 0x1800
#define SC_PAD_DIRECTIONS 0x3C00
#define SC_PAD_SOFT_RESET 0x0360 /* A+B+X+Y; with Start it resets the game */

/* Fight buttons. In Fighter.buttons_held and .buttons_pressed, after the player's button layout is applied. */
#define SC_BTN_HORIZONTAL 0x0200 /* A in the move lists */
#define SC_BTN_VERTICAL 0x0100 /* B in the move lists */
#define SC_BTN_KICK 0x0080 /* K in the move lists */
#define SC_BTN_GUARD 0x0040 /* G in the move lists */
#define SC_BTN_ATTACKS 0x0380
#define SC_BTN_ALL 0x03C0

/* Who controls a fighter. Fighter.control_type. */
#define SC_CONTROL_HUMAN 0
#define SC_CONTROL_CPU 1
#define SC_CONTROL_NONE 2 /* no player on this side */

/* Play kinds. g_system.play_kind. */
#define SC_PLAY_ATTRACT 0
#define SC_PLAY_IN_GAME 1
#define SC_PLAY_MATCH_OVER 2
#define SC_PLAY_SELECT 3
#define SC_PLAY_OPTION 4
#define SC_PLAY_MENU 5

/* Demo kinds. g_system.demo_kind. */
#define SC_DEMO_ENBU (-1)
#define SC_DEMO_NONE 0
#define SC_DEMO_BATTLE 1

/* Where leaving a match goes. g_system.exit_target. */
#define SC_EXIT_TO_SELECT 0
#define SC_EXIT_TO_MISSION 1

/* Camera modes. g_camera_state.mode, dispatched by camera_update(). */
#define SC_CAM_ROUND_INTRO 0
#define SC_CAM_BATTLE 2
#define SC_CAM_HOLD 3
#define SC_CAM_FOLLOW_BOTH 5
#define SC_CAM_FOLLOW_1P 6
#define SC_CAM_FOLLOW_2P 7
#define SC_CAM_EYES_1P 8 /* seen by the fighter */
#define SC_CAM_EYES_2P 9
#define SC_CAM_POSE_SHOT 10
#define SC_CAM_CONTINUE 11
#define SC_CAM_JOIN 14
#define SC_CAM_FREE_LOOK 16
#define SC_CAM_FREE_LOOK_SMOOTH 17
#define SC_CAM_THROW_SHOT 18
#define SC_CAM_DEMO_TRACK 20
#define SC_CAM_WIDE_LIMIT 22 /* only raises max_distance */
#define SC_CAM_MANUAL 23 /* another function moves the camera */
#define SC_CAM_OFF 24

/* Reactions. Fighter.reaction, from move_get_reaction_type(). */
#define SC_REACTION_LAUNCHED (-1) /* in the air or thrown */
#define SC_REACTION_NONE 0
#define SC_REACTION_HIT 1
#define SC_REACTION_GUARD 2
#define SC_REACTION_IMPACT_3 3 /* one of the two guard impact reactions */
#define SC_REACTION_IMPACT_4 4 /* the other one */
#define SC_REACTION_LYING 7

/* Attack phases. Fighter.attack_phase. */
#define SC_ATTACK_RECOVERY (-1)
#define SC_ATTACK_IDLE 0
#define SC_ATTACK_STARTUP 1
#define SC_ATTACK_ACTIVE 2

/* Ring-out phases. Fighter.ringout_phase, run by fighter_ringout_update(). */
#define SC_RINGOUT_NONE 0
#define SC_RINGOUT_TEETERING 1
#define SC_RINGOUT_FALLING 2
#define SC_RINGOUT_TUMBLING 3
#define SC_RINGOUT_EDGE_CATCH 4
#define SC_RINGOUT_FALL_MOVE 5
#define SC_RINGOUT_LANDED 6

/* How a fighter lost the round. Fighter.defeat_kind. */
#define SC_DEFEAT_NONE 0
#define SC_DEFEAT_KO 1
#define SC_DEFEAT_RING_OUT 3
#define SC_DEFEAT_TIME_UP 4
#define SC_DEFEAT_GIVE_UP 6

/* Round results. g_match.round_result, the row of g_round_result_text_table. */
#define SC_RESULT_NONE 0
#define SC_RESULT_KO 1
#define SC_RESULT_PERFECT 2
#define SC_RESULT_RING_OUT 3
#define SC_RESULT_TIME_UP 4
#define SC_RESULT_MISSION_CLEAR 5
#define SC_RESULT_GIVE_UP 6
#define SC_RESULT_DOUBLE_KO 7
#define SC_RESULT_DOUBLE_RING_OUT 8
#define SC_RESULT_DRAW 9 /* time up with equal life */

/* Battle outcomes. g_match.battle_outcome. */
#define SC_OUTCOME_NONE 0
#define SC_OUTCOME_VERSUS_DECIDED 1
#define SC_OUTCOME_PLAYER_WON 2
#define SC_OUTCOME_PLAYER_LOST 3
#define SC_OUTCOME_MODE_CLEARED 4

/* Hit sectors. Fighter.hit_sector: where the opponent stands, seen from this fighter. */
#define SC_SECTOR_FRONT 0
#define SC_SECTOR_RIGHT 1
#define SC_SECTOR_LEFT 2
#define SC_SECTOR_BACK 3

/* Throw roles. Fighter.throw_role. */
#define SC_THROW_VICTIM (-1)
#define SC_THROW_NONE 0
#define SC_THROW_ATTACKER 1
#define SC_THROW_ENDED 2

/* Counter hits. Fighter.counter_kind and g_match.forced_counter_type. */
#define SC_COUNTER_NONE (-1)
#define SC_COUNTER_ATTACK 0 /* hit during an attack */
#define SC_COUNTER_RUN 1 /* hit while running */
#define SC_COUNTER_BACKDASH 2 /* hit while dashing back */

/* Soul Charge states. Fighter.charge_state. From AURA_RISE on, the fighter has the charged aura. */
#define SC_CHARGE_IDLE 0
#define SC_CHARGE_WINDUP 1
#define SC_CHARGE_CHARGING 2
#define SC_CHARGE_RELEASED 3
#define SC_CHARGE_CLEARED 5
#define SC_CHARGE_AURA_RISE 6
#define SC_CHARGE_AURA_FADE 7
#define SC_CHARGE_AURA_HOLD 8
#define SC_CHARGE_END 9

/* Hit rules of an attack. Bits of the attack code (Fighter.attack_code and .incoming_attack_code). */
#define SC_HITS_STANDING 0x01
#define SC_HITS_CROUCHING 0x02
#define SC_HITS_LYING 0x04
#define SC_HITS_GUARD_STANDING 0x08 /* a standing guard stops it */
#define SC_HITS_GUARD_CROUCHING 0x10 /* a crouching guard stops it */
#define SC_HITS_AIRBORNE 0x40
#define SC_HITS_ACTIVE_ONLY 0x80 /* not outside the active frames; used by catches */

/* How the weapon swings. Bits of Fighter.attack_swing. A horizontal swing also hits a fighter who stepped aside. */
#define SC_SWING_HORIZONTAL_A 0x01
#define SC_SWING_HORIZONTAL_B 0x02 /* the other way round */
#define SC_SWING_VERTICAL_A 0x04
#define SC_SWING_VERTICAL_B 0x08
#define SC_SWING_STRAIGHT 0x10
#define SC_SWING_HORIZONTAL 0x03
#define SC_SWING_VERTICAL 0x0C
#define SC_SWING_NARROW 0x1C /* vertical or straight */

/* Attack codes. The whole code of the usual attack heights, named after the practice display. GROUND: also hits
   a lying fighter. NO_AIR: misses in the air. */
#define SC_HEIGHT_HIGH 73
#define SC_HEIGHT_HIGH_UNBLOCKABLE 65
#define SC_HEIGHT_HIGH_GROUND 109
#define SC_HEIGHT_HIGH_UNBLOCKABLE_GROUND 101
#define SC_HEIGHT_MID 75
#define SC_HEIGHT_MID_UNBLOCKABLE 67
#define SC_HEIGHT_MID_GROUND 111
#define SC_HEIGHT_MID_UNBLOCKABLE_GROUND 71
#define SC_HEIGHT_MID_UNBLOCKABLE_GROUND_2 103
#define SC_HEIGHT_SPECIAL_MID 91
#define SC_HEIGHT_SPECIAL_MID_NO_AIR 27
#define SC_HEIGHT_SPECIAL_MID_GROUND 127
#define SC_HEIGHT_SPECIAL_MID_GROUND_2 95
#define SC_HEIGHT_LOW 83
#define SC_HEIGHT_LOW_NO_AIR 19
#define SC_HEIGHT_LOW_UNBLOCKABLE 3
#define SC_HEIGHT_LOW_UNBLOCKABLE_GROUND 39
#define SC_HEIGHT_LOW_GROUND 119
#define SC_HEIGHT_LOW_GROUND_NO_AIR 55
#define SC_HEIGHT_GROUND_ONLY 36
#define SC_HEIGHT_HIGH_CATCH 129
#define SC_HEIGHT_HIGH_CATCH_2 193
#define SC_HEIGHT_LOW_CATCH 130

/* Mission conditions. g_match.mission_condition: the special rule of a Mission Battle. */
#define SC_MISSION_NONE 0
#define SC_MISSION_LOW_LIFE_SPEED 1
#define SC_MISSION_QUICKSAND 2
#define SC_MISSION_WIND 3
#define SC_MISSION_POISON 4
#define SC_MISSION_LIFE_REGEN 5
#define SC_MISSION_POISON_SPEED 6
#define SC_MISSION_POISON_GROUND 7
#define SC_MISSION_POISON_QUICKSAND 8
#define SC_MISSION_DOWN_IS_DEATH 9
#define SC_MISSION_HIT_LIMIT 10
#define SC_MISSION_ATTACK_HEIGHT 11
#define SC_MISSION_AIR_HITS_ONLY 12
#define SC_MISSION_INVISIBLE_BODY 13
#define SC_MISSION_RATS 14
#define SC_MISSION_ENEMY_WAVE 15
#define SC_MISSION_EXPLOSIVE_EDGE 16
#define SC_MISSION_CONTINUE_BET 17
#define SC_MISSION_KNOCKBACK 18
#define SC_MISSION_FORCED_COUNTER 19
#define SC_MISSION_CIRCLE_ENEMY 20 /* walk all the way round the enemy */
#define SC_MISSION_RUN_ATTACK 21
#define SC_MISSION_CHARGE_ATTACK 22
#define SC_MISSION_FOUR_THROWS 23
#define SC_MISSION_UNBLOCKABLE 24
#define SC_MISSION_GUARD_IMPACT 25
#define SC_MISSION_LIFE_STEAL 26
#define SC_MISSION_SLIPPERY_FLOOR 27
#define SC_MISSION_EDGE_WIND 28
#define SC_MISSION_KNOCKBACK_WIND 29
#define SC_MISSION_LIFE_STEAL_POISON 30
#define SC_MISSION_SHIFTING_WIND 31
#define SC_MISSION_INVISIBLE_WEAPON 32
#define SC_MISSION_POISON_CHARGE_HEAL 33
#define SC_MISSION_CHARGE_SPEED 34
#define SC_MISSION_WAVERING_SPEED 35
#define SC_MISSION_COUNTER_ATTACK_LEVEL 36
#define SC_MISSION_EDGE_KNOCKBACK 37

/* Motion script commands. Run by motion_run_op(). The numbers missing here do nothing or are not understood yet. */
#define SC_OP_CROUCH_ON 0x8001
#define SC_OP_CROUCH_OFF 0x8002
#define SC_OP_AIRBORNE_ON 0x8003
#define SC_OP_AIRBORNE_OFF 0x8004
#define SC_OP_LYING_ON 0x8005
#define SC_OP_LYING_OFF 0x8006
#define SC_OP_LOOK_ON 0x8009
#define SC_OP_LOOK_OFF 0x800A
#define SC_OP_GUARD_ON 0x800B
#define SC_OP_GUARD_OFF 0x800C
#define SC_OP_LAUNCH_FORWARD 0x800F
#define SC_OP_LAUNCH_BACKWARD 0x8010
#define SC_OP_STOP_AND_LAND 0x8011
#define SC_OP_STOP 0x8012
#define SC_OP_SET_SPEED 0x8013
#define SC_OP_FREEZE_SPEED 0x8014
#define SC_OP_RESTORE_SPEED 0x8015
#define SC_OP_REVERSE_SPEED 0x8016
#define SC_OP_PLAY_FORWARD 0x8017
#define SC_OP_PLAY_BACKWARD 0x8018
#define SC_OP_FIT_SPEED_TO_STUN 0x8019
#define SC_OP_NEXT_START_FRAME 0x801A
#define SC_OP_NEXT_START_HERE 0x801B
#define SC_OP_NEXT_START_MIRRORED 0x801C
#define SC_OP_CONTINUE_MOTION 0x801D
#define SC_OP_CONTINUE_MOTION_HERE 0x801E
#define SC_OP_TURN 0x801F
#define SC_OP_DOWN_TIME_MINUS_1 0x8020
#define SC_OP_DOWN_TIME_MINUS_2 0x8021
#define SC_OP_DOWN_TIME_CLEAR 0x8022
#define SC_OP_STUN_TIME_MINUS_1 0x8023
#define SC_OP_STUN_TIME_MINUS_6 0x8024
#define SC_OP_STUN_TIME_CLEAR 0x8025
#define SC_OP_OVERLAY_START 0x8028
#define SC_OP_HIT_OPPONENT_8_8 0x8029 /* deals eight eighths of the attack's damage */
#define SC_OP_HIT_OPPONENT_4_8 0x802A
#define SC_OP_HIT_OPPONENT_2_8 0x802B
#define SC_OP_HIT_OPPONENT_1_8 0x802C
#define SC_OP_HIT_SELF_8_8 0x802D
#define SC_OP_HIT_SELF_4_8 0x802E
#define SC_OP_HIT_SELF_2_8 0x802F
#define SC_OP_HIT_SELF_1_8 0x8030
#define SC_OP_CLEAR_INPUT_HISTORY 0x8031
#define SC_OP_STUN_FROM_ATTACK 0x8032
#define SC_OP_TRAIL_SET_TIME 0x8033
#define SC_OP_OVERLAY_FADE 0x8034
#define SC_OP_CLEAR_LIMB_GOALS 0x8035
#define SC_OP_SET_HOMING 0x8036
#define SC_OP_OPEN_CANCEL_WINDOW 0x8037
#define SC_OP_HOLD_DISTANCE_STEP 0x8039
#define SC_OP_TRACK_SCALE 0x803A
#define SC_OP_FOLLOW_HEADER 0x803B
#define SC_OP_NEXT_MOVE 0x803C
#define SC_OP_TRAIL_START_STYLED 0x803D
#define SC_OP_TURN_OFFSET 0x803F
#define SC_OP_CONTACT_SPOT 0x8040
#define SC_OP_CAN_FALL_OFF_ON 0x8041
#define SC_OP_CAN_FALL_OFF_OFF 0x8042
#define SC_OP_MOVE_VELOCITY 0x8043
#define SC_OP_NEXT_MOVE_IN_RING 0x8044
#define SC_OP_EXPRESSION 0x8045
#define SC_OP_TARGET_SPEED 0x8046
#define SC_OP_OPPONENT_START_MOVE 0x8047
#define SC_OP_TRACKABILITY 0x8048
#define SC_OP_TRACK_BONUS 0x8049
#define SC_OP_CLEAR_BUFFERED_MOVE 0x804A
#define SC_OP_CONTINUE_FROM_FRAME 0x804B
#define SC_OP_GUARD_IMPACT_ON 0x804C
#define SC_OP_GUARD_IMPACT_OFF 0x804D
#define SC_OP_RUNNING_ON 0x804E
#define SC_OP_RUNNING_OFF 0x804F
#define SC_OP_BACKDASH_ON 0x8050
#define SC_OP_BACKDASH_OFF 0x8051
#define SC_OP_LOCK_GUARD_HEIGHT 0x8052
#define SC_OP_AIR_FLAG 0x8053
#define SC_OP_LYING_SIDE_PLUS 0x8054
#define SC_OP_LYING_SIDE_MINUS 0x8055
#define SC_OP_KATAR_ANGLES 0x8056
#define SC_OP_KATAR_SPIN 0x8057
#define SC_OP_WHIP_EXTEND 0x8058
#define SC_OP_WEAPON_PARTS 0x8059
#define SC_OP_WEAPON_BURST 0x805A
#define SC_OP_MOVE_STANCE_RULE 0x805B
#define SC_OP_ATTACK_STANCE_RULE 0x805C
#define SC_OP_OPPONENT_ADD_STUN 0x805D
#define SC_OP_OPPONENT_ADD_DAMAGE 0x805E
#define SC_OP_FACE_OPPONENT 0x805F
#define SC_OP_TRAIL_START_COLOR 0x8060
#define SC_OP_KILL_EFFECTS 0x8061
#define SC_OP_TRAIL_NEXT_STYLE 0x8062
#define SC_OP_TRAIL_CURRENT_STYLE 0x8063
#define SC_OP_LIMB_FLAMES 0x8064
#define SC_OP_GUARD_POINT 0x8065
#define SC_OP_TRAIL_MASK 0x8066
#define SC_OP_ATTACK_SOUND_VARIANT 0x8069
#define SC_OP_VISIBLE_PARTS 0x806A
#define SC_OP_HIDE_FIGHTER 0x806B
#define SC_OP_PLAY_SOUND 0x807A
#define SC_OP_CAMERA_SHAKE_Y 0x807B
#define SC_OP_CAMERA_SHAKE_X 0x807C
#define SC_OP_CAMERA_SHAKE_Z 0x807D
#define SC_OP_GROUND_BURST 0x807E
#define SC_OP_DUST_BODY 0x807F
#define SC_OP_DUST_BOTH_FEET 0x8080
#define SC_OP_CONTACT_FLASH 0x8081
#define SC_OP_FLASH_LIGHT 0x8082
#define SC_OP_SCREEN_DIM_START 0x8083
#define SC_OP_SCREEN_DIM_END 0x8084
#define SC_OP_FIRST_HIT_SHAKE 0x8085
#define SC_OP_SECOND_HIT_SHAKE 0x8086
#define SC_OP_ATTACK_SOUND 0x8088
#define SC_OP_FOOT_PINS 0x8089
#define SC_OP_STEP_SOUND 0x808A
#define SC_OP_STEP_SOUND_2 0x808B
#define SC_OP_STEP_PIN_1 0x808C /* pins a foot and plays the step sound */
#define SC_OP_STEP_PIN_2 0x808D
#define SC_OP_STEP_PIN_1_DUST 0x808E
#define SC_OP_STEP_PIN_2_DUST 0x808F
#define SC_OP_DUST_FOOT_1 0x8090
#define SC_OP_DUST_FOOT_2 0x8091
#define SC_OP_COUNTER_CLEAR 0x8092
#define SC_OP_COUNTER_ADD 0x8093
#define SC_OP_COUNTER_SET 0x8094
#define SC_OP_ANGLE_FROM_LYING 0x8095
#define SC_OP_HOLD_NEXT_MOVE 0x8096
#define SC_OP_THROW_CAMERA 0x8099
#define SC_OP_USE_ALTERNATE_NEXT_MOVE 0x809B
#define SC_OP_CAMERA_FOLLOW_RATE 0x809C
#define SC_OP_CAMERA_FOLLOW_RATE_2 0x809D
#define SC_OP_OPPONENT_IMPACT_MOVE 0x809E
#define SC_OP_BODY_FLAMES 0x809F
#define SC_OP_AURA_LINES 0x80A0
#define SC_OP_END_MOTION 0x80A1 /* only valid as a move number; as a command it logs an error */
#define SC_OP_MOVE_VARIATION 0x80A3
#define SC_OP_JOINT_SPARKS 0x80A4
#define SC_OP_AURA_MOTES 0x80A5
#define SC_OP_START_FALL 0x80A6
#define SC_OP_CONTACT_HIT_EFFECT 0x80A7
#define SC_OP_RINGOUT_RESET 0x80A9
#define SC_OP_EIGHT_WAY_RUN 0x80AA
#define SC_OP_STEP_DUST_1 0x80AB
#define SC_OP_STEP_DUST_2 0x80AC
#define SC_OP_STEP_DUST_BOTH 0x80AD
#define SC_OP_STOMP_BURST 0x80AE
#define SC_OP_STOMP_DUST 0x80AF
#define SC_OP_NEXT_MOVE_ON_COUNTER 0x80B0
#define SC_OP_THROW_END 0x80B1
#define SC_OP_CAMERA_MODE 0x80B2
#define SC_OP_LIFE_RECOVERY 0x80B3
#define SC_OP_SKIP_CANCEL_RULES 0x80B4
#define SC_OP_PUSH_CLOTH 0x80B5
#define SC_OP_CHARGE_BEGIN 0x80B6
#define SC_OP_CHARGE_WINDOW 0x80B7
#define SC_OP_CHARGE_RATE 0x80B8
#define SC_OP_TRAIL_POWER 0x80BB
#define SC_OP_NEXT_MOVE_ON_HIT 0x80BC
#define SC_OP_NEXT_MOVE_ON_GUARD 0x80BD
#define SC_OP_SET_FORM 0x80C0
#define SC_OP_CHARGE_STATE 0x80C4
#define SC_OP_PUSH_MODE 0x80C6
#define SC_OP_DRIFT_PICTURE_A 0x80C7
#define SC_OP_DRIFT_PICTURE_B 0x80C8
#define SC_OP_CHARGE_AURA 0x80C9
#define SC_OP_WIN_QUOTE 0x80CA

/* Move script conditions. Tested by script_test_conditions(); a move is allowed only when all of its conditions
   hold. FOE is the opponent. Unlisted numbers are not understood yet. */
#define SC_COND_ALWAYS 0
#define SC_COND_ON_GROUND 1
#define SC_COND_FOE_STANDING 2
#define SC_COND_FOE_CROUCHING 3
#define SC_COND_FOE_LYING 4
#define SC_COND_FOE_NOT_LYING 5
#define SC_COND_FOE_AIRBORNE 6
#define SC_COND_FOE_NOT_AIRBORNE 7
#define SC_COND_CLOSER_THAN 8
#define SC_COND_FARTHER_THAN 9
#define SC_COND_FOE_NOT_AHEAD 10
#define SC_COND_FOE_ON_LEFT 11
#define SC_COND_FOE_ON_RIGHT 12
#define SC_COND_SECTOR_FRONT 13
#define SC_COND_SECTOR_LEFT 14
#define SC_COND_SECTOR_RIGHT 15
#define SC_COND_SECTOR_BACK 16
#define SC_COND_FOE_SECTOR_FRONT 17
#define SC_COND_FOE_SECTOR_LEFT 18
#define SC_COND_FOE_SECTOR_RIGHT 19
#define SC_COND_FOE_SECTOR_BACK 20
#define SC_COND_PLAYING_FORWARD 21
#define SC_COND_PLAYING_BACKWARD 22
#define SC_COND_ATTACK_LANDED 23
#define SC_COND_ATTACK_PENDING 24
#define SC_COND_IN_RECOVERY 25
#define SC_COND_FOE_COUNTER_FLAGS 26
#define SC_COND_FOE_ATTACKING 27
#define SC_COND_FOE_NOT_ATTACKING 28
#define SC_COND_FOE_ATTACKING_STANDING 29
#define SC_COND_FOE_ATTACKING_CROUCHING 30
#define SC_COND_STANDING_AT_FOE_FRONT 31
#define SC_COND_STANDING_AT_FOE_BACK 32
#define SC_COND_STANDING_AT_FOE_LEFT 33
#define SC_COND_STANDING_AT_FOE_RIGHT 34
#define SC_COND_CROUCHING_AT_FOE_FRONT 35
#define SC_COND_CROUCHING_AT_FOE_BACK 36
#define SC_COND_CROUCHING_AT_FOE_LEFT 37
#define SC_COND_CROUCHING_AT_FOE_RIGHT 38
#define SC_COND_AT_FOE_FRONT 39
#define SC_COND_AT_FOE_BACK 40
#define SC_COND_AT_FOE_LEFT 41
#define SC_COND_AT_FOE_RIGHT 42
#define SC_COND_DOWN_TIME_OVER 53
#define SC_COND_STUN_TIME_OVER 54
#define SC_COND_COMMAND_INPUT 55
#define SC_COND_COMMAND_INPUT_STRICT 56
#define SC_COND_WON_ROUND 57
#define SC_COND_LOST_ROUND 58
#define SC_COND_ON_LEFT_SIDE 59
#define SC_COND_ON_RIGHT_SIDE 60
#define SC_COND_ON_LEFT_SIDE_TURNED 61
#define SC_COND_ON_RIGHT_SIDE_TURNED 62
#define SC_COND_LANDS_WITHIN 63
#define SC_COND_FOE_MOVE_NUMBER 66
#define SC_COND_ROUND_NUMBER 69
#define SC_COND_STUN_TIME_AT_MOST 70
#define SC_COND_FACING_SIDE_0 73
#define SC_COND_FACING_SIDE_1 74
#define SC_COND_MOTION_ID 75
#define SC_COND_MOVE_DELAYED 76
#define SC_COND_MOVE_DELAYED_IN_REACTION 77
#define SC_COND_MOVE_DELAYED_GUARDING 78
#define SC_COND_MOVE_READY 79
#define SC_COND_MOVE_READY_IN_REACTION 80
#define SC_COND_MOVE_READY_NOT_GUARDING 81
#define SC_COND_FRAMES_LEFT_AT_MOST 82
#define SC_COND_ROLL_QUADRANT 83
#define SC_COND_ROLL_NOT_MINUS 84
#define SC_COND_ROLL_NOT_PLUS 85
#define SC_COND_PITCH_QUADRANT 86
#define SC_COND_PITCH_NOT_MINUS 87
#define SC_COND_PITCH_NOT_PLUS 88
#define SC_COND_COUNTER_IS 89
#define SC_COND_COUNTER_AT_LEAST 90
#define SC_COND_COUNTER_AT_MOST 91
#define SC_COND_FOE_SWING_IS 92
#define SC_COND_FOE_SWING_HAS 93
#define SC_COND_FOE_LIMBS_ARE 94
#define SC_COND_FOE_LIMBS_HAVE 95
#define SC_COND_FOE_ATTACK_CODE_IS 96
#define SC_COND_FOE_ATTACK_CODE_HAS 97
#define SC_COND_SET_CANCEL 101
#define SC_COND_RIVAL_INTRO_HUMAN 102
#define SC_COND_RIVAL_INTRO_CPU 103
#define SC_COND_STYLE_IS 104
#define SC_COND_FOE_STYLE_IS 105
#define SC_COND_LYING 106
#define SC_COND_NOT_LYING 107
#define SC_COND_LYING_SIDE_PLUS 108
#define SC_COND_NOT_LYING_SIDE_PLUS 109
#define SC_COND_LYING_SIDE_MINUS 110
#define SC_COND_NOT_LYING_SIDE_MINUS 111
#define SC_COND_AIR_FLAGS 112
#define SC_COND_NO_AIR_FLAGS 113
#define SC_COND_FOE_LYING_SIDE_PLUS 118
#define SC_COND_FOE_NOT_LYING_SIDE_PLUS 119
#define SC_COND_FOE_LYING_SIDE_MINUS 120
#define SC_COND_FOE_NOT_LYING_SIDE_MINUS 121
#define SC_COND_FOE_AIR_FLAGS 122
#define SC_COND_FOE_NO_AIR_FLAGS 123
#define SC_COND_RUNNING 130
#define SC_COND_NOT_RUNNING 131
#define SC_COND_BACKDASHING 132
#define SC_COND_NOT_BACKDASHING 133
#define SC_COND_RUNNING_AND_BACKDASHING 134
#define SC_COND_NOT_RUNNING_AND_BACKDASHING 135
#define SC_COND_FOE_RUNNING 138
#define SC_COND_FOE_NOT_RUNNING 139
#define SC_COND_FOE_BACKDASHING 140
#define SC_COND_FOE_NOT_BACKDASHING 141
#define SC_COND_FOE_RUNNING_AND_BACKDASHING 142
#define SC_COND_FOE_NOT_RUNNING_AND_BACKDASHING 143
#define SC_COND_WHIP_EXTENDED 144
#define SC_COND_WHIP_NOT_EXTENDED 145
#define SC_COND_FOE_AHEAD 147
#define SC_COND_FOE_NOT_ON_LEFT 148
#define SC_COND_FOE_NOT_ON_RIGHT 149
#define SC_COND_SCENE_IS 150
#define SC_COND_FOE_GUARD_STUNNED 151
#define SC_COND_ANNOUNCER_CHARACTER 152
#define SC_COND_FOE_ANNOUNCER_CHARACTER 153
#define SC_COND_RANDOM_CHANCE 154
#define SC_COND_SAME_ANNOUNCER_CHARACTER 155
#define SC_COND_SAME_STYLE 156
#define SC_COND_NOT_VERSUS 157
#define SC_COND_VERSUS 158
#define SC_COND_VERSUS_2 159
#define SC_COND_NOT_VERSUS_2 160
#define SC_COND_VERSUS_STREAK_SIDE 161
#define SC_COND_VERSUS_NOT_STREAK_SIDE 162
#define SC_COND_SOLO_CPU 163
#define SC_COND_SOLO_HUMAN 164
#define SC_COND_STREAK_SIDE_OR_HUMAN 165
#define SC_COND_NOT_STREAK_SIDE_OR_CPU 166
#define SC_COND_LAST_ROUND 167
#define SC_COND_SOLO_STAGE_NUMBER 169
#define SC_COND_STAGE_ROW 170
#define SC_COND_REGION 174
#define SC_COND_MODE_CLEARED 180
#define SC_COND_FORM_IS 181
#define SC_COND_FOE_ATTACK_CODE_SET_CANCEL 182
#define SC_COND_LANDED_ON_HIGH_CATCH 183
#define SC_COND_LANDED_ON_HIGH 184
#define SC_COND_LANDED_ON_MID 185
#define SC_COND_LANDED_ON_MID_GROUND 186
#define SC_COND_LANDED_ON_LOW 187
#define SC_COND_LANDED_ON_LOW_GROUND 188
#define SC_COND_LANDED_ON_SPECIAL_MID 189
#define SC_COND_LANDED_ON_SPECIAL_MID_GROUND 190
#define SC_COND_LANDED_ON_SPECIAL_MID_NO_AIR 191
#define SC_COND_FOE_GUARDING 192
#define SC_COND_FOE_NOT_GUARDING 193
#define SC_COND_MOVEMENT_BUILDUP 194
#define SC_COND_FOE_MOVEMENT_BUILDUP 195
#define SC_COND_FOE_GROUNDED_SET_CANCEL 196
#define SC_COND_CHARGED 198
#define SC_COND_NOT_CHARGED 199

/* Behaviour of the practice dummy: Fighter.ai_behavior. The names up to PARRY are those of the practice menu. */
#define SC_DUMMY_OFF 0 /* fights like a normal computer player ("ARCADE") */
#define SC_DUMMY_STAND 1
#define SC_DUMMY_GUARD 2
#define SC_DUMMY_GUARD_ALL 3 /* also crouches against low attacks */
#define SC_DUMMY_CROUCH 4
#define SC_DUMMY_CROUCH_GUARD 5
#define SC_DUMMY_CROUCH_GUARD_ALL 6 /* also stands up against mid attacks */
#define SC_DUMMY_DOWN_FACE_UP 7
#define SC_DUMMY_DOWN_FACE_DOWN 8
#define SC_DUMMY_JUMP 9
#define SC_DUMMY_JUMP_FORWARD 10
#define SC_DUMMY_JUMP_BACK 11
#define SC_DUMMY_RUN_INSIDE 12 /* 8-way run */
#define SC_DUMMY_RUN_OUTSIDE 13
#define SC_DUMMY_RUN_RANDOM 14
#define SC_DUMMY_ATTACK_A 15
#define SC_DUMMY_ATTACK_B 16
#define SC_DUMMY_KICK 17
#define SC_DUMMY_STAB 18
#define SC_DUMMY_THROW 19
#define SC_DUMMY_IMPACT_REPEL 20
#define SC_DUMMY_IMPACT_PARRY 21
#define SC_DUMMY_SCRIPT_WB 22 /* not in the menu: comes close and runs the script practice_wb */
#define SC_DUMMY_IDLE 23 /* not in the menu: no buttons */
#define SC_DUMMY_KEEP_INPUT 24 /* not in the menu: leaves the buttons as they are */

/* What a cancel rule or a move link asks of the stick. 1 to 9 are directions of the numpad, seen from the fighter. */
#define SC_STICK_NEUTRAL 0
#define SC_STICK_ANY 5
#define SC_STICK_NO_INPUT 10 /* follows without looking at the buttons either */
#define SC_STICK_NOT_NEUTRAL 15
#define SC_STICK_FRESH_PRESS 20 /* any button or direction pressed in this frame */
#define SC_STICK_UP 30
#define SC_STICK_DOWN 31
#define SC_STICK_NOT_DOWN 32
#define SC_STICK_NOT_UP 33
#define SC_STICK_VERTICAL_A \
    34 /* 34 and 35 never hold: the code compares them with a stick direction */
#define SC_STICK_VERTICAL_B 35
#define SC_STICK_VERTICAL_BUTTON_A 36 /* up or down, whichever Fighter.vertical_button_a holds */
#define SC_STICK_VERTICAL_BUTTON_B 37

/* What it asks of the attack buttons. Smaller values are bits: 0-3 held, 4-7 pressed, 8-11 not held. */
#define SC_NEED_ANY 0x1000
#define SC_NEED_NONE_HELD 0x1001
#define SC_NEED_NONE_PRESSED 0x1002
#define SC_NEED_SOME_HELD 0x1003
#define SC_NEED_SOME_PRESSED 0x1004
#define SC_NEED_HELD_8000 0x1005 /* tests bit 0x8000 */
#define SC_NEED_PRESSED_8000 0x1006
#define SC_NEED_GUARD_HELD 0x1007

/* Move and motion ids: the bank or pack above bit 12, the number below. An "id" with bit 15 set is a motion operation. */
#define SC_MOVE_BANK_MASK 0x7000
#define SC_MOVE_BANK_SHIFT 12
#define SC_MOVE_NUMBER_MASK 0xFFF
#define SC_MOVE_IS_OP 0x8000
#define SC_MOVE_BANK_COMMON 1 /* moves every style shares, such as falls and hit reactions */

/* Flags in a move's header, copied to Fighter.move_flags. Each sets one piece of state when the move starts. */
#define SC_MOVE_FLAG_CROUCHING 0x00000001
#define SC_MOVE_FLAG_AIRBORNE 0x00000002
#define SC_MOVE_FLAG_LYING 0x00000004
#define SC_MOVE_FLAG_LOOK 0x00000010 /* the head follows the opponent */
#define SC_MOVE_FLAG_GUARD 0x00000040
#define SC_MOVE_FLAG_FADE_IN 0x00000080 /* the last pose fades into the new motion */
#define SC_MOVE_FLAG_CONTACT_BLEND 0x00000100
#define SC_MOVE_FLAG_SIDE_PLUS 0x00000400 /* lying_side 1 */
#define SC_MOVE_FLAG_SIDE_MINUS 0x00000800 /* lying_side -1 */
#define SC_MOVE_FLAG_IMPACT 0x00002000 /* reaction to a guard impact */
#define SC_MOVE_FLAG_HOLD_DISTANCE 0x00004000
#define SC_MOVE_FLAG_NO_TRACK 0x00008000 /* track_scale 0 */
#define SC_MOVE_FLAG_TUMBLE 0x00010000
#define SC_MOVE_FLAG_CAN_FALL_OFF 0x00020000
#define SC_MOVE_FLAG_NO_HOMING 0x00080000 /* trackability 0 */
#define SC_MOVE_FLAG_AIR_BITS 0x00100200 /* copied to Fighter.air_flags */
#define SC_MOVE_FLAG_GUARD_IMPACT 0x00200000
#define SC_MOVE_FLAG_RUNNING 0x00400000
#define SC_MOVE_FLAG_BACKDASHING 0x00800000
#define SC_MOVE_FLAG_IS_ATTACK 0x20000000

/* Which limbs an attack hits with. Bits of Fighter.attack_mask, which has one bit for each hit shape. */
#define SC_HIT_SHAPES_FOOT_1 0x5040
#define SC_HIT_SHAPES_FOOT_2 0xA080

/* Nodes of the skeleton. Indices into Fighter.pose_matrices. */
#define SC_NODE_FOOT_1 16
#define SC_NODE_FOOT_2 19

/* Lines of the announcer: sound_play_announcer(). 1 to 10 are the round numbers, SC_ANNOUNCE_CHARACTER + n the
   name of character n. */
#define SC_ANNOUNCE_VERSUS 11
#define SC_ANNOUNCE_ROUND 12
#define SC_ANNOUNCE_FINAL_ROUND 13
#define SC_ANNOUNCE_SUDDEN_DEATH 14
#define SC_ANNOUNCE_FIGHT 15
#define SC_ANNOUNCE_DRAW 22
#define SC_ANNOUNCE_YOU_WIN 23
#define SC_ANNOUNCE_YOU_LOSE 24
#define SC_ANNOUNCE_VERSUS_WON 25 /* a match between two players was decided */
#define SC_ANNOUNCE_REPLAY_WIN \
    26 /* over the replay: the player won, or versus was won by far or in the last round */
#define SC_ANNOUNCE_REPLAY_OTHER 27 /* over the replay: any other result */
#define SC_ANNOUNCE_GAME_OVER 29
#define SC_ANNOUNCE_CHARACTER 31

/* Sound effects: the bank of sound_play_se(). Shared with sc_ui_defs.h via #include. */
#define SC_SE_BANK_ANNOUNCER 2
#define SC_SE_BANK_MENU 3
#define SC_SE_CURSOR_1P 35
#define SC_SE_DECIDE_1P 37

/* Fades of the whole picture: fade_start(kind, frames). Shared with sc_ui_defs.h via #include. */
#define SC_FADE_CLAMP_FROM_BLACK 1
#define SC_FADE_FROM_BLACK 5
#define SC_FADE_TO_BLACK 6
#define SC_FADE_FROM_WHITE 7
#define SC_FADE_TO_WHITE 8

/* Angles. The engine counts angles in turns: 1.0f is a full circle. fsca() and the functions that end in _bams or
   _angle16 take a 16-bit angle, 65536 to the turn; some callers scale by 65535. */
#define SC_ANGLE_UNITS 65536.0f
#define SC_ANGLE_UNITS_MAX 65535.0f
#define SC_RADIANS_TO_TURNS 0.159154937f /* 1 / (2 * pi) */
#define SC_QUARTER_TURN 0.25f
#define SC_HALF_TURN 0.5f
#define SC_DEGREES_PER_TURN 360.0f

/* Random numbers. rand() & SC_RAND_MAX, usually scaled to the range 0 to 1. */
#define SC_RAND_MAX 0x7FFF
#define SC_RAND_MAX_F 32767.0f
#define SC_RAND_TO_UNIT 0.00003051851f /* 1 / 32767 */

/* Rolls. rand_lfsr() & SC_ROLL_n gives a number from 0 to n - 1. Chances are compared with them. */
#define SC_ROLL_4 3
#define SC_ROLL_8 7
#define SC_ROLL_16 15
#define SC_ROLL_32 31
#define SC_ROLL_64 63
#define SC_ROLL_128 127
#define SC_ROLL_256 255
#define SC_ROLL_512 511
#define SC_ROLL_1024 1023
#define SC_ROLL_4096 4095
#define SC_ROLL_8192 8191
#define SC_ROLL_32768 32767

/* Data scales. Files, move scripts and the computer player keep lengths in thousandths, and rates, speeds and
   scales in 4096ths. */
#define SC_MILLI 1000.0f
#define SC_FIXED_ONE 4096.0f
#define SC_ALIGN_32 31 /* (n + SC_ALIGN_32) & ~SC_ALIGN_32 rounds n up to 32 bytes */
#define SC_ANGLE_12_MASK 4095 /* angles of math_sin12_fixed(): 4096 to a turn */

#define SC_MAX_LIFE 240.0f /* a full life bar */

/* The picture. The view is projected around its middle. */
#define SC_VIEW_CENTER_X 320.0f
#define SC_VIEW_CENTER_Y 240.0f

/* Task kinds. The first argument of task_create(): what task_run_all() draws after the task's function ran. In a
   pause, kinds below PRIMITIVES are drawn but do not run. */
#define SC_TASK_KIND_NO_DRAW 0
#define SC_TASK_KIND_SPRITE 1 /* placed by its own projection */
#define SC_TASK_KIND_SPRITE_FACING 2 /* faces the camera */
#define SC_TASK_KIND_SPRITE_3 3
#define SC_TASK_KIND_FACE 4 /* a turned face, with a shadow */
#define SC_TASK_KIND_MESH 5
#define SC_TASK_KIND_MODEL 6 /* only collected, drawn with the stage */
#define SC_TASK_KIND_PRIMITIVES 7 /* sends its own primitives to the list named by its first word */
#define SC_TASK_KIND_SELF_DRAWN 8 /* draws by itself; also runs while the game is paused */

/* Words for the graphics chip (PowerVR), as the sprites and strips of stages and effects use them.
   TA: the header of a primitive. ISP: depth test and format. TSP: blending and texturing, joined with the size of the
   texture. */
#define SC_PVR_TA_SPRITE 0xA0800009 /* textured, 16-bit texture coordinates */
#define SC_PVR_TA_SPRITE_STRIPS_2 0xA0840009 /* the same, cut into strips of two */
#define SC_PVR_TA_SPRITE_OFFSET 0xA080000D /* with an offset colour */
#define SC_PVR_TA_POLYGON 0x80880009 /* textured, packed colours, 16-bit texture coordinates */
#define SC_PVR_TA_POLYGON_GOURAUD 0x8088000E
#define SC_PVR_ISP_NEAREST 0xC8000000 /* drawn where it is in front */
#define SC_PVR_ISP_NO_DEPTH_WRITE 0xCC000000
#define SC_PVR_ISP_SPRITE 0xCA400000 /* textured, 16-bit texture coordinates */
#define SC_PVR_ISP_SPRITE_OFFSET 0xCB400000
#define SC_PVR_TSP_ADD 0x8491A0C0 /* adds to the picture, smoothed */
#define SC_PVR_TSP_ADD_UNSMOOTHED 0x849180C0
#define SC_PVR_TSP_BLEND 0x9491A0C0 /* mixes by its alpha, smoothed */
#define SC_PVR_BLEND_ADD 0x84000000 /* only the blend bits of a TSP word */
#define SC_PVR_BLEND_ALPHA 0x94000000
#define SC_PVR_BLEND_OPAQUE 0x20000000
#define SC_PVR_TEXTURE_ADDRESS 0x1FFFFF /* the address of a texture, in units of eight bytes */

/* Store queues of the SH-4: 32-byte bursts from the area at 0xE0000000 to the address in the two QACR registers. */
#define SC_SQ_ADDRESS_MASK 0x3FFFFFF
#define SC_SQ_KEEP_MASK 0xFC000000 /* the bits above the address mask */

/* Text colours, 0xAARRGGBB. Shared with sc_ui_defs.h via #include. */
#define SC_COLOR_WHITE 0xFFE8E8E8
#define SC_COLOR_YELLOW 0xFFE8E800
#define SC_COLOR_CYAN 0xFF00E8E8
#define SC_COLOR_GREEN 0xFF00E800

#endif

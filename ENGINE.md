# Engine

How SoulCalibur's executable works, as the C in [`src/`](src) shows it. Names are symbols in [`functions.txt`](functions.txt) or [`symbols.txt`](symbols.txt). The game's own code is in [`src/game/`](src/game), and the Katana SDK it links (Shinobi, Ninja, Kamui, the sound library, the C runtime) is in [`src/sdk/`](src/sdk).

Numbers that mean something (modes, scenes, characters, stages, buttons, hit flags, cancel rules, announcer lines, fades and text colours) have names in [`include/game/sc_gameplay_defs.h`](include/game/sc_gameplay_defs.h). The menus and HUD include [`include/game/sc_ui_defs.h`](include/game/sc_ui_defs.h), which includes `sc_gameplay_defs.h` and adds menu/UI sound IDs, screen constants and graphics chip words; the few values that have a name in both headers are listed there. Tuning values, sizes and colours that only one file needs are `#define`s in that `.c` file, next to the code that uses them. A struct field called `unk_<offset>` is used by the code, but its meaning is open.

| Folder | What is in it |
|---|---|
| [`system`](src/game/system) | Main loop, tasks, files, pads, math |
| [`mode`](src/game/mode) | Title, menus, attract mode, loading, missions, ending |
| [`combat`](src/game/combat) | The match: rounds, moves, hits, the computer player, replays |
| [`fighter`](src/game/fighter) | One fighter: motion, pose, position, ring-out, face, cloth |
| [`weapon`](src/game/weapon) | Weapons that swing or change shape |
| [`stage`](src/game/stage) | Loading, the ring, scenery, wind |
| [`camera`](src/game/camera) | Camera modes, throw shots, recorded tracks |
| [`render`](src/game/render) | Models, lights, shadows, textures, triangle strips |
| [`effect`](src/game/effect) | Sparks, flames, weapon trails |
| [`sound`](src/game/sound) | Music streams, sound effects, MIDI |
| [`ui`](src/game/ui) | Menus, HUD, text, saves, gallery, mission map |
| [`opening`](src/game/opening) | The opening movie, played by the game itself |
| [`debug`](src/game/debug) | Test screens |

## Where do I change…

| What | Where |
|---|---|
| Damage, life and handicap | [`fighter_damage.c`](src/game/combat/fighter_damage.c), `fighter_init_life_and_power` in [`practice_info.c`](src/game/mode/practice_info.c) |
| Whether an attack hits, is guarded or misses | [`fighter_resolve_hit.c`](src/game/combat/fighter_resolve_hit.c) |
| What starts a move, and when it can be cancelled | `fighter_check_cancel_rules` in [`fighter_start_move.c`](src/game/combat/fighter_start_move.c) (`SC_STICK_*`, `SC_NEED_*`) |
| What a move does while it runs | `motion_run_op` in [`motion_events.c`](src/game/fighter/motion_events.c) (`SC_OP_*`) |
| Who wins a round | [`round_judge.c`](src/game/combat/round_judge.c) |
| Intros, KO, result and continue screens | [`round_flow.c`](src/game/combat/round_flow.c), [`round_scene_steps.c`](src/game/combat/round_scene_steps.c), [`round_result.c`](src/game/combat/round_result.c) |
| How the computer plays, and the practice dummy | [`ai_update.c`](src/game/combat/ai_update.c) (`SC_DUMMY_*`), `ai_set_difficulty` |
| The next opponent and stage | [`mode_setup_next_opponent.c`](src/game/mode/mode_setup_next_opponent.c) |
| The rules of a mission | [`mission.c`](src/game/mode/mission.c) (`SC_MISSION_*`) |
| The fight camera | `camera_update_battle_view` in [`camera_battle_view.c`](src/game/camera/camera_battle_view.c) |
| Cloth, hair and swinging weapons | [`cloth.c`](src/game/fighter/cloth.c), [`hit_box.c`](src/game/fighter/hit_box.c), [`weapon_chain_update.c`](src/game/weapon/weapon_chain_update.c) |

## Memory map

The disc loads `1ST_READ.BIN` (3,679,460 bytes) at `0x8C010000`. The variables lie behind the initialised data.

| Address | What |
|---|---|
| `0x8C010000` | Startup code |
| `0x8C010280` to `0x8C0FDF40` | Game code |
| `0x8C0FDF40` to `0x8C1036E0` | SDK code |
| `0x8C1036E0` to `0x8C21AF20` | Game data: tables, text, move lists |
| `0x8C21AF20` to `0x8C247480` | More SDK code and its data |
| `0x8C247480` to `0x8C3923C0` | Variables, zero at the start |
| `0x8C24A4D4` | `g_system`: mode, pause, frame counters, display settings |
| `0x8C24A958` | `g_fighters[2]`: the two fighters, `0x86DC` bytes each |
| `0x8C25B710` | `g_match`: the running match |
| `0x8C25BACC` | `g_work_ram`: pointer to the big work area on the heap |
| `0x8C25BAD4` | `g_mode_work`: scratch memory of the current mode |
| `0x8C25E058` | `g_fighter_models`: the fighters' models and bone matrices |
| `0x8C266C10` | `g_render_state` |
| `0x8C2691D0` | `g_cloth_state` |
| `0x8C27DC00` | `g_sound_work` |
| `0x8C3366C4` | `g_camera_state` |

The heap starts behind the variables and ends at the top of RAM. `game_init_system` takes one block of `0xBCBFA0` bytes from it. The first `0x1DAC00` bytes hold data that every mode needs (`g_common_data_buffer`). The rest is `g_work_ram`, where the stage and the replay go.

## Startup and the main loop

[`game_main`](src/game/system/game_main.c) calls `game_init_system` once. It checks the video cable, brings up the hardware and the disc ([`system_init_hardware`](src/game/system/system_hardware.c)), allocates the work area, opens the file archives and enters the mode `SETUP`.

Then it repeats this every frame:

1. `render_set_camera_matrix` takes the view matrix the last frame worked out.
2. `game_update_frame` runs the game.
3. `render_draw_scene` draws the fighters and the stage.
4. `fade_update` draws fades. `kmRender` and `kmFlipFrameBuffer` show the picture.
5. `input_frame_update` reads the pads for the next frame.

[`game_update_frame`](src/game/system/main_loop.c) is the outline of the whole game:

| Step | What it does |
|---|---|
| `screen_wipe_update`, `pause_update` | Screen wipes, the pause menu |
| `game_begin_frame` | Swaps each fighter's pose buffers and counts the frame |
| `input_check_soft_reset` | A+B+X+Y+Start goes back to the title |
| `mode_run_current` | Runs the current mode. All gameplay is in here |
| `camera_update`, `camera_build_view_matrix` | Moves the camera |
| `fighter_draw_all` | Chooses how the fighters are drawn, runs faces, cloth and effects |
| `hud_draw_info_text`, `message_draw_all`, `caption_update_all` | HUD and text |
| `vmu_lcd_update` | The picture on the memory card |

The vertical-blank handler, `game_vblank_handler`, runs the sound.

## Modes

A mode is a part of the program such as the title or the match. `g_mode_table` holds two functions for each, an `init` in the even row and an `update` in the odd row. `mode_run_current` calls the row numbered `g_system.mode`. An `init` normally ends with `mode_change` to its own `update`, and an `update` leaves by calling `mode_change` again. `g_system.mode_time` counts the frames since the last change.

| Rows | Mode | Constant | What it is |
|---|---|---|---|
| 0, 1 | `GAME` | `SC_MODE_GAME` | The match |
| 4, 5 | `SETUP` | `SC_MODE_SETUP` | Loads the common data at start-up |
| 8, 9 | `TITLE` | `SC_MODE_TITLE` | The title screen |
| 10, 11 | `GAMESTART` | `SC_MODE_GAME_START` | The main menu. Returns to the title after 3,600 frames without input |
| 12, 13 | `GAMEOVER` | `SC_MODE_GAME_OVER` | Game over |
| 14, 15 | `CHRSELE` | `SC_MODE_CHARACTER_SELECT` | Character select |
| 16, 17 | `DATAREAD` | `SC_MODE_DATA_READ` | Loads both fighters and the stage behind the versus screen |
| 18, 19 | `NAMCO` | `SC_MODE_NAMCO_LOGO` | The Namco logo |
| 20, 21 | `DEMO` | `SC_MODE_DEMO` | An attract fight between two computer players |
| 22, 23 | `ENBU` | `SC_MODE_ENBU` | A weapon exhibition |
| 24, 25 | `RANKING` | `SC_MODE_RANKING` | The rankings |
| 30 to 33 | `AUTOLOAD`, `AUTOSAVE` | `SC_MODE_AUTOLOAD`, `SC_MODE_AUTOSAVE` | The memory card |
| 36, 37 | `ENDING` | `SC_MODE_ENDING` | Epilogue and staff roll |
| 38, 39 | `RESULT` | `SC_MODE_RESULT` | Results of a game |
| 40, 41 | `RESET` | `SC_MODE_RESET` | Goes back to a clean state |
| 42 to 47 | `ENDINGWATCH`, `ENBUWATCH`, `OPENINGWATCH` | `SC_MODE_ENDING_THEATER`, `SC_MODE_ENBU_THEATER`, `SC_MODE_OPENING_THEATER` | The theaters |
| 48, 49 | `OPTION` | `SC_MODE_OPTION` | Options |
| 60, 61 | `KGALLERY` | `SC_MODE_GALLERY` | The art gallery |
| 62, 63 | `KMASTER` | `SC_MODE_MISSION` | The map of Mission Battle |
| 70, 71 | `HOPENING` | `SC_MODE_OPENING` | The opening |

The mode names are those of the retail executable. The constants are the odd rows; with `_INIT` at the end they name the even ones. Several other rows (`SELECT`, `INFORMATION`, `STGMONITOR`, `FTEST`, `VTEST`) are left over from development, and their handlers are empty. The header names these rows too.

Left alone, the game goes around in a loop. [`mode_change_to_attract`](src/game/mode/mode_setup.c) starts the opening or, every other time, the logo and a weapon exhibition. Both lead to the title, then come an attract fight and the rankings.

A game goes from `GAMESTART` through `CHRSELE` and `DATAREAD` to `GAME`. `DATAREAD` finishes by entering `g_system.return_mode`, so the attract fight can use the same loader.

## The match

[`battle_update`](src/game/combat/battle_update.c) runs one frame of a match:

1. `round_scene_update` runs the current scene (see below).
2. `stage_update` animates the stage.
3. The distance, the sides on the screen and the angles between the fighters are worked out.
4. `fighter_update` runs for each fighter.
5. `match_resolve_body_push` places the collision shapes, tests them and pushes the bodies apart.
6. The stage's light and wind are updated.
7. `fighter_check_incoming_hit` runs for each fighter and decides what hit.
8. `match_apply_hit_reactions` starts the reactions. The frame is added to the replay and the clock runs.

### Scenes

`g_match.scene` says which part of the match is on: the intros, the round call, the fight, the KO, the replay, the result, the continue screen. [`round_scene_update`](src/game/combat/round_flow.c) calls the scene's `*_step` function. `round_set_scene` changes the scene, and `g_match.scene_time` counts its frames. The steps are in three files: [`round_flow.c`](src/game/combat/round_flow.c), [`round_scene_steps.c`](src/game/combat/round_scene_steps.c) and [`round_result.c`](src/game/combat/round_result.c). [`round_judge.c`](src/game/combat/round_judge.c) decides who has won a round and why.

`g_match.rule` says what kind of game it is (`SC_RULE_*`): Arcade, Time Attack, Versus, Survival, Extra Survival, Practice, Team Battle, Mission or one of the theaters. The special conditions of Mission Battle are in [`mission.c`](src/game/mode/mission.c).

## Fighters

`Fighter` ([`include/game/battle.h`](include/game/battle.h)) holds everything about one player's character: input, the current move, the pose, position, life and the results of the last hit. `f->opponent` points to the other one. Other headers and many source files declare a `Fighter` of their own with only the fields they use. The offsets are always the same.

| Field | Meaning |
|---|---|
| `character`, `costume` | Who it is (`SC_CHAR_*`) |
| `control_type` | A human, the computer or nobody (`SC_CONTROL_*`) |
| `buttons_held`, `stick` | Buttons, and the direction as a numpad digit seen from the fighter |
| `move_id`, `move_header`, `frame` | The current move and how far it has run |
| `attack_phase` | Start-up, active, recovery (`SC_ATTACK_*`) |
| `crouching`, `airborne`, `lying`, `guard` | What an attack finds |
| `reaction` | Being hit, guarding, a guard impact, lying (`SC_REACTION_*`) |
| `ringout_phase` | From teetering on the edge to landing outside (`SC_RINGOUT_*`) |
| `charge_state` | The Soul Charge (`SC_CHARGE_*`) |
| `life` | A full bar is 240 |

[`fighter_update`](src/game/combat/battle_update.c) goes in this order:

1. **Input.** `ai_update` fills in the buttons of a computer player. `input_decode_direction` turns the pad into a direction and `input_history_record` remembers it.
2. **Decisions.** Soul Charge, guard and crouch, ring-out, the end of the current move, then its cancel rules.
3. **Motion.** `fighter_update_pose` poses the bones, `motion_events_update` runs the move's timed commands, and `fighter_integrate_position` moves the body.
4. **Bookkeeping.** The attack phase, damage from the last hit, and the next motion frame.

### Moves

A character's motion file holds the moves with their headers, attacks, events and cancel rules. [`moveset_bind_tables`](src/game/combat/moveset_bind_tables.c) points the fighter at them.

- [`fighter_start_move`](src/game/combat/fighter_start_move.c) starts a move by its number.
- **Cancel rules** lead from one move to the next. Each has a window of frames, a stick direction, buttons and a target move. `fighter_check_cancel_rules` queues the first one that fits. Combos and command moves are data in these lists, not code.
- **Conditions** can be tied to a rule, for example that the opponent is lying down. [`script_test_conditions`](src/game/combat/script_test_conditions.c) tests them (`SC_COND_*`).
- **Events** are commands with a frame number. [`motion_run_op`](src/game/fighter/motion_events.c) runs them (`SC_OP_*`): crouch, launch, change the speed, turn, start a trail or an effect. An event with time 254 runs when the move starts and one with 255 runs on every frame.

### Attacks and hits

A fighter has two sets of shapes, one for its attacks and one for its body. [`hitbox_setup_character_shapes`](src/game/combat/hitbox_setup_character_shapes.c) takes them from tables. Shapes are balls and flat quads tied to bones. A move switches its attack shapes on with the bits of `attack_mask`.

[`hitbox_update_and_test_all`](src/game/combat/collision_shapes.c) moves the shapes with the bones and tests attack against body shapes, weapon against weapon, and body against body. [`fighter_check_incoming_hit`](src/game/combat/round_judge.c) then judges the result for the defender in three steps:

1. [`fighter_latch_incoming_attack`](src/game/combat/fighter_latch_incoming_attack.c) copies the opponent's attack: its code, height, damage and direction.
2. [`fighter_check_guard_impact`](src/game/combat/fighter_check_guard_impact.c) handles two guard impacts that meet.
3. [`fighter_resolve_hit`](src/game/combat/fighter_resolve_hit.c) decides between a hit, a guard and a miss.

The attack's code is a set of `SC_HITS_*` flags: whether it hits standing, crouching, lying or airborne fighters, and whether a standing or a crouching guard stops it. So a high attack misses a crouching fighter because the flag for crouching is not set. The attack also brings the reaction moves with it. The defender picks one by the side it was hit from, and counter hits have a table of their own. [`fighter_apply_damage`](src/game/combat/fighter_damage.c) takes the damage off.

### Ring-out

[`ring_build_edges`](src/game/stage/ring_build_edges.c) makes the ring's edges when a stage loads. [`fighter_ringout_update`](src/game/fighter/edge_fall.c) watches each fighter's distance to them. It handles teetering, falling and catching the edge.

### The computer player

[`ai_update`](src/game/combat/ai_update.c) runs the normal opponent, the practice dummy or the player that demonstrates the move list. The normal opponent looks at the distance, the angle and what the other fighter is doing. Then it asks three functions what to do: [`ai_think_movement`](src/game/combat/ai_think_movement.c), [`ai_think_attack`](src/game/combat/ai_think_attack.c) and [`ai_think_defense`](src/game/combat/ai_think_defense.c). Its answer is always a set of pad buttons, often from a small script, so it plays by the same rules as a person.

### Pose, face and cloth

[`motion.c`](src/game/fighter/motion.c) unpacks the motion curves into joint angles and bone matrices. [`limb_aim.c`](src/game/fighter/limb_aim.c) bends arms and legs so that hands and feet reach their goals. [`face_animation.c`](src/game/fighter/face_animation.c) plays expression scripts. [`cloth.c`](src/game/fighter/cloth.c) moves skirts, hair and hanging weapon parts as chains of links that gravity and wind pull on and the body pushes away. Its links are set up in [`hit_box.c`](src/game/fighter/hit_box.c), which despite its name has nothing to do with hits.

### Replays

A replay is not recorded input. Each frame, [`replay_record_fighter`](src/game/combat/replay_record_fighter.c) stores both fighters' packed poses, and `replay_record_event` stores sounds and effects. The buffer is a ring of 600 frames. Playback runs at 0.8 of the normal speed and blends between two stored poses.

## Tasks

Small moving things (a koi, a candle flame, a drop of rain, a cloud in the opening) are tasks. A task is 256 bytes: a 64-byte header (`Task`) and 192 bytes of its own data.

[`task_pool_init`](src/game/system/task_pool.c) makes a list of free tasks in memory the caller gives it. `task_create(id, clear, run)` takes one. A task created while another runs becomes its child, and it is placed right behind its parent in the list. `task_destroy` can end a task alone, with its children, or only the children.

[`task_run_all`](src/game/system/task_run_all.c) goes through the list. For each task it counts down `wait`, calls its `run` function and then draws it. The task's `id` selects the drawing, for example 1 for a sprite, 5 for a mesh and 6 for a model. The stage, the opening, the gallery and the mission map call `task_run_all` from their own updates.

Fighters are not tasks, and neither are battle effects. These have a pool of their own (see below).

## Stages

[`stage_load`](src/game/stage/stage_load.c) reads a stage's file, unpacks its models and calls the stage's `init`. Each stage has a 288-byte record in `g_stage_data_table` with its light, lens flare, wind, `init` and `update`. `stage_update` calls that `update` once a frame.

Stages are numbered `SC_STAGE_*`. Some are variants of another: a season or a time of day. `g_stage_variant_table` groups them, and `g_match.stage_base_index` is the row of the group.

- [`stage_<name>.c`](src/game/stage) sets up and runs one stage.
- `stage_object_*.c` are movements for pieces of scenery, such as swaying, bobbing or spinning.
- `wind_*.c` are wind presets. [`stage_update_wind`](src/game/stage/stage_update_wind.c) adds up the wind on each fighter, which then moves the cloth.
- [`stage_light.c`](src/game/stage/stage_light.c) runs the stage whose ring drifts along a path. Despite its name, the stage's light is in [`stage_light_update.c`](src/game/render/stage_light_update.c).

## Camera

[`camera_update`](src/game/camera/camera_battle_view.c) runs the mode in `g_camera_state.mode` (`SC_CAM_*`). A mode sets a target point, two angles and a distance. [`camera_apply_view.c`](src/game/camera/camera_apply_view.c) turns them into an eye position, at once or eased.

| Mode | File |
|---|---|
| Battle, follow, free look | [`camera_battle_view.c`](src/game/camera/camera_battle_view.c) |
| Throws | [`camera_throw_shot.c`](src/game/camera/camera_throw_shot.c) |
| Win poses | [`camera_pose_shot.c`](src/game/camera/camera_pose_shot.c) |
| Round intros, demos, the opening | [`camera_tracks.c`](src/game/camera/camera_tracks.c) |
| Continue screen | [`camera_update_continue_view.c`](src/game/camera/camera_update_continue_view.c) |

## Rendering

The game mostly bypasses the SDK's drawing functions. It transforms vertices with the SH-4's matrix instructions and writes the triangle strips straight to the graphics chip through the CPU's store queues ([`render_strips.c`](src/game/render/render_strips.c)). Kamui (`km*`) is used for the frame buffer, textures and the start of the drawing.

[`render_draw_scene`](src/game/render/render_draw_scene.c) draws in this order: the fighters' bodies, their weapons, their shadows, then the stage. A body or weapon can be drawn normally or with a shine ([`model_shine.c`](src/game/render/model_shine.c)). Each fighter has two pose buffers, and `game_begin_frame` swaps them, so that the last frame's pose is still there to compare with.

[`texture_slots.c`](src/game/render/texture_slots.c) finds room for textures in video memory. Text and the HUD are drawn from [`src/game/ui/`](src/game/ui): [`text_render.c`](src/game/ui/text_render.c), [`hud_draw.c`](src/game/ui/hud_draw.c).

### Effects

Sparks, flames, rings and dust come from a pool of 16 effects ([`effect_pool.c`](src/game/effect/effect_pool.c)), each with `0xEA8` bytes for its particles. `effect_start_*` puts one on the list, and [`effect_update_all`](src/game/effect/effect_update_all.c) runs them. The trail behind a weapon is separate ([`weapon_trail.c`](src/game/effect/weapon_trail.c)).

## Sound

[`sound_driver.c`](src/game/sound/sound_driver.c) plays three kinds of sound:

- **Music** (`bgm_*`) is a pair of files, left and right, streamed from the disc. The `stream_*` files read it block by block.
- **Shots** (`sound_play_se`, `sound_play_announcer`, `fighter_play_sound`) are short samples kept in sound memory: hits, voices, the announcer.
- **MIDI** (`midi_*`) plays songs from sound memory, and the weapon noises use it too.

Music and game data share one disc drive. [`archive_and_file_queue.c`](src/game/system/archive_and_file_queue.c) therefore keeps two read queues. When music starts, the ordinary requests are set aside and go on later.

## Matching barriers

This C is written to give the original machine code back, byte for byte, with Hitachi's SHC 5.1 compiler. In places it contains lines that do nothing:

```c
if (0) step = 1.0f; /* SHC regalloc barrier */
if (77) ; else sys->load_done = 0;
while (0) ;
for (;;) { break; }
```

Most of them carry the comment `/* SHC regalloc barrier */`. They produce no code, but they are not leftovers. SHC counts how often and where each variable is used before it removes dead code, and it gives out registers by these counts. A line that never runs can therefore decide which register a variable gets. Some `goto`s, `register` keywords and odd-looking temporaries are there for the same reason.

When you read the code, skip these lines. When you edit it, keep them, and run a build after every change: even the order of two declarations can matter. The first line of each file, `/* @unit start-end ... */`, gives the unit's address range and compiler flags to the build and has to stay first.

The GCC port doesn't need the barriers, but it compiles the same sources. [`tools/dc_gcc_prepare.py`](tools/dc_gcc_prepare.py) patches some lines by their exact text, so run `make dc-check` after an edit as well.

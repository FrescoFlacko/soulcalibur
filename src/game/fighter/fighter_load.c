/* @unit 8c02d900-8c0305c0 -round=zero -speed */
/* Loads a fighter's body, motion and weapon files, then poses and draws it. Also pose overlays, foot pins and
   costume colours. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MIN_LT(a, b) ((a) < (b) ? (a) : (b))

typedef struct {
    char unk_00[0x82];
    unsigned char alpha;
    char unk_83[0xD];
} Skin;

typedef struct {
    char unk_0000[0x234];
    Skin skin[2];
} Drawing;

extern Drawing g_render_state;
extern Model g_fighter_models[2];
extern Fighter g_fighters[2];
extern GameState g_match;
extern System g_system;
extern Vec4 g_camera_position;
extern void replay_record_fighter(Fighter *f);
extern void pose_update_helper_bones(int id);
extern void cloth_update(Fighter *f);
extern void vibration_update(Fighter *f);
extern void effect_update_all(void);
extern void pose_follow_foot_pins(Fighter *f);
extern void pose_update_limb_goal_drift(Fighter *f);
extern void fighter_update_turn_offset(Fighter *f);
extern int mission_is_enemy_wave_rule(void);
extern void pose_clear_limb_goals(Fighter *f);
extern void model_set_look_target(int id, int on, Vec4 *v);
extern int move_get_motion_number(Fighter *f, int v);
extern int move_get_motion_pack(Fighter *f, int v);
extern int motion_get_pack_count(int pack);
extern void pose_evaluate_blend(int a, int b, int c, int d, float e, float f, float g, float h,
                                Fighter *p, int n);
extern void weapon_update_form(Fighter *f);
extern float math_wrap_half_turn(float x);
extern void face_update(Fighter *f);
void fighter_invalidate_weapon_file(Fighter *f);

/* Drawing. Some stages make a fighter that drops below the floor darker, and hide it further down. */
#define SHADE_WINTER_CASTLE 48
#define SHADE_CITY_OF_WATER 12
#define HIDE_DEPTH (-5.0f)
#define SHADE_MAX 255
#define SHADE_START (-1.0f)
#define SHADE_DEPTH_FADING 2.5f
#define SHADE_DEPTH 3.5f

/* Bits of a fighter's draw flags; 1 alone draws everything. */
#define DRAW_BODY 2
#define DRAW_WEAPON 4
#define DRAW_SHADOWS 8
#define DRAW_BODY_MODE_2 16
#define DRAW_WEAPON_MODE_2 32
#define DRAW_SHADOW_MODE_1 64
#define DRAW_MODE_INFERNO 3
#define EYE_HEIGHT 1.7f
#define LOOK_REPEATS 16
#define FULL_ALPHA 255
#define WEAPON_VARIANT_START 3
#define FINAL_ARCADE_STAGE 7
#define INFERNO_ARCADE_STAGE 6

/* Gets both fighters ready to be drawn: how strong their shadows and tints are on this stage and height, which draw
 * mode each eye, body and weapon pass uses, then the helper bones, cloth and pad vibration. */
void fighter_draw_all(void)
{
    Fighter *f = g_fighters;
    int level;
    int fade, shade;
    int eye_l, eye_r, brow_l, brow_r;
    int i;

    /* What the stage does with a fighter that drops below the floor. */
    fade = 0;
    shade = 0;
    if (g_system.play_kind == SC_PLAY_IN_GAME) {
        switch (g_match.stage_base_index) {
        case SC_STAGE_HARBOR_OF_SOULS:
        case SC_STAGE_PROVING_GROUNDS:
        case SC_STAGE_CITY_OF_WATER:
        case SC_STAGE_PALGAEA_SHRINE:
        case SC_STAGE_EMPERORS_GARDEN:
        case SC_STAGE_COLOSSEUM:
        case SC_STAGE_ROW_ADRIAN:
        case SC_STAGE_ROW_KUNPAETKU_SHRINE:
            fade = 1;
        case SC_STAGE_TAKAMATSU_CASTLE:
        case SC_STAGE_HOKO_TEMPLE:
        case SC_STAGE_MONEY_PIT:
        case SC_STAGE_EURYDICE_SHRINE:
        case SC_STAGE_OSTRHEINSBURG_CASTLE:
        case SC_STAGE_WATER_LABYRINTH:
        case SC_STAGE_VALENTINE_MANSION:
            shade = 1;
            break;
        case SC_STAGE_SILK_ROAD_RUINS:
        case SC_STAGE_CHAOS:
        case SC_STAGE_ROW_MAZE_OF_THE_DEAD:
            break;
            break; /* unreachable: only moves the compiler's scratch register choice */
        }
        switch (g_match.stage_id) {
        default:
            level = 0;
            break;
        case SC_STAGE_TAKAMATSU_CASTLE_WINTER:
            level = SHADE_WINTER_CASTLE;
            break;
        case SC_STAGE_CITY_OF_WATER:
            level = SHADE_CITY_OF_WATER;
            break;
        }
    }
    if (g_system.face_detail == 1)
        brow_l = 2;
    else
        brow_l = 1;
    brow_r = brow_l;
    for (i = 0; i < 2; i++, f++) {
        int hits = g_system.hits[i];
        int side = g_system.skin_override[i];

        if (f->hidden)
            hits = -1;
        switch (g_system.mode) {
        case SC_MODE_OPENING:
        case SC_MODE_OPENING_THEATER:
        case SC_MODE_CHARACTER_SELECT:
            break;
        default:
            if (fade && f->root_matrix->y < HIDE_DEPTH)
                hits = -1;
            if (shade) {
                int rest = SHADE_MAX - level;
                int shade_alpha;

                if (fade)
                    shade_alpha =
                        (int)((float)rest *
                              MIN(MAX(0.0f, -f->root_matrix->y + SHADE_START), SHADE_DEPTH_FADING) /
                              SHADE_DEPTH_FADING);
                else
                    shade_alpha =
                        (int)((float)rest *
                              MIN(MAX(0.0f, -f->root_matrix->y + SHADE_START), SHADE_DEPTH) /
                              SHADE_DEPTH);
                g_render_state.skin[f->player_number].alpha = shade_alpha + level;
            } else {
                g_render_state.skin[f->player_number].alpha = level;
            }
            break;
        }
        /* Inferno has draw modes of his own. */
        if (f->character.i_5C30 == SC_CHAR_INFERNO) {
            if (f->costume != 2)
                eye_l = 2;
            else
                eye_l = DRAW_MODE_INFERNO;
            eye_r = 1;
            brow_r = 0;
        } else {
            eye_l = 1;
            eye_r = 1;
            if ((hits & DRAW_BODY_MODE_2) || (side & 1))
                eye_l = 2;
            if ((hits & DRAW_WEAPON_MODE_2) || (side & 2))
                eye_r = 2;
        }
        {
            Model *model = &g_fighter_models[i];

            model->body_shadow_mode.b_0199 = model->weapon_shadow_mode.b_019B =
                model->body_draw_mode.b_0198 = model->weapon_draw_mode.b_019A = 0;
        }
        if (f->active) {
            Model *p;
            int shadow_mode;

            /* The draw flags pick the passes: 2 body, 4 weapon, 8 shadows. */
            if (g_match.replay_recording)
                replay_record_fighter(f);
            switch ((p = &g_fighter_models[i], hits)) {
            case -1:
                break;
            case 0:
                goto next;
            case 1:
                p->body_draw_mode.b_0198 = eye_l;
                p->weapon_draw_mode.b_019A = eye_r;
                if (f->root_matrix->y < 0.0f) {
                    g_fighter_models[i].weapon_shadow_mode.b_019B = 0;
                    g_fighter_models[i].body_shadow_mode.b_0199 = 0;
                } else {
                    g_fighter_models[i].body_shadow_mode.b_0199 = brow_l;
                    g_fighter_models[i].weapon_shadow_mode.b_019B = brow_r;
                }
                break;
            default:
                if (hits & DRAW_SHADOW_MODE_1)
                    shadow_mode = 1;
                else
                    shadow_mode = 2;
                if (hits & DRAW_BODY) {
                    p->body_draw_mode.b_0198 = eye_l;
                    if (hits & DRAW_SHADOWS)
                        g_fighter_models[i].body_shadow_mode.b_0199 = shadow_mode;
                }
                if (hits & DRAW_WEAPON) {
                    g_fighter_models[i].weapon_draw_mode.b_019A = eye_r;
                    if (hits & DRAW_SHADOWS)
                        g_fighter_models[i].weapon_shadow_mode.b_019B = shadow_mode;
                }
                break;
            }
            if (hits != DRAW_WEAPON)
                pose_update_helper_bones(i);
            cloth_update(f);
            vibration_update(f);
            if (0) /* SHC regalloc barrier: keeps p on the stack */
                shadow_mode = p->unk_0000;
        }
    next:
        g_system.hits[i] = 0;
    }
    if (g_system.effects_on)
        effect_update_all();
}

/* Poses a fighter for this frame: chooses what the head looks at in this scene, blends the current motion with the
 * one before it, and works out the heading and body angle that follow from the pose. */
void fighter_update_pose(Fighter *f)
{
    float sine, cosine;
    int side = f->side;
    int i;

    pose_follow_foot_pins(f);
    pose_update_limb_goal_drift(f);
    fighter_update_turn_offset(f);
    if (mission_is_enemy_wave_rule())
        pose_clear_limb_goals(f);
    f->last_look_mode = f->look_mode;
    switch (g_match.scene) {
    case SC_SCENE_HELD_POSE:
        fsca((int)(f->angle * SC_ANGLE_UNITS), &sine, &cosine);
        f->look.y = EYE_HEIGHT;
        f->look.x = sine + f->root_matrix->x;
        f->look.z = cosine + f->root_matrix->z;
        break;
    case SC_SCENE_CHALLENGER:
    case SC_SCENE_CHALLENGER_AFTER_KO:
    case SC_SCENE_NAME_ENTRY:
    case SC_SCENE_GAME_OVER:
        f->look = *(Vec4 *)&g_camera_position.x;
        break;
    case SC_SCENE_INTRO_BOTH:
    case SC_SCENE_READY:
        f->look = *(Vec4 *)&f->opponent->pose_matrices[2].cur.x;
        for (i = 0; i < LOOK_REPEATS; i++)
            model_set_look_target(side, f->last_look_mode, &f->look);
        break;
    case SC_SCENE_PROFILE:
    case SC_SCENE_INTRO_INFERNO:
        break;
    default:
        f->look = *(Vec4 *)&f->opponent->pose_matrices[2].cur.x;
        break;
    }
    f->model->look_offset = (int)((f->look_offset_a + f->look_offset_b) * SC_ANGLE_UNITS);
    if (g_match.scene != SC_SCENE_REPLAY) {
        int from, to;
        float time, rate;

        model_set_look_target(side, f->last_look_mode, &f->look);
        if (f->unk_7A9C != -1 && f->motion_status == -1) {
            rate = -1.0f;
            to = move_get_motion_number(f, f->unk_7A9C);
            from = move_get_motion_pack(f, f->unk_7A9C);
            time = 0.0f;
        } else {
            rate = f->blend_rate;
            to = MIN_LT(f->blend_motion_id, motion_get_pack_count(f->motion_pack) - 1);
            from = f->motion_pack;
            time = f->frame;
        }
        if (g_match.scene == SC_SCENE_HELD_POSE) {
            rate = 0.0f;
            to = f->motion_id;
            from = f->motion_pack;
            time = f->frame;
        }
        pose_evaluate_blend(f->motion_pack, f->motion_id, from, to, f->frame, time, rate,
                            f->pose_blend, f, f->pose_blend_source.i_7AE8);
        weapon_update_form(f);
    }
    f->pose_updates++;
    f->last_frame = f->frame;
    f->heading = f->angle + f->waist_turn;
    if (f->throw_role >= 1)
        f->heading += 0.5f;
    f->heading = math_wrap_half_turn(f->heading);
    f->body_angle = f->heading + f->motion_turn;
    f->body_angle = math_wrap_half_turn(f->body_angle);
    face_update(f);
    g_system.hits[side] = g_system.fighter_draw_flags[side];
}

#pragma inline(clear_5D10, clear_5D18, clear_5D20)
static void clear_5D10(Fighter *f)
{
    f->body_file_key = -1;
}

static void clear_5D18(Fighter *f)
{
    f->motion_file_key = -1;
    fighter_invalidate_weapon_file(f);
}

static void clear_5D20(Fighter *f)
{
    f->weapon_file_key = -1;
}

void fighter_invalidate_loaded_files(Fighter *f)
{
    clear_5D10(f);
    clear_5D18(f);
    clear_5D20(f);
}

void fighter_invalidate_body_file(Fighter *f)
{
    f->body_file_key = -1;
}

void fighter_invalidate_move_and_weapon_files(Fighter *f)
{
    int n = -1;
    f->motion_file_key = n;
    f->weapon_file_key = n;
}

void fighter_invalidate_weapon_file(Fighter *f)
{
    f->weapon_file_key = -1;
}

int fighter_uses_final_stage_weapon(Fighter *f)
{
    switch (g_match.rule) {
    case SC_RULE_ARCADE:
    case SC_RULE_TIME_ATTACK:
        if (f->character.i_5C30 == SC_CHAR_XIANGHUA && g_match.is_versus == 0 &&
            g_match.stage_number == FINAL_ARCADE_STAGE)
            return 1;
        break;
    }
    return 0;
}

typedef struct {
    char unk_00[16];
    int r, g, b;
    char unk_1C[12];
    char path[88];
} PathWork;
extern PathWork g_scratch_work;
extern char g_body_file_name[], g_move_file_name[], g_weapon_file_name[];
extern char k_fmt_human_file_name[], k_str_fighter_gdrom_dir[], k_fmt_motion_file_name[],
    k_fmt_weapon_file_name[], k_fmt_set_character_dress_log[];
extern char *g_body_file_dirs[], *g_motion_file_dirs[], *g_weapon_file_dirs[];
extern Who g_character_setup_table[];
extern Body g_character_info_table[];
extern signed char g_character_body_parts_kind[];
/* What is loaded for one player. A mark says that the data after it is whole. */
typedef struct {
    int mark[1];
    char data[0x29FFC];
} BodyArea;
typedef struct {
    int mark[2];
    char data[0x237FF8];
} MoveArea;
typedef struct {
    BodyArea body;
    MoveArea move;
} Area;
typedef struct {
    char file[0x2C8000];
    Area area[2];
} Memory;
extern Memory *g_work_ram;
extern int g_file_loaded_size;

extern int sprintf(char *, char *, ...);
extern char *strcpy(char *, char *);
extern char *strcat(char *, char *);
extern int align_up_32(int p);
extern int archive_get_entry(int buf, int n);
extern int archive_get_entry_size(int buf, int n);
extern int bgm_is_playing(void);
extern void bgm_toggle_pause(void);
extern void archive_read_file(int kind, int n, int c, int buf, int e, int *done);
extern int game_poll_load_interrupt(void);
extern void file_load(int buf, char *name, int n, char *dir);
extern int model_unpack_body(int side, int to, int from, int n);
extern int model_unpack_shadow(int side, int to, int from);
extern void sound_load_fighter_voice_bank(Fighter *f, int p, int n);
extern void pose_init_bone_offsets(Fighter *f);
extern int cloth_setup_body_links(Fighter *f, int p);
extern void face_load(Fighter *f, int p);
extern void vmu_lcd_load_fighter_face(Fighter *f, int p);
extern void effect_load_boss_textures(Fighter *f, int p, int n);
extern void fighter_pick_tint_color(Fighter *f);
extern void fighter_setup_look_limits(Fighter *f, void *s);
extern void motion_relocate_pack(int p);
extern void mem_copy_aligned(int to, int from, unsigned int n); /* memcpy */
extern int lz_decompress(int from, int to);
extern int align_up_4(int n);
extern void moveset_bind_tables(Fighter *f, int p, int n);
extern void camera_set_demo_tracks(int p, int n);
extern void camera_set_fighter_throw_tracks(Fighter *f, int p, int n);
extern void camera_set_fighter_shot_table(Fighter *f, int p, int n);
extern void fighter_push_character_history(Fighter *f, int who);
extern int model_unpack_weapon(int side, int n, int p, int buf, int e);
extern int cloth_setup_weapon_links(Fighter *f, int p);
extern void noop_stub_weapon_loaded(Fighter *f);
extern void fighter_set_hit_node_mask(Fighter *f, int a, int b);
extern void fighter_start_move(Fighter *f, int n);
extern void hitbox_setup_character_shapes(Fighter *f);
extern float math_fixed12_to_float(int angle);
extern void fighter_ringout_reset(Fighter *f);
extern void fighter_clear_velocity(Fighter *f);
extern int character_pick_random(Fighter *f, int n);
extern int edgemaster_pick_style(Fighter *f);
extern void debug_print_stub(char *s, ...);

void fighter_set_character(int side, int who, int dress);
int fighter_load_files(int side, int who, int dress, int move);
int fighter_load_body_file(int side, int who, int dress);
int fighter_load_motion_file(int side, int who);
int fighter_load_weapon_file(int side, int who, int dress);
void fighter_reset_after_load(Fighter *f);
char *fighter_body_file_name(int who, int dress);
char *fighter_body_file_dir(int side);
char *fighter_motion_file_name(int who);
char *fighter_motion_file_dir(int side);
char *fighter_weapon_file_name(int who, int dress);
char *fighter_weapon_file_dir(int side);
void pose_overlay_clear(Fighter *f);

int fighter_load(int side, int who, int dress, int move)
{
    Fighter *f = &g_fighters[side];

    f->active = 1;
    g_system.fighter_shade[side] = 0;
    g_system.fighter_alpha[side] = FULL_ALPHA;
    if (g_system.mode != SC_MODE_ENBU_THEATER_INIT) {
        if (g_system.mode == SC_MODE_ENBU_INIT || g_system.demo_kind) {
            if (f->character.i_5C30 == SC_CHAR_EDGE_MASTER)
                f->weapon_variant = WEAPON_VARIANT_START;
            else
                f->weapon_variant = dress & 1;
        }
    }
    fighter_set_character(side, who, dress);
    return fighter_load_files(side, f->file_character, dress, move);
}

int fighter_load_files(int side, int who, int dress, int move)
{
    Fighter *f = &g_fighters[side];
    System *sys;
    int kind;

    if (!fighter_load_body_file(side, who, dress))
        return 0;
    sys = &g_system;
    if (sys->load_error)
        return 0;
    if (move)
        kind = move;
    else
        kind = f->moveset;
    if (!fighter_load_motion_file(side, kind) || sys->load_error)
        return 0;
    if (sys->demo_kind == SC_DEMO_ENBU)
        kind = f->style;
    if (!fighter_load_weapon_file(side, kind, f->weapon_variant) || sys->load_error)
        return 0;
    fighter_reset_after_load(f);
    f->locked_style = 0;
    return 1;
}

/* Marks and keys in work RAM that tell whether a loaded file is still there. */
#define BODY_MARK 0x55470296
#define MOTION_MARK 0x98765432
#define WEAPON_MARK 0xfeda7650
#define BODY_KEY_DEMO 0x123456
#define MOTION_KEY_DEMO 0x1234567
#define BODY_KEY_SKIN_OVERRIDE 128
#define BODY_KEY_COSTUME_SHIFT 8
#define WEAPON_KEY_COSTUME_SHIFT 16
#define VOLDO_WESTERN_COSTUME 3

/* The archives. One has ten files for each character: the costumes, the motion file, then the weapons. */
#define CHARACTER_ARCHIVE 3
#define EXTRA_MOTION_ARCHIVE 4
#define FILES_PER_CHARACTER 10
#define MOTION_FILE 4
#define FIRST_WEAPON_FILE 5
#define FIRST_EXTRA_MOTION 64
#define BODY_ENTRY_FACE 3
#define BODY_ENTRY_TEXTURES 5
#define BODY_ENTRY_VMU 6
#define SPECIAL_MOTION_SOURCE 3
#define SPECIAL_MOTION_FILE 153
#define PACKED_PARTS 5
#define PART_THROW_CAMERA 3
#define PART_SHOT_TABLE 4
#define WEAPON_WORK_OFFSET 0x140000
#define BUILD_TYPE_KAERU 9
#define BUILD_TYPE_YOTO 7
#define ALIGN_32 31
#define COSTUME_SKIN_OVERRIDE 0x80000000
#define COSTUME_MASK 15

/* Loads the body file of a character and costume (model, shadow, voices, cloth, face, VMU picture) unless it is in
 * memory already. The bytes come from the disc archive or, with a file source set, from a loose file. Returns 0 when
 * the load was interrupted. */
int fighter_load_body_file(int side, int who, int dress)
{
    Fighter *f = &g_fighters[side];
    int key = dress << BODY_KEY_COSTUME_SHIFT | who;
    int *mark, *p;
    int buf, end;

    if (g_system.skin_override[side])
        key |= BODY_KEY_SKIN_OVERRIDE;
    if (g_system.demo_kind == SC_DEMO_ENBU)
        key = BODY_KEY_DEMO;
    mark = &g_work_ram->area[side].body.mark[0];
    p = mark;
    p++;
    buf = align_up_32((int)g_work_ram->file);
    if (*mark != BODY_MARK)
        f->body_file_key = -1;
    if (f->body_file_key == key) {
        f->body_load_status = 2;
        return 1;
    }
    f->body_file_key = -1;
    fighter_pick_tint_color(f);
    f->body_data = (int)p;
    switch (g_system.region) {
    case 1:
    case 2:
        if (who == SC_CHAR_VOLDO && dress == 1)
            dress = VOLDO_WESTERN_COSTUME;
        break;
    }
    if (!g_system.body_file_source[f->side]) {
        who = (who - 1) * FILES_PER_CHARACTER + dress;
        g_system.body_load_done[side] = 0;
        if (bgm_is_playing())
            bgm_toggle_pause();
        archive_read_file(CHARACTER_ARCHIVE, who, 0, buf, 0, &g_system.body_load_done[side]);
        while (!g_system.body_load_done[side]) {
            if (game_poll_load_interrupt()) {
                f->body_load_status = 0;
                return 0;
            }
        }
        g_system.body_file_size[side] = g_file_loaded_size;
    } else {
        file_load(buf, fighter_body_file_name(who, dress), 0, fighter_body_file_dir(side));
        g_system.body_file_size[side] = g_file_loaded_size;
    }
    p = (int *)model_unpack_body(side, (int)p, archive_get_entry(buf, 0), 0);
    p = (int *)model_unpack_shadow(side, (int)p, archive_get_entry(buf, 2));
    sound_load_fighter_voice_bank(f, archive_get_entry(buf, 1), archive_get_entry_size(buf, 1));
    pose_init_bone_offsets(f);
    end = cloth_setup_body_links(f, (int)p);
    face_load(f, archive_get_entry(buf, BODY_ENTRY_FACE));
    vmu_lcd_load_fighter_face(f, archive_get_entry(buf, BODY_ENTRY_VMU));
    effect_load_boss_textures(f, archive_get_entry(buf, BODY_ENTRY_TEXTURES), end);
    fighter_setup_look_limits(f, f->profile);
    g_system.body_unpacked_size[side] = end - (int)mark;
    *mark = BODY_MARK;
    f->body_file_key = key;
    f->body_load_status = 1;
    return 1;
}

char *fighter_body_file_name(int who, int dress)
{
    sprintf(g_body_file_name, k_fmt_human_file_name, dress, who);
    return g_body_file_name;
}

char *fighter_body_file_dir(int side)
{
    if (g_system.disc_only)
        return 0;
    return g_body_file_dirs[g_system.body_file_source[side]];
}

char *fighter_body_file_path(int side, int who, int dress)
{
    register PathWork *work = &g_scratch_work;
    work->path[0] = 0;
    if ((!g_system.disc_only) && g_system.body_file_source[side])
        strcpy(work->path, fighter_body_file_dir(side));
    else
        strcpy(work->path, k_str_fighter_gdrom_dir);
    strcat(work->path, fighter_body_file_name(who, dress));
    return work->path;
}

/* Loads the motion file of a character unless it is in memory already. The motion pack is used in place; the five
 * packed parts behind it (two move banks, throw camera tracks, the shot table) are moved out of the way and unpacked
 * one after another. Returns 0 when the load was interrupted. */
int fighter_load_motion_file(int side, int who)
{
    Fighter *f = &g_fighters[side];
    MoveArea *mark = &g_work_ram->area[side].move;
    int buf = align_up_32((int)mark->data);
    int key, cur, heap, i;
    int size[5], at[5];

    if (g_system.motion_file_source[f->side] == SPECIAL_MOTION_SOURCE)
        who = SPECIAL_MOTION_FILE;
    key = who;
    if (g_system.demo_kind == SC_DEMO_ENBU)
        key = MOTION_KEY_DEMO;
    if (mark->mark[0] != MOTION_MARK)
        clear_5D18(f);
    if (g_system.motion_file_source[f->side])
        clear_5D18(f);
    if (f->motion_file_key == key) {
        f->motion_load_status = 2;
    } else {
        clear_5D18(f);
        if (!g_system.motion_file_source[f->side]) {
            int kind, number;

            g_system.motion_load_done[side] = 0;
            if (who < FIRST_EXTRA_MOTION) {
                kind = CHARACTER_ARCHIVE;
                number = (who - 1) * FILES_PER_CHARACTER + MOTION_FILE;
            } else {
                kind = EXTRA_MOTION_ARCHIVE;
                number = who - FIRST_EXTRA_MOTION;
            }
            if (bgm_is_playing())
                bgm_toggle_pause();
            archive_read_file(kind, number, 0, buf, 0, &g_system.motion_load_done[side]);
            while (!g_system.motion_load_done[side]) {
                if (game_poll_load_interrupt()) {
                    f->motion_load_status = 0;
                    return 0;
                }
            }
        } else {
            file_load(buf, fighter_motion_file_name(who), 0, fighter_motion_file_dir(side));
        }
        g_system.motion_file_size[side] = g_file_loaded_size;
        f->motion_packs[0] = archive_get_entry(buf, 0);
        if (0)
            key = 5; /* SHC regalloc barrier: allocation order */
        motion_relocate_pack(f->motion_packs[0]);
        /* Copy the packed parts to work RAM, so they can be unpacked behind the motion pack. */
        cur = g_file_loaded_size + buf;
        heap = (int)g_work_ram;
        for (i = 0; i < PACKED_PARTS; i++) {
            int number = i + 1;

            at[i] = heap;
            size[i] = archive_get_entry_size(buf, number);
            if (size[i] > 0) {
                mem_copy_aligned(heap, archive_get_entry(buf, number), size[i]);
                heap += size[i];
            }
        }
        for (i = 0; i < PACKED_PARTS; i++) {
            int number, k = i - 1;

            if (size[i] > 0) {
                number = align_up_4(lz_decompress(at[i], cur));
                switch (i) {
                case 1:
                case 2:
                    f->move_bank_data[k] = cur;
                    moveset_bind_tables(f, f->move_bank_data[k], k);
                    break;
                case PART_THROW_CAMERA:
                    f->unk_8054 = cur;
                    g_system.unk_0198 = number;
                    if (number > 0) {
                        if (g_system.demo_kind == SC_DEMO_ENBU)
                            camera_set_demo_tracks(cur, number);
                        else
                            camera_set_fighter_throw_tracks(f, cur, number);
                    }
                    break;
                case PART_SHOT_TABLE:
                    if (g_system.unk_0198 > 0)
                        camera_set_fighter_shot_table(f, cur, number);
                    break;
                }
            } else {
                number = 0;
                if (i == PART_THROW_CAMERA)
                    g_system.unk_0198 = number;
            }
            cur += number;
        }
        g_system.motion_unpacked_size[side] = cur - buf;
        f->weapon_data = cur;
        mark->mark[0] = MOTION_MARK;
        f->motion_file_key = key;
        f->motion_load_status = 1;
        fighter_push_character_history(f, f->character.i_5C30);
    }
    return 1;
}

int fighter_load_weapon_file(int side, int who, int dress)
{
    Fighter *f = &g_fighters[side];
    int *mark = &g_work_ram->area[side].move.mark[1];
    int buf = align_up_32((int)g_work_ram->file);
    int work = buf + WEAPON_WORK_OFFSET;
    int key, end;

    if (fighter_uses_final_stage_weapon(f)) {
        who = 13;
        dress = 2;
        if (0)
            dress++; /* SHC regalloc barrier: allocation order */
    }
    key = dress << WEAPON_KEY_COSTUME_SHIFT | who;
    if (*mark != WEAPON_MARK)
        f->weapon_file_key = -1;
    if (g_system.weapon_file_source[side])
        f->weapon_file_key = -1;
    if (f->weapon_file_key == key) {
        f->weapon_load_status = 2;
    } else {
        f->weapon_file_key = -1;
        if (!g_system.weapon_file_source[side]) {
            int number = (who - 1) * FILES_PER_CHARACTER + dress + FIRST_WEAPON_FILE;

            g_system.weapon_load_done[side] = 0;
            if (bgm_is_playing())
                bgm_toggle_pause();
            archive_read_file(CHARACTER_ARCHIVE, number, 0, buf, 0,
                              &g_system.weapon_load_done[side]);
            while (!g_system.weapon_load_done[side]) {
                if (game_poll_load_interrupt()) {
                    f->weapon_load_status = 0;
                    return 0;
                }
            }
        } else {
            file_load(buf, fighter_weapon_file_name(who, dress), 0, fighter_weapon_file_dir(side));
        }
        g_system.weapon_file_size[side] = g_file_loaded_size;
        end = cloth_setup_weapon_links(f, model_unpack_weapon(side, -1, f->weapon_data, buf, work));
        noop_stub_weapon_loaded(f);
        g_system.weapon_unpacked_size[side] = end - f->weapon_data;
        *mark = WEAPON_MARK;
        f->weapon_file_key = key;
        f->weapon_load_status = 1;
    }
    return 1;
}

void fighter_reset_after_load(Fighter *f)
{
    f->motion_id = 0;
    f->hit_sector = f->pos.x = f->pos.y = f->pos.z = f->pitch = f->angle = f->roll = 0.0f;
    f->contact_blend_on = f->contact_blend_motion = f->contact_blend = f->motion_status =
        f->constant_event_count = f->order_count = f->order_count = f->throw_role =
            f->continue_motion = f->unk_7A98 = f->pose_blend = *(unsigned int *)&f->body_mask =
                f->attack_mask = f->blend_motion_id = f->blend_rate =
                    *(unsigned int *)&f->unk_7B48 = 0;
    f->next_move = -1;
    fighter_set_hit_node_mask(f, 0, 0);
    pose_overlay_clear(f);
    fighter_start_move(f, 0);
    hitbox_setup_character_shapes(f);
}

char *fighter_motion_file_name(int who)
{
    sprintf(g_move_file_name, k_fmt_motion_file_name, who);
    return g_move_file_name;
}

char *fighter_motion_file_dir(int side)
{
    if (g_system.disc_only)
        return 0;
    return g_motion_file_dirs[g_system.motion_file_source[side]];
}

/* The path of a file of moves */
char *fighter_motion_file_path(int side, int who)
{
    PathWork *work = &g_scratch_work;

    work->path[0] = 0;
    if (!g_system.disc_only && g_system.motion_file_source[side])
        strcpy(work->path, fighter_motion_file_dir(side));
    else
        strcpy(work->path, k_str_fighter_gdrom_dir);
    strcat(work->path, fighter_motion_file_name(who));
    return work->path;
}

/* The file of a weapon */
char *fighter_weapon_file_name(int who, int dress)
{
    sprintf(g_weapon_file_name, k_fmt_weapon_file_name, dress, who);
    return g_weapon_file_name;
}

char *fighter_weapon_file_dir(int side)
{
    if (g_system.disc_only)
        return 0;
    return g_weapon_file_dirs[g_system.weapon_file_source[side]];
}

char *fighter_weapon_file_path(int side, int who, int dress)
{
    register PathWork *work = &g_scratch_work;

    work->path[0] = 0;
    if (!g_system.disc_only && g_system.weapon_file_source[side])
        strcpy(work->path, fighter_weapon_file_dir(side));
    else
        strcpy(work->path, k_str_fighter_gdrom_dir);
    strcat(work->path, fighter_weapon_file_name(who, dress));
    return work->path;
}

void fighter_reset_file_sources(int side)
{
    g_system.body_file_source[side] = 0;
    g_system.motion_file_source[side] = 0;
    g_system.weapon_file_source[side] = 0;
}

extern int g_common_data_buffer;
extern char k_str_motion_dir_kaeru[], k_str_motion_dir_yoto[], k_str_common_motion_file_name[];

void motion_setup_common_pack(int base, int unused)
{
    int pack_size = archive_get_entry_size(base, 0);
    unsigned int table_size = archive_get_entry_size(base, 1);
    int p = archive_get_entry(base, 0);

    g_fighters[0].motion_packs[1] = g_fighters[1].motion_packs[1] = p;
    motion_relocate_pack(p);
    p = archive_get_entry(base, 1);
    g_match.counter_scales = archive_get_entry(p, 0);
    g_system.common_data_end = (unsigned int)base - (unsigned int)g_common_data_buffer +
                               (unsigned int)pack_size + (unsigned int)table_size;
}

char *motion_common_file_dir(void)
{
    switch (g_system.build_type) {
    default:
        return 0;
    case BUILD_TYPE_KAERU:
        return k_str_motion_dir_kaeru;
    case BUILD_TYPE_YOTO:
        return k_str_motion_dir_yoto;
    }
}

void motion_load_common_file(void)
{
    char *name = motion_common_file_dir();

    if (name) {
        file_load(g_common_data_buffer + ALIGN_32 & -32, k_str_common_motion_file_name, 0, name);
        motion_setup_common_pack(g_common_data_buffer + ALIGN_32 & -32, 0);
    }
}

void *fighter_get_profile(Fighter *f);
int fighter_pick_borrowed_style(Fighter *f, int load);

void fighter_set_character(int side, int who, int dress)
{
    Fighter *f = &g_fighters[side];
    Who *row = &g_character_setup_table[who];
    Who *info;

    if (dress & COSTUME_SKIN_OVERRIDE) {
        debug_print_stub(k_fmt_set_character_dress_log, dress);
        g_system.skin_override[side] = 1;
        dress &= COSTUME_MASK;
    }
    f->setup_row = (short *)row;
    f->character.i_5C30 = who;
    f->costume = dress;
    f->unk_5DA0 = f->unk_5DA4 = 0;
    f->hidden = 0;
    f->moveset = row->moveset;
    f->move_family = row->unk_0008;
    f->body_parts_character = row->body_parts_character;
    f->body_parts_kind = g_character_body_parts_kind[f->body_parts_character];
    f->unk_5C28 = row->unk_000A;
    f->hit_sound_a = row->hit_sound_a;
    f->hit_sound_b = row->hit_sound_b;
    f->unk_7854 = row->unk_000E;
    f->unk_7858 = row->unk_000F;
    f->profile = (char *)(info = fighter_get_profile(f));
    f->unk_7840 = info->unk_0014;
    f->min_hold_distance = info->min_hold_distance / SC_MILLI;
    f->distance_scale = math_fixed12_to_float(info->distance_scale);
    fighter_pick_borrowed_style(f, 0);
    fighter_ringout_reset(f);
    fighter_clear_velocity(f);
    g_system.fighter_draw_flags[side] = 1;
}

void *fighter_get_profile(Fighter *f)
{
    int dress = f->costume;
    Body *body = &g_character_info_table[f->character.i_5C30];

    f->announcer_character = f->file_character = f->character.i_5C30;
    f->unk_5CD0 = ((Who *)f->setup_row)->unk_0010[dress];
    switch (f->character.i_5C30) {
    case SC_CHAR_MAXI_TWO_NUNCHAKU:
        f->file_character = 4;
        break;
    }
    return body;
}

void fighter_clear_style_lock(void)
{
    g_fighters[0].locked_style = g_fighters[1].locked_style = 0;
}

/* Edge Master and Inferno have no moves of their own: this picks the character whose style they fight with. A locked
 * style wins; practice copies the opponent, scenes and the last arcade stages have fixed choices, and otherwise
 * edgemaster_pick_style() decides. Every other character uses its own style. Returns 1 when a style was borrowed. */
int fighter_pick_borrowed_style(Fighter *f, int load)
{
    int who = f->character.i_5C30;
    int side = f->side;
    int next = -1;
    Who *row;
    Body *body;

    if (who != SC_CHAR_EDGE_MASTER && who != SC_CHAR_INFERNO) {
        f->style = f->character.i_5C30;
        f->style_row = 0;
        f->style_profile = 0;
        f->borrowed_style_kind = 0;
        return 0;
    }
    if (f->locked_style == -1) {
        next = f->style;
        goto set;
    }
    if (who == SC_CHAR_EDGE_MASTER)
        f->borrowed_style_kind = 1;
    else
        f->borrowed_style_kind = -1;
    clear_5D18(f);
    if (g_system.mode == SC_MODE_TITLE_LOGO) {
        next = f->style;
    } else if (g_match.rule == SC_RULE_PRACTICE) {
        Fighter *other = f->opponent;
        int his = other->character.i_5C30;
        int done = 0;

        while (!done) {
            next = character_pick_random(f, 0x8000);
            if (next != SC_CHAR_EDGE_MASTER && next != SC_CHAR_INFERNO)
                done = 1;
        }
        if (his == SC_CHAR_INFERNO || his == SC_CHAR_EDGE_MASTER) {
            if (f->side)
                next = other->style;
        } else
            next = other->character.i_5C30;
        goto set;
    } else if (f->locked_style) {
        next = f->locked_style;
    } else {
        switch (g_match.scene) {
        case SC_SCENE_INTRO_INFERNO:
            next = SC_CHAR_NIGHTMARE;
            goto set;
        case SC_SCENE_PROFILE:
            if (f->character.i_5C30 == SC_CHAR_EDGE_MASTER)
                next = SC_CHAR_KILIK;
            else
                next = SC_CHAR_NIGHTMARE;
            goto set;
        default:
            switch (g_match.rule) {
            case SC_RULE_ARCADE:
            case SC_RULE_TIME_ATTACK:
                if (!g_match.is_versus && g_match.round_number == 1) {
                    if (g_match.stage_number == INFERNO_ARCADE_STAGE) {
                        if (f->borrowed_style_kind > 0) {
                            if (f->control_type == SC_CONTROL_CPU)
                                next = SC_CHAR_KILIK;
                            else
                                next = SC_CHAR_HWANG;
                        } else
                            next = SC_CHAR_NIGHTMARE;
                        goto set;
                    } else if (g_match.stage_number == FINAL_ARCADE_STAGE) {
                        if (f->control_type == SC_CONTROL_CPU) {
                            next = SC_CHAR_NIGHTMARE;
                            goto set;
                        }
                    }
                }
                break;
            }
            next = edgemaster_pick_style(f);
            break;
        }
    }
set:
    f->style = next;
    f->style_row = row = &g_character_setup_table[next];
    f->style_profile = body = &g_character_info_table[next];
    f->moveset = row->moveset;
    f->move_family = row->unk_0008;
    f->body_parts_character = row->body_parts_character;
    f->unk_5C28 = row->unk_000A;
    f->body_parts_kind = g_character_body_parts_kind[f->body_parts_character];
    fighter_setup_look_limits(f, body);
    if (load) {
        fighter_load_motion_file(side, f->moveset);
        fighter_load_weapon_file(side, f->moveset, f->weapon_variant);
        fighter_reset_after_load(f);
    } else
        clear_5D18(f);
    row = f->style_row;
    f->hit_sound_a = row->hit_sound_a;
    f->hit_sound_b = row->hit_sound_b;
    f->unk_7854 = row->unk_000E;
    f->unk_7858 = row->unk_000F;
    f->locked_style = -1;
    return 1;
}

extern int rand(void);
extern int *g_look_ahead_move_header[2];
extern int g_look_ahead_motion_id[2];
extern int motion_id_get_pack(int id);
extern int motion_id_get_number(int id);
extern int motion_get_flags(int motion, int id);

void pose_overlay_clear(Fighter *f)
{
    f->pose_blend_mode = 0;
    f->pose_blend = f->pose_blend_step = 0.0f;
}

/* Pinning the hands and feet, and fading the pins. */
#define LIMBS 4
#define SCRIPTED_MOVE 0xffff
#define MOTION_LOOKS_AWAY 8
#define MOVE_NO_PINS_FIRST 0x1017
#define MOVE_NO_PINS_LAST 0x1036
#define RAND_BITS 0x7fff
#define RAND_SCALE 0.000030517578125f /* 1/32768 */
#define PIN_FADE_FRAMES 16.0f
#define MATRIX_POSITION 12
#define MATRIX_ROW_POSITION 3
#define FOOT_LIMB_2 3
#define BOTH_FEET 3
#define UNPINNED_FADE 0.25f
#define FOOT_PIN_KEEP 0.9921865f
#define DRIFT_KEEP 0.9375f

void pose_clear_limb_goals(Fighter *f)
{
    Vec4 *goal = f->limb_goals;
    Vec4 *drift = f->limb_goal_drift;
    int i;

    for (i = 0; i < LIMBS; i++, goal++, drift++) {
        goal->w = 0.0f;
        drift->x = drift->y = drift->z = 0.0f;
    }
}

void pose_overlay_start_fade(Fighter *f, float x)
{
    f->pose_blend_mode = 1;
    f->pose_blend = 1.0f;
    f->pose_blend_step = x;
}

extern int *g_look_ahead_move_header[2];
extern int g_look_ahead_motion_id[2];
extern int *move_get_header(Fighter *f, int n);

void pose_overlay_start_motion(Fighter *f, int move)
{
    int len;
    int *p;

    switch (g_match.scene) {
    case SC_SCENE_NAME_ENTRY:
    case SC_SCENE_GAME_OVER:
    case SC_SCENE_CHALLENGER:
    case SC_SCENE_CHALLENGER_AFTER_KO:
    case SC_SCENE_CHALLENGER_IN_REPLAY:
        return;
    }
    if (move == SCRIPTED_MOVE)
        move = f->next_move;
    f->pose_blend_mode = 2;
    f->pose_blend = 0.0f;
    len = f->tick_count - f->tick;
    f->pose_blend_step = 1.0f / (float)(len < 1 ? 1 : len);
    p = move_get_header(f, move);
    g_look_ahead_move_header[f->side] = p;
    g_look_ahead_motion_id[f->side] = ((unsigned short *)p)[4];
}

extern int motion_id_get_pack(int id);
extern int motion_id_get_number(int id);
extern int motion_get_flags(int motion, int k);
extern void pose_evaluate_to_buffer(int a, int b, int c, float x, int d, float y, float z,
                                    Fighter *f, void *out);

void pose_overlay_update_motion(Fighter *f)
{
    float x = f->angle;
    int look_mode = 0;
    int *p = g_look_ahead_move_header[f->side];
    int id = g_look_ahead_motion_id[f->side];
    int motion = f->motion_packs[motion_id_get_pack(id)];

    id = motion_id_get_number(id);
    if (motion_get_flags(motion, id) & MOTION_LOOKS_AWAY)
        look_mode = -1;
    if (*p & SC_MOVE_FLAG_LOOK)
        look_mode = 1;
    if (f->move_turn)
        f->angle += f->move_turn;
    else
        f->angle += f->motion_turn + f->motion_base_turn;
    pose_clear_limb_goals(f);
    model_set_look_target(f->side, look_mode, (Vec4 *)&f->opponent->pose_matrices[2].cur.x);
    pose_evaluate_to_buffer(motion, id, motion, 0.0f, id, 0.0f, 0.0f, f, &f->overlay_pose);
    f->pose_blend_source.g_7AE8 = &f->overlay_pose;
    f->angle = x;
}

extern int g_drag_node_table[];

void pose_pin_limbs_to_current(Fighter *f)
{
    Vec4 *goal = f->limb_goals;
    Vec4 *drift = f->limb_goal_drift;
    Mtx *nodes = (Mtx *)f->pose_matrices;
    int *node = g_drag_node_table;
    int state = f->move_id;
    int i;

    if (state >= MOVE_NO_PINS_FIRST && state <= MOVE_NO_PINS_LAST) {
        pose_clear_limb_goals(f);
        return;
    }
    for (i = 0; i < LIMBS; i++, goal++, drift++) {
        Mtx *node_matrix;

        node_matrix = &nodes[*node++];
        goal->w = 1.0f;
        goal->x = node_matrix->x;
        goal->y = node_matrix->y;
        goal->z = node_matrix->z;
        drift->w = ((float)(rand() & RAND_BITS) * RAND_SCALE + 1.0f) / PIN_FADE_FRAMES;
        drift->x = drift->y = drift->z = 0.0f;
    }
}

void pose_set_foot_pins(Fighter *f, int mode)
{
    int i;

    f->foot_pin_mode = mode;
    switch (f->foot_pin_mode) {
    case 0:
        f->foot_pinned[0] = f->foot_pinned[1] = 0;
        return;
    case 1:
        f->foot_pinned[0] = 1;
        f->foot_pinned[1] = 0;
        break;
    case 2:
        f->foot_pinned[0] = 0;
        f->foot_pinned[1] = 1;
        break;
    case BOTH_FEET:
        f->foot_pinned[0] = f->foot_pinned[1] = 1;
        break;
    }
    for (i = 0; i < 2; i++) {
        Vec4 *drift;
        Vec4 *pin;
        float *foot;

        if (i == 0) {
            pin = &f->foot_pin_a;
            drift = &f->limb_goal_drift[2];
            foot = (float *)((Mtx *)f->last_pose_matrices + SC_NODE_FOOT_1);
        } else {
            pin = &f->foot_pin_b;
            drift = &f->limb_goal_drift[FOOT_LIMB_2];
            foot = (float *)((Mtx *)f->last_pose_matrices + SC_NODE_FOOT_2);
        }
        foot += MATRIX_POSITION;
        if (f->foot_pinned[i]) {
            pin->w = f->foot_pinned[i];
            pin->x = foot[0];
            pin->y = foot[1];
            pin->z = foot[2];
            drift->w = 0.0f;
            drift->z = 0.0f;
            drift->y = 0.0f;
            drift->x = 0.0f;
        } else
            drift->w = UNPINNED_FADE;
    }
}
/* Pins a trail spot to the hand that holds it, and fades it. */
void pose_follow_foot_pins(Fighter *f)
{
    int i;
    Vec4 *to, *from;

    for (i = 0; i < 2; i++) {
        if (f->foot_pinned[i] != 0) {
            if (i == 0) {
                to = &f->foot_pin_a;
                from =
                    &((Vec4 *)((Mtx *)f->last_pose_matrices + SC_NODE_FOOT_1))[MATRIX_ROW_POSITION];
            } else {
                to = &f->foot_pin_b;
                from =
                    &((Vec4 *)((Mtx *)f->last_pose_matrices + SC_NODE_FOOT_2))[MATRIX_ROW_POSITION];
            }
            to->x = from->x;
            to->y = from->y;
            to->z = from->z;
            to->w *= FOOT_PIN_KEEP;
        }
    }
}

/* Moves the four trail spots by their drift, which slows down, until they have faded. */
void pose_update_limb_goal_drift(Fighter *f)
{
    int i;
    Vec4 *spot = f->limb_goals;
    Vec4 *drift = f->limb_goal_drift;

    for (i = 0; i < LIMBS; i++, spot++, drift++) {
        if (spot->w > 0.0f) {
            float left = spot->w - drift->w;
            spot->w = 0.0f > left ? 0.0f : left;
            spot->x = spot->x + drift->x;
            drift->x = drift->x * DRIFT_KEEP;
            spot->y += drift->y;
            drift->y *= DRIFT_KEEP;
            spot->z += drift->z;
            drift->z = drift->z * DRIFT_KEEP;
        }
    }
}

#define MIN(a, b) ((a) > (b) ? (b) : (a))

typedef struct {
    short hue, sat, value, unk_6;
} Hue;
typedef struct {
    char pad_00[34];
    short turn, x, y;
} Swing;

extern Hue g_costume_hue_table[];
#define HUE(n) (&g_costume_hue_table[n] + 1)
extern int g_system_region, g_system_mode;
extern int save_get_arcade_clear_count(int kind);
extern void color_hsv_to_rgb(int hue, int sat, int value);
extern void model_set_tint_yuv(int id, float r, float g, float b);
extern void model_set_look_limits(int id, int a, int b, short x, short y, int z, float scale);

/* Runs the glow: it grows or fades by its step and ends at nothing. */
void pose_overlay_update(Fighter *f)
{
    float now;

    if (f->pose_blend_delay > 0) {
        f->pose_blend_delay--;
        f->pose_blend = f->blend_rate = 0.0f;
        f->look_mode = f->last_look_mode = 0;
        return;
    }
    switch (f->pose_blend_mode) {
    case 0:
        f->pose_blend = 0.0f;
        return;
    case 1:
        while (0)
            ; /* SHC regalloc barrier */
        f->pose_blend_source.g_7AE8 = f->last_pose_matrices;
        break;
    case 2:
        pose_overlay_update_motion(f);
        break;
    }
    now = f->pose_blend;
    now += f->pose_blend_step;
    if (now > 1.0f)
        now = 1.0f;
    now = 0.0f > now ? 0.0f : now;
    if ((f->pose_blend = now) == 0.0f)
        f->pose_blend_mode = 0;
}

/* Tint of a costume: entries of g_costume_hue_table. A player picks one with the attack buttons held. */
#define TINT_CHOICES 8
#define TINT_CLEARED 8
#define ARCADE_CLEARS_NEEDED 100
#define TINT_BUTTON_SHIFT 7
#define TINT_BUTTON_MASK 7
#define TINT_ONE 0x1000
#define TINT_MORE 0x1800
#define TINT_LESS 0xa00
#define HUE_STEP 8
#define TINT_VALUE_SHIFT 4
#define TINT_VALUE_MAX 255

/* Picks the colour of the weapon's light: at random for the computer, by the buttons held for a player. */
void fighter_pick_tint_color(Fighter *f)
{
    int costume = f->costume;
    Hue *hue;
    Hue own;

    switch (f->character.i_5C30) {
    case SC_CHAR_SEUNG_MINA:
        break;
    case SC_CHAR_SOPHITIA:
        if (costume == 2)
            return;
        break;
    case SC_CHAR_XIANGHUA:
        switch (costume) {
        case 0:
        case 2:
            return;
        }
        break;
    default:
        return;
    }
    while (0)
        ; /* SHC regalloc barrier */
    switch (g_system_region) {
    case 0: {
        int tint = 0;

        if (f->control_type == SC_CONTROL_CPU) {
            int other = f->opponent->character.i_5C30;

            switch (f->character.i_5C30) {
            case SC_CHAR_SEUNG_MINA:
                switch (other) {
                case SC_CHAR_HWANG:
                    switch (rand() % 3) {
                    case 0:
                        tint = 5;
                        break;
                    case 1:
                        tint = 6;
                        break;
                    case 2:
                        tint = 7;
                        break;
                    }
                    break;
                case SC_CHAR_TAKI:
                    switch (rand() % 2) {
                    case 0:
                        tint = 2;
                        break;
                    case 1:
                        tint = 4;
                        break;
                    }
                    break;
                }
            case SC_CHAR_SOPHITIA:
                switch (other) {
                case SC_CHAR_MAXI:
                case SC_CHAR_KILIK:
                case SC_CHAR_IVY:
                    tint = rand() % TINT_CHOICES + 1;
                    break;
                case SC_CHAR_EDGE_MASTER:
                case SC_CHAR_VOLDO:
                case SC_CHAR_CERVANTES:
                    switch (rand() % 2) {
                    case 0:
                        tint = 2;
                        break;
                    case 1:
                        tint = 4;
                        break;
                    }
                    break;
                }
                break;
            case SC_CHAR_XIANGHUA:
                switch (other) {
                case SC_CHAR_MAXI:
                case SC_CHAR_KILIK:
                    switch (rand() % 2) {
                    case 0:
                        tint = 7;
                        break;
                    case 1:
                        tint = 1;
                        break;
                    }
                    break;
                case SC_CHAR_EDGE_MASTER:
                case SC_CHAR_VOLDO:
                case SC_CHAR_CERVANTES:
                    switch (rand() % 2) {
                    case 0:
                        tint = 2;
                        break;
                    case 1:
                        tint = 4;
                        break;
                    }
                    break;
                }
                break;
            }
            hue = HUE(tint);
        } else {
            unsigned int held = f->buttons_held.i_7888;
            int tint;
            int less, more;

            if ((held & SC_BTN_ALL) == SC_BTN_ALL &&
                save_get_arcade_clear_count(f->character.i_5C30) > ARCADE_CLEARS_NEEDED)
                tint = TINT_CLEARED;
            else
                tint = held >> TINT_BUTTON_SHIFT & TINT_BUTTON_MASK;
            own = *HUE(tint);
            hue = &own;
            less = (more = held & SC_PAD_UP, held & SC_PAD_DOWN);
            if (tint != 1) {
                if (more)
                    own.sat = own.sat * TINT_MORE / TINT_ONE;
                if (less)
                    own.sat = own.sat * TINT_LESS / TINT_ONE;
            } else {
                if (more)
                    own.value = own.value * TINT_MORE / TINT_ONE;
                if (less)
                    own.value = own.value * TINT_LESS / TINT_ONE;
            }
            if (held & SC_PAD_RIGHT)
                own.hue += HUE_STEP;
            if (held & SC_PAD_LEFT)
                own.hue -= HUE_STEP;
        }
        break;
    }
    default:
        if (0)
            f->buttons_held.i_7888 = (int)g_costume_hue_table; /* SHC regalloc barrier */
        hue = HUE(0);
        break;
    }

    if (g_system_mode == SC_MODE_OPENING)
        hue = HUE(0);
    color_hsv_to_rgb(hue->hue, hue->sat, MIN(hue->value >> TINT_VALUE_SHIFT, TINT_VALUE_MAX));
    model_set_tint_yuv(f->side, g_scratch_work.r, g_scratch_work.g, g_scratch_work.b);
}

/* How far the head can turn. */
#define ANGLE_12_SHIFT 4
#define LOOK_LIMIT 0x2000
#define LOOK_EASE 0.25f

/* Places the light of a swing. */
void fighter_setup_look_limits(Fighter *f, void *info)
{
    Swing *swing = info;
    short turn, x, y;

    (void)&turn, (void)&x, (void)&y;
    turn = -(swing->turn << ANGLE_12_SHIFT);
    y = swing->y << ANGLE_12_SHIFT;
    x = swing->x << ANGLE_12_SHIFT;
    model_set_look_limits(f->side, -LOOK_LIMIT, LOOK_LIMIT, x, y, turn, LOOK_EASE);
    f->look_offset_a = -(swing->turn / SC_FIXED_ONE);
    f->look_offset_b = 0.0f;
}

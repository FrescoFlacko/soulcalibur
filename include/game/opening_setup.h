/* Scene tasks at 8c0d6d40-8c0fdf40: the shared state, the fighters, the selection slots and the sprites. */
#ifndef BAND6_SCENE_H
#define BAND6_SCENE_H

#include "game/raw_access.h"

typedef struct {
    char pad_000[0x1D4];
    char *pose_matrices;                  /* bone matrices: 0x100, 0x1840 */
} FighterModel;

typedef struct Fighter {
    char pad_0000[0x2EC];
    float weapon_morph;
    char pad_02F0[0x24];
    float limb_goal_weight_a;
    char pad_0318[0xC];
    float limb_goal_weight_b;
    char pad_0328[0xC];
    float foot_pin_weight_a;
    char pad_0338[0xC];
    float foot_pin_weight_b;
    char pad_0348[0x8];
    int tumble_matrix;
    char pad_0354[0xC0];
    Vec4 wind;
    char pad_0424[0x57E8];
    int side;
    char pad_5C10[0x4];
    int control_type;
    char pad_5C18[0x18];
    int character;
    char pad_5C34[0x4];
    int costume;
    char pad_5C3C[0x80];
    int moveset;
    int file_character;
    char pad_5CC4[0x8];
    int selected_character;
    char pad_5CD0[0x8];
    int profile;
    char pad_5CDC[0x8];
    int on_right_side;
    char pad_5CE8[0x40];
    int style;
    char pad_5D2C[0x8];
    int opponent_side;
    struct Fighter *opponent;
    int body_parts_kind;
    int body_parts_character;
    int weapon_variant;
    char pad_5D48[0x4];
    int whip_extended;
    char pad_5D50[0x44];
    char *weapon_data;
    int active;
    FighterModel *model;
    int unk_5DA0;
    int unk_5DA4;
    char pad_5DA8[0x4];
    char *pose_matrices;
    char pad_5DB0[0x1B08];
    int input_enabled;
    float px;
    float py;
    float pz;
    char pad_78C8[0x2C];
    float rx;
    float ry;
    float rz;
    char pad_7900[0x4];
    float waist_turn;
    float heading;
    char pad_790C[0xF8];
    char *motion_id;
    char pad_7A08[0x48];
    char *motion_pack;
    char pad_7A54[0x18];
    int skip_cancel_rules;
    char pad_7A70[0x28];
    float unk_7A98;
    char pad_7A9C[0x1C];
    float end_frame;
    float frame;
    char pad_7AC0[0x1C];
    float pose_blend;
    char pad_7AE0[0x8];
    int pose_blend_source;
    char pad_7AEC[0x16C];
    int reaction;
    char pad_7C5C[0x8];
    int crouching;
    char pad_7C68[0x14];
    int throw_role;
    int guard;
    char pad_7C84[0xC];
    int attack_phase;
    char pad_7C94[0x1FC];
    int ringout_state;
    char pad_7E94[0x18];
    float ground_height;
    char pad_7EB0[0x38];
    int look_mode;
    int last_look_mode;
    char pad_7EF0[0x7BC];
    float hud_text_x;
    char pad_86B0[0x2C];
} Fighter;

typedef struct {
    int frame;
    int frame_2p;
    int fighter;
    int second_fighter;
    int fighter_count;
} SceneSlot;

typedef struct {
    char pad_00[0x0C];
    Mtx *mtx;
} SceneModel;

typedef struct {
    char pad_00[0x10];
    char *image_data;
} SceneCam;

struct Task;

typedef struct {
    int in_use;
    int pad_4;
} ScenePair;

typedef struct {
    int unk_0000;
    int unk_0004;
    int unk_0008;
    int unk_000C;
} SceneFiles;

typedef struct {
    char *body_data;
    char *pad_0004;
    char *pad_0008;
    char *face_data;
    char *archive;
    char *weapon_data;
    char *pad_0018;
    char *pad_001C;
    char *shadow_data;
} SceneArc;

typedef struct {
    char *weapon_data;
    int pad_0004;
    int pad_0008;
} SceneMotion;

typedef struct {
    char pad_0000[0x10];
    SceneFiles weapon_pack_load;
    char pad_0020[0x20];
    SceneArc human_files;
    char pad_0064[0x6C];
    SceneMotion weapon_motions[4];
    SceneCam cam[5];
    char pad_0164[0x12C];
    int frame;
    int cue_index[27];
    Vec3 fighter_pos;
    int unk_030C;
    Vec3 fighter_rot;
    char pad_031C[0x8];
    int cur;
    int next_slot;
    int unk_032C;
    int setup_step;
    int weapon_index;
    int motion_1p_stopped;
    int motion_2p_stopped;
    int camera_frame;
    ScenePair side_in_use[2];
    ScenePair weapon_in_use[2];
    char *body_buffers[2];
    char *image_buffers[2];
    char *face_buffers[2];
    char pad_037C[0x4];
    int weapon_pack_buffer;
    char pad_0384[0x8];
    char *archive;
    int work_top;
    int next_work_top;
    int work_base;
    char pad_039C[0x4];
    char *motion_pack;
    char pad_03A4[0xC];
    int tex[20];
    int scene_sides[36];
    float ground_scroll_speed;
    int scene_side;
    int setup_side;
    SceneSlot slot[34];
    char pad_0744[0xC];
    int setup_phase;
    int texture_entry_count;
    char pad_0758[0xC];
    int setup_current_slot;
    int stop_requested;
    struct Task *scene_task;
    int unk_0770;
    int unk_0774;
    int unk_0778;
    SceneModel *model[2];
    char pad_0784[0x38];
    unsigned int unk_07BC;
    int texture_counts[16];
    int texture_total;
    unsigned int nmtx[2];
    char pad_080C[0x100];
    int unk_090C;
    float logo_zoom_speed;
    float logo_zoom_step;
    float logo_zoom;
    float unk_091C;
    float unk_0920;
    int unk_0924;
    int load_error;
    char *scene_lights[33];
    int unk_09B0;
} SceneState;

typedef struct {
    int character;
    int draw_mode;
    int human_count;
    int unk_000C;
    char pad_0010[0x28C];
    int light_set;
    char pad_02A0[0x58];
    char *motion_id;
    char pad_02FC[0x34];
} SceneDef;

typedef struct Task {
    char next[8];
    struct Task *parent;
    char pad_0C[0x12 - 0x0C];
    short wait;
    int state;
    char pad_18[0x38 - 0x18];
    int param;
    int frames;                     /* frames run */
} Task;                             /* the work area follows it */

#define TASK_FRAMES(t) (*(unsigned int *)&(t)->frames)

typedef struct {
    int fighter;
    int mode;
    int sel;
    int step;
    float unk_10, unk_14, unk_18, unk_1C;
    float unk_20, unk_24, unk_28;
    char pad_2C[0x34 - 0x2C];
    float rot_x, rot_y, rot_z;
    int pad_40;
    float pos_x, pos_y, pos_z;
} SceneWork;

typedef struct {
    char pad_00[0x90];
} SceneView;

typedef struct {
    char pad_000[0x234];
    SceneView view[4];
} SceneCamera;

typedef struct {
    int mode;
    int mode_time;
    char pad_08[0x48 - 0x08];
    float target_x, target_y, target_z;
    int pad_54;
    float distance;
    int min_distance;
    float max_distance;
    int distance_speed;
    float pitch;
    char pad_6C[0x7C - 0x6C];
    float yaw;
    int yaw_speed;
    float ease_rate;
    char pad_88[0xA8 - 0x88];
    float roll;
} CameraState;

typedef struct {
    float x, y, z;
    float w, h;
    float tex;
    int u, v;
    int palette;
    float brightness;
    unsigned int rotation;
    char alpha;
} Quad;                             /* render_draw_palette_sprite draws it */

typedef struct {
    float x, y, z;
    float w, h;
    float tex;
    int u, v;
    float brightness;
    unsigned int rotation;
    char alpha;
} Sprite;                           /* render_draw_sprite draws it */

extern int g_opening_scene_order[];         /* scene order: which character each stage shows */
extern int g_opening_scene_def_ids[];         /* character to SceneDef */
extern SceneDef g_opening_scene_table[];
extern int g_system_fighter_draw_mode[];
extern signed char g_character_body_parts_kind[];
extern Fighter g_fighters[];
extern CameraState g_camera_state;
extern SceneState g_opening_state;
extern SceneCamera g_render_state;
extern Task *g_task_current;         /* the running task */
extern SceneWork *g_task_current_work;    /* its work area */

#define DEBUG_LOG if (0) debug_log_stub     /* compiled out, but it still keeps the call before it from being a tail call */

#define SEL (s->slot[s->cur])

extern int opening_nightmare_camera_init(void);
extern Task *task_create(int a, int b, void (*func)(void), void *name);
extern int opening_claim_scene_side(int sel);
extern void fade_start(int a, int b);
extern void wind_clear(void);
extern void camera_start_track(int n);
extern void weapon_reset_form(Fighter *p);
extern int opening_init_flip_tiles(SceneState *s);
extern int opening_init_light_beams(SceneState *s, Fighter *p);
extern void camera_reset(void);
extern void palette_load(char *p, int a, int b, int c);
extern void model_set_weapon_flex_enabled(int h, int n);
extern void task_destroy(Task *t, int n);
extern void debug_print_stub(char *fmt, ...);
extern void debug_log_stub(char *fmt, ...);
extern void model_set_weapon_color(int h, float x, float y, float z);
extern void camera_play_track(Fighter *p, float frame);
extern void opening_pose_fighter_1p(int sel, int frame, int n);
extern void opening_pose_fighter_2p(int sel, int frame, int n);
extern void opening_pose_fighter(Fighter *p, char *a, int b, int frame, int n);
extern void math_mtx_rot_zyx(Mtx *m, float x, float y, float z);
extern void model_draw_shape(SceneModel *model, SceneView *view);
extern void render_draw_palette_sprite(Quad *q);
extern void render_draw_sprite(Sprite *q);
extern float math_sin_turns(float x);

#endif

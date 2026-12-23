/* Scene tasks at 8c0ccf20-8c0d5f80: the shared state, the selection slots and the task they start. */
#ifndef BAND4_SCENE_H
#define BAND4_SCENE_H

#include "game/raw_access.h"

typedef struct {
    char pad_000[0x1D4];
    char *pose_matrices;                  /* bone matrices: 0x100, 0x1840 */
} FighterModel;

typedef struct Fighter {
    char pad_0000[0x414];
    Vec4 wind;
    char pad_424[0x5BF8 - 0x424];
    short unk_5BF8;
    short unk_5BFA;
    char pad_5BFC[0x5C0C - 0x5BFC];
    int side;
    char pad_5C10[0x5C30 - 0x5C10];
    int character;
    char pad_5C34[0x5D38 - 0x5C34];
    struct Fighter *opponent;       /* the other fighter in the scene */
    char pad_5D3C[0x5D98 - 0x5D3C];
    int active;                   /* 1 while a scene task runs the fighter */
    FighterModel *model;
    int unk_5DA0;
    int unk_5DA4;
    int hidden;
    char *pose_matrices;
    char *root_matrix;
    char *last_pose_matrices;                 /* bone matrix: 0x100 */
    char *last_root_matrix;
    char pad_5DBC[0x78BC - 0x5DBC];
    float px, py, pz;               /* 78BC */
    char pad_78C8[0x78F4 - 0x78C8];
    float rx, ry, rz;               /* 78F4 */
    char unk_7900[4];
    float waist_turn;
    float heading;
    char pad_790C[0x7E90 - 0x790C];
    int ringout_state;
    int fall_phase;
    int ringout_phase;
    int recovering;
    float smooth_edge_distance;
    char pad_7EA4[0x7EAC - 0x7EA4];
    float ground_height;
    char pad_7EB0[0x7EF0 - 0x7EB0];
    float look_x, look_y, look_z;
    char pad_7EFC[0x8028 - 0x7EFC];
    float camera_anchor_x, camera_anchor_y, camera_anchor_z;
    char pad_8034[0x8048 - 0x8034];
    float camera_follow_rate;
    char pad_804C[0x86DC - 0x804C];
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
    char pad_000[0x100];
    SceneCam cam[9];                /* 100 */
    char pad_1B4[0x290 - 0x1B4];
    int frame;                    /* frame number handed to the pose functions */
    char pad_294[0x300 - 0x294];
    Vec3 fighter_pos;
    int unk_30C;
    Vec3 fighter_rot;
    char pad_31C[0x324 - 0x31C];
    int cur;                        /* index of the slot in use */
    char pad_328[0x338 - 0x328];
    int motion_1p_stopped;
    int motion_2p_stopped;
    int camera_frame;
    ScenePair side_in_use[2];
    ScenePair weapon_in_use[2];
    char pad_364[0x390 - 0x364];
    int work_top;
    int next_work_top;
    char pad_398[0x3A4 - 0x398];
    int camera_track_data;
    char pad_3A8[0x3B0 - 0x3A8];
    int tex[(0x490 - 0x3B0) / 4];   /* 3B0 */
    float ground_scroll_speed;
    char pad_494[0x49C - 0x494];
    SceneSlot slot[2];
    char pad_4C4[0x760 - 0x4C4];
    int camera_track_data_2;
    int setup_current_slot;
    int stop_requested;                    /* set to stop the running scene */
    struct Task *scene_task;
    char pad_770[0x77C - 0x770];
    SceneModel *model[2];           /* 77C */
    char pad_784[0x804 - 0x784];
    unsigned int nmtx[2];           /* 804 */
} SceneState;

typedef struct Task {
    char pad_00[0x12];
    short wait;
    int state;
    char pad_18[0x20 - 0x18];
    float x, y, z, w;               /* 0x20 */
    char pad_30[0x38 - 0x30];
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
    int unk_08;
    char pad_0C[0x48 - 0x0C];
    float target_x, target_y, target_z;
    int pad_54;
    float distance;
    float min_distance;
    float max_distance;
    float distance_speed;
    float pitch, min_pitch, max_pitch;
    float pitch_speed;
    int stay_above_floor;
    float yaw;
    float yaw_speed;
    float ease_rate, angle_ease_rate, position_ease_rate;
    float shake_state;
    float shake_offset_x, shake_offset_y, shake_offset_z;
    float pad_A0;
    int last_mode;
    float roll;
    int pad_AC;
    int input_side;
    int input_locked;
    float pitch_offset, yaw_offset, roll_offset;
    float target_offset_x, target_offset_y, target_offset_z;
    float pad_D0, distance_offset;
    char pad_D8[0xEC - 0xD8];
    float smooth_pitch, smooth_yaw;
    float smooth_roll;
    int unk_F8;
    float view_pitch, view_yaw, view_roll;
    char pad_108[0x13C - 0x108];
    float eye_x, eye_y, eye_z;
} CameraState;

typedef struct {
    float x, y, z;
    float w, h;
    float tex;
    int u, v;
    int palette;
    float brightness;
    int rotation;
    char alpha;
} Quad;                             /* render_draw_palette_sprite draws it */

typedef struct {
    float x, y, z;
    float w, h;
    float tex;
    int u, v;
    float brightness;
    int rotation;
    char alpha;
} Sprite;                           /* render_draw_sprite draws it */

extern Fighter g_fighters[];
extern CameraState g_camera_state;
extern SceneState g_opening_state;
extern SceneCamera g_render_state;
extern Task *g_task_current;         /* the running task */
extern SceneWork *g_task_current_work;    /* its work area */

#define SEL (s->slot[s->cur])

extern int opening_nightmare_camera_init(void);
extern Task *task_create(int a, int b, void (*func)(), void *name);
extern void opening_claim_scene_side(int sel);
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
extern void model_set_weapon_color(int h, float x, float y, float z);
extern void camera_play_track(Fighter *p, float frame);
extern void opening_pose_fighter_1p(int sel, int frame, int n);
extern void opening_pose_fighter_2p(int sel, int frame, int n);
extern void opening_pose_fighter(Fighter *p, int a, int b, int frame, int n);
extern void math_mtx_rot_zyx(Mtx *m, float x, float y, float z);
extern void model_draw_shape(SceneModel *model, SceneView *view);
extern void render_draw_palette_sprite(Quad *q);
extern void render_draw_sprite(Sprite *q);
extern float math_sin_turns(float x);

#endif

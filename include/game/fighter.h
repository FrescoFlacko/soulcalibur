#ifndef GAME_MATCHED_FIGHTER_H
#define GAME_MATCHED_FIGHTER_H

/* Layouts seen by the units of 8C010380-8C048060. A field is named after its offset until its use is known.
 * Fighter is the per-player work area (two of them, at 8C24A958); it is the GameObject of include/game_object.h
 * with the fields these units use. */

/* SHC 5.1 built-in functions (the machine.h and private.h names) */
#define fsca(a, s, c) _builtin_fsca(a, s, c)
#define ftrv(s, d) _builtin_ftrv(s, d)
#define ld_ext(m) _builtin_ld_ext(m)
#define st_ext(m) _builtin_st_ext(m)
#define fsrra(x) _builtin_fsrra(x)
#define fipr(a, b) _builtin_fipr(a, b)
#define prefetch(p) _builtin_prefetch(p)
#define mtrx4mul(a, b) _builtin_mtrx4mul(a, b)
#define sqrt(x) _builtin_sqrtf(x)
#define fabs(x) _builtin_fabsf(x)

typedef struct Fighter Fighter;
typedef struct GameState GameState;
typedef struct System System;
typedef struct ColorWork ColorWork;
typedef struct GameTime GameTime;
typedef struct MessageSlot MessageSlot;
typedef struct MenuItem MenuItem;
typedef struct Mtx Mtx;
typedef struct IntVec IntVec;
typedef struct MtxPair MtxPair;
typedef struct Step Step;
typedef struct Object Object;
typedef struct ItemTable ItemTable;
typedef struct Item Item;
typedef struct Pose Pose;
typedef struct Model Model;
typedef struct Select Select;
typedef struct Entry Entry;
typedef struct Slot Slot;
typedef struct Glyph Glyph;
typedef struct Font Font;
typedef struct RecPart RecPart;
typedef struct Rec Rec;
typedef struct Replay Replay;
typedef struct Camera Camera;
typedef struct Shot Shot;
typedef struct TextWork TextWork;
typedef struct Pvr Pvr;
typedef struct Tex Tex;
typedef struct Mesh Mesh;
typedef struct Vec3 Vec3;
typedef struct Bone Bone;
typedef struct Ik Ik;
typedef struct Pad Pad;
typedef struct Profile Profile;
typedef struct Scene Scene;
typedef struct Light Light;
typedef struct Vec4 Vec4;
typedef struct Header Header;
typedef struct Shape Shape;
typedef struct Eye Eye;
typedef struct Part Part;
typedef struct Material Material;
typedef struct Index Index;
typedef struct Argb Argb;

struct Step {
    int power;
    short angle;
    short turn;
};

struct Fighter {
    char pad_0000[0x82];
    signed char unk_0082;
    char pad_0083[0x41];
    int unk_00C4;
    char pad_00C8[0x1A0];
    int attack_mask;
    char pad_026C[0xE4];
    int tumble_matrix;
    char pad_0354[0xC0];
    float wind_x;
    float wind_y;
    float wind_z;
    char pad_0420[0x57EC];
    int side;
    char pad_5C10[0x4];
    int control_type;
    char pad_5C18[0x18];
    int character;
    char pad_5C34[0x4];
    int costume;
    int history[32];
    char pad_5CBC[0x50];
    float glow_level;
    char pad_5D10[0x18];
    int style;
    char pad_5D2C[0xC];
    struct Fighter *opponent;
    char pad_5D3C[0x8];
    int weapon_variant;
    char pad_5D48[0x3C];
    int saved_character;
    int saved_costume;
    int saved_weapon_variant;
    char pad_5D90[0x8];
    int active;
    Model *model;
    char pad_5DA0[0xC];
    MtxPair *pose_matrices;
    Mtx *root_matrix;
    MtxPair *last_pose_matrices;
    Mtx *last_root_matrix;
    char pad_5DBC[0x1AA4];
    int attack_sound;
    int attack_sound_variant;
    int attack_sound_count;
    int hit_sound;
    int hit_sound_variant;
    int hit_sound_count;
    short gamepad_held;
    short gamepad_pressed;
    short unk_787C;
    short gamepad_repeat;
    char pad_7880[0x8];
    int buttons_held;
    char pad_788C[0xC];
    int stick;
    char pad_789C[0x6C];
    float heading;
    char pad_790C[0xF8];
    int motion_id;
    char pad_7A08[0xB4];
    float frame;
    char pad_7AC0[0x28];
    int pose_blend_source;
    char pad_7AEC[0x64];
    int guard_impact_move;
    char pad_7B54[0x10];
    char *move_headers[2];
    char *cancel_tables[2];
    char *link_tables[2];
    char *unk_7B7C[2];
    char *unk_7B84[2];
    char *attack_tables[2];
    char *throw_tables[2];
    char *reaction_tables_a[2];
    char *reaction_tables_b[2];
    char *reaction_tables_c[2];
    char *unk_7BB4[2];
    char *unk_7BBC[2];
    int unk_7BC4[2];
    char pad_7BCC[0x38];
    char *attack;
    char pad_7C08[0x28];
    int move_counts[2];
    char pad_7C38[0x4];
    int move_number;
    int move_bank;
    char pad_7C44[0x10];
    int is_running;
    int reaction;
    int lying_side;
    int back_turned;
    char pad_7C64[0x4];
    int lying;
    char pad_7C6C[0x10];
    int throw_role;
    char pad_7C80[0x8];
    int air_flags;
    char pad_7C8C[0x4];
    int attack_phase;
    char pad_7C94[0x24];
    int round_wins;
    int rounds_to_win;
    int unk_7CC0;
    int defeat_kind;
    int win_streak;
    signed char trail[64];
    int rounds_since_entry;
    char pad_7D10[0x4];
    float charge_level;
    float charge_rate;
    int charge_power;
    int charge_goal;
    int charge_state;
    int charge_time;
    int charge_params;
    int charge_buttons;
    float charge_first_frame;
    float charge_last_frame;
    float charge_speed;
    char pad_7D40[0x14];
    float life;
    float life_recovery;
    float max_life;
    char pad_7D60[0x1C];
    int attack_code;
    int attack_height;
    float attack_damage;
    char pad_7D88[0x8];
    char *incoming_attack;
    Step step[5];
    char pad_7DBC[0x4];
    float incoming_heading;
    int incoming_attack_code;
    int incoming_attack_height;
    int incoming_attack_mask;
    int incoming_attack_phase;
    float incoming_damage;
    char pad_7DD8[0x14];
    unsigned int attack_swing;
    char pad_7DF0[0x8];
    Step next_step[5];
    char pad_7E20[0x78];
    int ringout_phase;
    char pad_7E9C[0x10];
    float ground_height;
    char pad_7EB0[0x18];
    float run_buildup;
    float run_speed_scale;
    float unk_7ED0;
    float unk_7ED4;
    float movement_buildup;
    char pad_7EDC[0x4];
    float run_buildup_step;
    char pad_7EE4[0x4];
    int look_mode;
    char pad_7EEC[0x34];
    int guard_impact_on;
    int attack_power;
    char pad_7F28[0x44];
    int dim_state;
    char pad_7F70[0x4];
    float dim_level;
    float dim_target;
    char pad_7F7C[0x4];
    int first_hit_shake;
    char pad_7F84[0x10];
    float first_shake_wind_x;
    float first_shake_wind_y;
    float first_shake_wind_z;
    char pad_7FA0[0x34];
    int second_hit_shake;
    char pad_7FD8[0x10];
    float second_shake_wind_x;
    float second_shake_wind_y;
    float second_shake_wind_z;
    char pad_7FF4[0x88];
    unsigned char use_count[1000];
    char pad_8464[0x274];
    int pad_86D8;
};

struct GameState {
    unsigned short *pad[2];
    char pad_0008[0xC];
    short gamepad_held;
    short gamepad_pressed;
    short unk_0018;
    short gamepad_repeat;
    char pad_001C[0x48];
    int rule;
    char pad_0068[0x8];
    int round_number;
    int scene;
    int scene_time;
    char pad_007C[0x16];
    short clock_seconds;
    char pad_0094[0x2C];
    float fighter_distance;
    char pad_00C4[0x14];
    void *menu_fighter;
    char pad_00DC[0x48];
    int subtitle_state;
    int subtitle_time;
    int subtitle_text;
    char pad_0130[0xC];
    float solo_damage_scale;
    float versus_damage_scale;
    char pad_0144[0x50];
    int unk_0194;
    char pad_0198[0x14];
    int stage_id;
    char pad_01B0[0x11C];
    float wind_x;
    float wind_y;
    float wind_z;
    char pad_02D8[0x2C];
    int stage_number;
    int rounds_to_win;
    char pad_030C[0xC];
    int winner_side;
    char pad_031C[0xC];
    int is_versus;
    char pad_032C[0x20];
    float wind_strength;
    char pad_0350[0x8];
    float replay_position;
    char pad_035C[0x4];
    float replay_length;
    int replay_event_index;
    int replay_play_index;
    char pad_036C[0x4];
    Rec *record;
    int *event;
    char pad_0378[0x1C];
    int forced_counter_type;
    char pad_0398[0xC];
    int mission_condition;
    int mission_target_kind;
    int mission_target_side;
    char pad_03B0[0xC];
    Replay *replay;
    char pad_03C0[0x28];
    int menu_side;
};

struct Argb {
    int value;
};

struct System {
    int unk_0000;
    char pad_0004[0x2C];
    int unk_0030;
    char pad_0034[0x1C];
    unsigned short pad[2];
    char pad_0054[0xC];
    unsigned char key[64];
    int unk_00A0;
    int unk_00A4;
    int build_type;
    int frame;
    int mode;
    int mode_time;
    char pad_00B8[0x4];
    int return_mode;
    int previous_main_mode;
    char pad_00C4[0x18];
    int play_kind;
    int demo_kind;
    int attract_count;
    char pad_00E8[0x4];
    int language;
    int unk_00F0;
    int start_prompt;
    int unk_00F8;
    char pad_00FC[0x8];
    int sound_ready;
    int unk_0108;
    unsigned char machine_id[8];
    char pad_0114[0x4];
    int paused;
    char pad_011C[0x14];
    int pause_player;
    char pad_0134[0x4];
    int pause_allowed;
    int pause_menu_type;
    char pad_0140[0x4];
    int replay_on;
    int screen_visible;
    char pad_014C[0x8];
    int hits[2];
    int hits_15C[2];
    int skin_override[2];
    int fighter_alpha[2];
    int fighter_shade[2];
    int face_detail;
    char pad_0180[0xC];
    int stage_on;
    char pad_0190[0xC];
    int disc_only;
    char pad_01A0[0x4C];
    int unk_01EC;
    char pad_01F0[0x10];
    int save_reason;
    char pad_0204[0xC];
    int unk_0210;
    int settings_changed;
    char pad_0218[0x4];
    int active_fighters;
    int common_data_end;
    char pad_0224[0x1C];
    int busy[2];
    char pad_0248[0x38];
    int load_end;
    int second_load_end;
    char pad_0288[0x3C];
    float unk_02C4;
    float unk_02C8;
    int wipe_active;
    int wipe_time;
    float wipe_x;
    float wipe_y;
    float wipe_width;
    float wipe_height;
    float wipe_width_step;
    float wipe_height_step;
    float wipe_target_width;
    float wipe_target_height;
    char pad_02F4[0x10];
    float scene_brightness;
    float stage_brightness;
    char pad_030C[0x20];
    Argb clamp_max;
    char pad_0330[0x8];
    Argb clamp_min;
    int stage_light_on;
    char pad_0340[0xC];
    int unk_034C;
    int load_error;
    char pad_0354[0x16];
    short unk_036A;
    char pad_036C[0xC4];
    int vblank_count;
    int vblank_odd;
    char pad_0438[0x38];
    int unk_0470;
    int unk_0474;
};

struct ColorWork {
    int pad_0000;
};

struct GameTime {
    int ticks;
    short min;
    short sec;
    short frac;
    short overflow;
};

struct MessageSlot {
    char text[255];
    signed char terminator;
    int time;
    int color;
    short x;
    short y;
    int blink;
};

struct MenuItem {
    char *text;
    int value;
};

struct Vec3 {
    float x;
    float y;
    float z;
};

struct Mtx {
    Vec3 right;
    float w0;
    Vec3 up;
    float w1;
    Vec3 front;
    float w2;
    float x;
    float y;
    float z;
    float w;
};

struct IntVec {
    int x;
    int y;
    int z;
};

struct MtxPair {
    Mtx cur;
    Mtx next;
};

struct Object {
    char pad_0000[0x8];
    int pad_0008;
    ItemTable *table;
    char pad_0010[0x4];
    struct Object *parent;
    char pad_0018[0x8];
    int flags;
};

struct ItemTable {
    char pad_0000[0x8];
    Item *item;
};

struct Item {
    char pad_0000[0x14];
    int pad_0014;
};

struct Pose {
    Mtx root[2];
    Mtx mtx[94];
    Mtx shadow[10];
};

struct Header {
    int word[4];
};

struct Model {
    int unk_0000;
    int unk_0004;
    int unk_0008;
    Bone *bone;
    int unk_0010;
    int unk_0014;
    char pad_0018[0xA8];
    Header header;
    char pad_00D0[0xC8];
    union {
        signed char b_0198;
        unsigned char c_0198;
    } body_draw_mode;
    union {
        signed char b_0199;
        unsigned char c_0199;
    } body_shadow_mode;
    union {
        signed char b_019A;
        unsigned char c_019A;
    } weapon_draw_mode;
    union {
        signed char b_019B;
        unsigned char c_019B;
    } weapon_shadow_mode;
    char pad_019C[0x4];
    short body_part_count;
    char pad_01A2[0x4];
    short weapon_part_count;
    char pad_01A8[0x4];
    short shadow_part_count;
    char pad_01AE[0x2];
    int weapon_part_mask;
    char pad_01B4[0x18];
    union {
        signed char b_01CC;
        short s_01CC;
    } flash_shade;
    char pad_01CE[0x2];
    struct Fighter *skin;
    Pose *cur;
    Pose *prev;
    Mtx mtx_1DC;
    char pad_021C[0x14];
    union {
        int value;
        signed char byte[4];
    } color;
    Vec3 view;
    char pad_0240[0x8];
    signed char tint_u;
    signed char tint_y;
    signed char tint_v;
    signed char tint_y_copy;
    char pad_024C[0x20];
    short unk_026C;
    char pad_026E[0xE6E];
    Pose pose[2];
};

struct Select {
    int unk_0000;
    int ai_behavior;
    char pad_0008[0x14];
    int practice_menu_state;
    int unk_0020;
};

struct Entry {
    int pad_0000;
    char *text;
    char *name;
};

struct Slot {
    int state;
    float x;
    float y;
    char pad_000C[0x4];
    float alpha;
    float target_alpha;
    int color;
    char text[64];
};

struct Glyph {
    int pad_0000;
    char pad_0004[0x34];
    unsigned int right_edge;
    int pad_003C;
};

struct Font {
    char pad_0000[0x10];
    float scale;
    char pad_0014[0xC];
    Glyph glyph[1];
};

struct RecPart {
    int pad_0000;
    char pad_0004[0x1E8];
    unsigned short move;
    unsigned short frame;
};

struct Rec {
    RecPart part[2];
    unsigned short event;
    unsigned short pad_03E2;
};

struct Replay {
    char pad_0000[0x17AFE0];
    Rec rec[600];
    int event[4096];
};

struct Camera {
    int mode;
    char pad_0004[0x54];
    float distance;
    char pad_005C[0xC];
    float pitch;
    char pad_006C[0x10];
    float yaw;
    char pad_0080[0x8C];
    int view_matrix;
};

struct Shot {
    unsigned short target_ease;
};

struct TextWork {
    char pad_0000[0x4];
    char text[7][64];
    int color[7];
};

struct Light {
    int pad_0000[16];
};

struct Pvr {
    char pad_0000[0x18];
    float screen_scale_x;
    float screen_scale_y;
    char pad_0020[0x4];
    Scene *scene;
    Tex *tex;
    int unk_002C;
    int position_list;
    int model_list;
    char pad_0038[0x4];
    short ring_edge_count;
    short position_count;
    short texture_count;
    char pad_0042[0x6];
    short stage_draw_mask;
    short stage_draw_mode;
    char pad_004C[0x4];
    Vec4 *vertex;
    Mtx mtx_54;
    char pad_0094[0x80];
    Mtx mtx_114;
    char pad_0154[0x290];
    Mtx mtx_3E4;
    Mtx mtx_424;
    char pad_0464[0x10];
    int unk_0474;
    char pad_0478[0x2EC];
    Light light[3];
};

struct Tex {
    int pad_0000[8];
};

struct Mesh {
    int unk_0000[2];
    short kind;
    char pad_000A[0x14];
    unsigned short pad_001E;
};

struct Bone {
    int pad_0000;
    char pad_0004[0x4];
    Ik *ik;
    char pad_000C[0x4];
    short rot_x;
    short rot_y;
    short rot_z;
    char pad_0016[0x2];
    short pos_x;
    short pos_y;
    short pos_z;
    short parent;
};

struct Ik {
    short kind;
    signed char target;
    signed char base;
    float rate;
};

struct Pad {
    unsigned short pad_0000;
    unsigned short pad_0002;
};

struct Profile {
    char *name;
};

struct Scene {
    char pad_0000[0x8];
    unsigned char blue;
    unsigned char green;
    unsigned char red;
    char pad_000B[0x13];
    unsigned short version;
    Mesh layer[5];
};

struct Vec4 {
    float x;
    float y;
    float z;
    float w;
};

struct Part {
    char pad_0000[0x1C];
    int pad_001C;
};

struct Shape {
    char pad_0000[0xC];
    Mtx *mtx;
    Material *mat;
    char pad_0014[0xC];
    Part part[1];
};

struct Eye {
    Mtx mtx_0;
    Mtx mtx_40;
};

struct Material {
    char pad_0000[0x28];
    Header header;
    int pad_0038[2];
};

struct Index {
    char pad_0000[0x4];
    int pad_0004;
};
#endif

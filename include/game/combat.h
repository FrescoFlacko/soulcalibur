#ifndef GAME_COMBAT_H
#define GAME_COMBAT_H

/* Layouts used by the wave 2 units of 8C010380-8C038380. A field is named after its offset until its use is
 * known. Fighter is the per-player work area (two of them, at 8C24A958). */

/* SHC 5.1 built-in functions (the machine.h, private.h and math.h names) */
#define fsca(a, s, c) _builtin_fsca(a, s, c)
#define ftrv(s, d) _builtin_ftrv(s, d)
#define ld_ext(m) _builtin_ld_ext(m)
#define sqrt(x) _builtin_sqrtf(x)

typedef struct Fighter Fighter;
typedef struct GameState GameState;
typedef struct System System;
typedef struct ColorWork ColorWork;
typedef struct GameTime GameTime;
typedef struct Mtx Mtx;
typedef struct IntVec IntVec;
typedef struct MtxPair MtxPair;
typedef struct Step Step;
typedef struct Object Object;
typedef struct ItemTable ItemTable;
typedef struct Item Item;
typedef struct Pose Pose;
typedef struct Model Model;
typedef struct RecPart RecPart;
typedef struct Rec Rec;
typedef struct Replay Replay;
typedef struct Camera Camera;
typedef struct Shot Shot;
typedef struct Vec3 Vec3;
typedef struct Bone Bone;
typedef struct Ik Ik;
typedef struct Vec4 Vec4;
typedef struct Header Header;
typedef struct Argb Argb;
typedef struct Select Select;
typedef struct RowTable RowTable;
typedef struct Row8 Row8;
typedef struct Row16 Row16;
typedef struct Dash Dash;
typedef struct Shake Shake;
typedef struct Hist Hist;
typedef struct CamRow CamRow;
typedef struct MoveInfo MoveInfo;
typedef struct Tape Tape;
typedef struct Key Key;
typedef struct KeySet KeySet;
typedef struct Copy Copy;
typedef struct Hit Hit;
typedef struct Title Title;
typedef struct Link Link;
typedef struct Span Span;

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

struct Step {
    int power;
    short angle;
    short turn;
};

struct Vec4 {
    float x;
    float y;
    float z;
    float w;
};

struct Dash {
    float pad_00;
    float pad_04;
    int pad_08;
    float pad_0C;
    float pad_10;
};

struct Shake {
    int on;
    int time;
    char pad_0008[0x48];
    int pad_0050;
};

struct Hist {
    unsigned char dir;
    unsigned char button;
};

struct Fighter {
    float push_share;
    int ring_edge_mode;
    char pad_0008[0x268];
    int push_mode;
    unsigned int node_flag_bits;
    char pad_0278[0xC];
    float edge_angle;
    char pad_0288[0xC];
    Vec4 edge_contacts[4];
    float unk_02D4[2];
    float unk_02DC[4];
    char pad_02EC[0x8];
    float motion_turn;
    float motion_hip_x;
    char pad_02FC[0x4];
    float motion_hip_z;
    char pad_0304[0x4];
    Vec4 limb_goals[2];
    Vec4 foot_pin_a;
    Vec4 foot_pin_b;
    char pad_0348[0xC];
    Mtx mtx_354;
    Mtx mtx_394;
    Mtx mtx_3D4;
    char pad_0414[0x10];
    float push_weight;
    float tumble_spin_x;
    float tumble_spin_y;
    float tumble_spin_z;
    char pad_0434[0x54EC];
    int trail_index;
    Vec4 trail_points[4];
    char pad_5964[0x2A8];
    int side;
    char pad_5C10[0x4];
    int control_type;
    int ai_behavior;
    int ai_difficulty;
    int ai_stage;
    char pad_5C24[0xC];
    union {
        signed char b_5C30;
        int i_5C30;
    } character;
    char pad_5C34[0x4];
    int costume;
    int history[32];
    char pad_5CBC[0x1C];
    char *profile;
    char pad_5CDC[0x4];
    float mass_ratio;
    int on_right_side;
    char pad_5CE8[0xC];
    int continue_state;
    int continue_timer;
    int join_locked;
    int glow_hue;
    int glow_sat;
    int glow_value;
    float glow_level;
    int body_file_key;
    char pad_5D14[0x4];
    int motion_file_key;
    char pad_5D1C[0x4];
    int weapon_file_key;
    char pad_5D24[0x4];
    int style;
    char pad_5D2C[0x8];
    int opponent_side;
    struct Fighter *opponent;
    char pad_5D3C[0x18];
    int form_time;
    int visible_parts;
    Dash dash[2];
    char pad_5D84[0x14];
    int active;
    Model *model;
    char pad_5DA0[0xC];
    MtxPair *pose_matrices;
    Mtx *root_matrix;
    MtxPair *last_pose_matrices;
    Mtx *last_root_matrix;
    int overlay_pose;
    char pad_5DC0[0x1A84];
    float voice_tone;
    float voice_tone_base;
    char pad_784C[0x2C];
    unsigned short gamepad_held;
    unsigned short gamepad_pressed;
    char pad_787C[0xC];
    union {
        int i_7888;
        unsigned int u_7888;
    } buttons_held;
    union {
        int i_788C;
        unsigned int u_788C;
    } buttons_mirrored;
    union {
        int i_7890;
        unsigned int u_7890;
    } buttons_pressed;
    char pad_7894[0x4];
    union {
        signed char b_7898;
        int i_7898;
    } stick;
    int stick_pressed;
    int attack_held;
    int attack_pressed;
    int vertical_button_a;
    int vertical_button_b;
    int vertical_stick_a;
    int vertical_stick_b;
    int input_enabled;
    Vec4 pos;
    Vec4 last_pos;
    float height_offset;
    float depth_offset;
    float lowest_y;
    int lowest_node;
    float highest_y;
    int highest_node;
    float pitch;
    float angle;
    float roll;
    char pad_7900[0x4];
    float waist_turn;
    float heading;
    float body_angle;
    char pad_7910[0x4];
    float motion_base_turn;
    char pad_7918[0x10];
    float lying_roll;
    float lying_pitch;
    float last_lying_roll;
    float last_lying_pitch;
    int lying_roll_direction;
    int lying_pitch_direction;
    float move_turn;
    float lying_angle;
    char pad_7948[0x4];
    int lying_roll_quadrant;
    int lying_pitch_quadrant;
    int homing_enabled;
    char pad_7958[0x20];
    int homing_active;
    char pad_797C[0x8];
    float center_distance;
    float velocity_x;
    float velocity_y;
    float velocity_z;
    char pad_7994[0x4];
    float move_velocity_x;
    float move_velocity_y;
    float move_velocity_z;
    char pad_79A4[0x4];
    float gravity;
    float gravity_limit;
    float ground_friction;
    float last_move_x;
    float last_move_y;
    char pad_79BC[0x8];
    float smooth_move_x;
    char pad_79C8[0xC];
    float approach_delta;
    float smooth_approach_delta;
    char pad_79DC[0x44];
    int motion_packs[2];
    char pad_7A28[0x38];
    int motion_status;
    char pad_7A64[0x14];
    int next_move;
    char pad_7A7C[0x10];
    int last_move_number;
    char pad_7A90[0x4];
    int follow_header;
    char pad_7A98[0x4];
    int unk_7A9C;
    int early_end_frame;
    char pad_7AA4[0x4];
    float speed;
    float target_speed;
    float speed_loss;
    float start_frame;
    float end_frame;
    float frame;
    float frames_played;
    float last_frame;
    int tick;
    int tick_count;
    int ticks_played;
    char pad_7AD4[0x8];
    float pose_blend;
    float pose_blend_step;
    int pose_blend_mode;
    void *pose_blend_source;
    int pose_blend_delay;
    char pad_7AF0[0x4];
    Vec4 limb_goal_drift[4];
    int foot_pin_mode;
    int foot_pinned[2];
    char pad_7B40[0x24];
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
    char pad_7BCC[0x4];
    unsigned char *move_header;
    char pad_7BD4[0x8];
    Link *link;
    char pad_7BE0[0x24];
    char *attack;
    char pad_7C08[0x28];
    int move_counts[2];
    int move_id;
    int move_number;
    int move_bank;
    char pad_7C44[0x4];
    int move_flags;
    char pad_7C4C[0x8];
    int is_running;
    int reaction;
    int lying_side;
    int back_turned;
    int crouching;
    int lying;
    int airborne;
    char pad_7C70[0xC];
    int throw_role;
    int guard;
    char pad_7C84[0x4];
    int air_flags;
    int outside_active_frames;
    int attack_phase;
    char pad_7C94[0x24];
    int round_wins;
    char pad_7CBC[0x4];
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
    char pad_7D2C[0x4];
    int charge_buttons;
    float charge_first_frame;
    char pad_7D38[0x4];
    float charge_speed;
    float charge_limit;
    char pad_7D44[0x10];
    float life;
    float life_recovery;
    char pad_7D5C[0x4];
    float attack_scale;
    char pad_7D64[0x4];
    float knockback_scale;
    char pad_7D6C[0x28];
    Step step[5];
    char pad_7DBC[0x14];
    int incoming_attack_phase;
    char pad_7DD4[0x4];
    int contact_point[4];
    int contact_bone;
    char pad_7DEC[0x4];
    float attack_swing_pitch;
    float attack_swing_yaw;
    Step next_step[5];
    char pad_7E20[0x4];
    int hit_locks_guard_height;
    char pad_7E28[0x4];
    int hit_stance_rule;
    int move_stance_rule;
    float damage;
    float pending_damage;
    char pad_7E3C[0x1C];
    int combo_count;
    int air_combo_count;
    int counter_kind;
    char pad_7E64[0x24];
    Span *span;
    char pad_7E8C[0x4];
    int ringout_state;
    char pad_7E94[0x4];
    int ringout_phase;
    char pad_7E9C[0x14];
    float frames_to_landing;
    char pad_7EB4[0x18];
    float run_speed_scale;
    char pad_7ED0[0x4];
    float unk_7ED4;
    char pad_7ED8[0x10];
    int look_mode;
    char pad_7EEC[0x38];
    int attack_power;
    char pad_7F28[0x44];
    int dim_state;
    int dim_time;
    float dim_level;
    float dim_target;
    float dim_step;
    Shake first_hit_shake;
    Shake second_hit_shake;
    char pad_8028[0x54];
    unsigned char use_count[1000];
    Hist hist[256];
    int history_index;
    int dir_time[10];
    float tracked_x;
    float tracked_y;
    float tracked_z;
    char pad_869C[0x10];
    float hud_text_x;
    char pad_86B0[0x8];
    float motion_rate;
    char pad_86BC[0x10];
    int mission_glow;
    int life_steal_on;
    char pad_86D4[0x4];
    int pad_86D8;
};

struct Key {
    short unk_0000;
    short unk_0002;
    short unk_0004;
    short unk_0006;
};

struct KeySet {
    Key key[11];
};

struct GameState {
    unsigned short *pad[4];
    char pad_0010[0x6];
    unsigned short gamepad_pressed;
    char pad_0018[0x4C];
    int rule;
    char pad_0068[0x4];
    int paused;
    int round_number;
    int scene;
    int scene_time;
    char pad_007C[0x10];
    int clock;
    char pad_0090[0x2];
    short clock_seconds;
    char pad_0094[0x4];
    int total_time;
    char pad_009C[0x6];
    short total_time_overflow;
    char pad_00A4[0xC];
    int stage_time;
    char pad_00B4[0x8];
    int body_push_on;
    char pad_00C0[0x4];
    float fighter_angle;
    char pad_00C8[0xC];
    struct Fighter *player_fighter;
    char pad_00D8[0x14];
    int info_panel_enabled;
    char pad_00F0[0x24];
    float inferno_level;
    char pad_0118[0x4];
    int unk_011C;
    char pad_0120[0x10];
    int solo_rounds;
    char pad_0134[0x4];
    int round_seconds;
    char pad_013C[0x14];
    int ai_behavior;
    char pad_0154[0x1C];
    int attack_guard_point_enabled;
    char pad_0174[0x3C];
    int stage_base_index;
    char pad_01B4[0x10];
    KeySet set[3];
    char pad_02CC[0x14];
    float fall_level;
    char pad_02E4[0x4];
    CamRow *start_positions;
    char pad_02EC[0x18];
    int stage_number;
    char pad_0308[0x18];
    int continue_side;
    char pad_0324[0x4];
    int is_versus;
    int round_was_versus;
    int last_is_versus;
    char pad_0334[0x8];
    int streak_side;
    char pad_0340[0x8];
    int counter_scales;
    char pad_034C[0x8];
    int replay_recording;
    float replay_position;
    char pad_035C[0x4];
    float replay_length;
    char pad_0364[0x4];
    int replay_play_index;
    int replay_mode;
    Rec *record;
    int *event;
    char pad_0378[0x1C];
    int forced_counter_type;
    char pad_0398[0xC];
    int mission_condition;
    char pad_03A8[0x14];
    Replay *replay;
};

struct Argb {
    int value;
};

struct System {
    int unk_0000;
    char pad_0004[0x4C];
    unsigned short pad[2];
    char pad_0054[0xC];
    unsigned char key[64];
    char pad_00A0[0x8];
    int build_type;
    int frame;
    int mode;
    int mode_time;
    int previous_mode;
    char pad_00BC[0x4];
    int previous_main_mode;
    int frame_bit_1;
    int frame_bit_2;
    int frame_bit_4;
    int frame_bit_8;
    int frame_bit_16;
    int frame_bit_32;
    int play_kind;
    int demo_kind;
    char pad_00E4[0x4];
    int region;
    char pad_00EC[0x8];
    int start_prompt;
    int unk_00F8;
    int soft_reset_enabled;
    int exit_requested;
    int sound_ready;
    char pad_0108[0x4];
    unsigned char machine_id[8];
    int game_frame;
    int paused;
    int pause_menu_open;
    char pad_0120[0xC];
    int pause_delay;
    char pad_0130[0x8];
    int pause_allowed;
    char pad_013C[0x8];
    int replay_on;
    int screen_visible;
    char pad_014C[0x8];
    int hits[2];
    int fighter_draw_flags[2];
    int skin_override[2];
    int fighter_alpha[2];
    int fighter_shade[2];
    int face_detail;
    char pad_0180[0x8];
    int unk_0188;
    int stage_on;
    char pad_0190[0x24];
    int body_file_source[2];
    char pad_01BC[0x10];
    int motion_file_source[2];
    char pad_01D4[0x10];
    int weapon_file_source[2];
    int unk_01EC;
    char pad_01F0[0x24];
    int settings_changed;
    char pad_0218[0x8];
    int common_data_end;
    char pad_0224[0x1C];
    int busy[2];
    char pad_0248[0x38];
    int load_end;
    int second_load_end;
    char pad_0288[0x6C];
    float brightness;
    char pad_02F8[0xC];
    float scene_brightness;
    char pad_0308[0x10];
    int fade_kind;
    float fade_level;
    float fade_step;
    short clamp_max_hue;
    short clamp_max_sat;
    short clamp_max_value;
    char pad_032A[0x2];
    Argb clamp_max;
    short clamp_min_hue;
    short clamp_min_sat;
    short clamp_min_value;
    char pad_0336[0x2];
    Argb clamp_min;
    int stage_light_on;
    char pad_0340[0x8];
    signed char model_red;
    signed char model_green;
    signed char model_blue;
    char pad_034B[0x11D];
    int background_color;
};

struct ColorWork {
    int pad_0000;
    char pad_0004[0xC];
    int red;
    int green;
    int blue;
    char pad_001C[0x148];
    int has_last_pick;
    int last_pick;
};

struct GameTime {
    char pad_0000[0x4];
    short min;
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
    char pad_0000[0xC];
    Bone *bone;
    char pad_0010[0xB0];
    Header header;
    char pad_00D0[0x104];
    Pose *cur;
    Pose *prev;
    Mtx mtx_1DC;
    char pad_021C[0x14];
    union {
        int value;
        signed char byte[4];
    } color;
    Vec3 view;
    char pad_0240[0xE9C];
    Pose pose[2];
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
    int mode_time;
    char pad_0008[0x40];
    float target_x;
    float target_y;
    float target_z;
    char pad_0054[0x4];
    float distance;
    char pad_005C[0xC];
    float pitch;
    float min_pitch;
    float max_pitch;
    char pad_0074[0x4];
    int stay_above_floor;
    float yaw;
    char pad_0080[0x4];
    float ease_rate;
    float angle_ease_rate;
    float position_ease_rate;
    char pad_0090[0x14];
    int last_mode;
    char pad_00A8[0x58];
    float view_yaw;
    char pad_0104[0x48];
    int unk_014C;
    char pad_0150[0x4];
    int unk_0154;
    int unk_0158;
};

struct Shot {
    unsigned short target_ease;
    unsigned short distance_ease;
    unsigned short yaw_ease;
    unsigned short pitch_ease;
    unsigned short start_distance;
    unsigned short end_distance;
    short start_height;
    short end_height;
    short start_yaw;
    short end_yaw;
    short start_pitch;
    short end_pitch;
};

struct Bone {
    int pad_0000;
    char pad_0004[0x4];
    Ik *ik;
    char pad_000C[0x12];
    short parent;
};

struct Ik {
    short kind;
    signed char target;
    signed char base;
    float rate;
};

struct Select {
    RowTable *rows;
    char pad_0004[0x24];
    int record_state;
    int record_time;
    char pad_0030[0x90];
    int team_size[2];
    char pad_00C8[0x9C];
    unsigned short player_team_characters[16];
    unsigned short player_team_costumes[16];
    unsigned short player_team_styles[16];
    char pad_01C4[0x20];
    unsigned short enemy_team_characters[16];
    unsigned short enemy_team_costumes[16];
    unsigned short enemy_team_styles[16];
    unsigned short enemy_team_metal[16];
    int mission_seconds;
    char pad_0268[0x4];
    int round_time_rule;
    int added_seconds;
    int round_time_ready;
    int condition_counts[2];
    int condition_counters[2][16];
    float condition_values[2][16];
    int condition_labels[2];
    float life_steal_scale;
    Vec4 drift[2];
    float drift_decay[2];
    char pad_03B4[0x14];
    int enemy_defeats;
    int max_attack_level[2];
    char condition_text[2][64];
};

struct Row8 {
    unsigned short pad_0[2];
    short start_life;
    short next_round_life;
};

struct Row16 {
    unsigned short codes[2];
    float attack_scale;
    float defense_scale;
    short start_life;
    short next_round_life;
};

struct RowTable {
    Row8 row8[8];
    Row16 row16[1];
};

struct CamRow {
    short x;
    short z;
    unsigned short dist;
    unsigned short angle;
};

struct MoveInfo {
    int flags;
    char pad_0004[0xF];
    unsigned char unk_0013;
};

struct Tape {
    int unk_0000;
    char pad_0004[0x30];
    unsigned short now[120];
    unsigned short on[120];
};

struct Copy {
    int pad_0000;
    char pad_0004[0xA];
    unsigned short pad_000E;
    int red;
    int green;
    int blue;
    char pad_001C[0xFC];
    int wind_setup;
};

struct Hit {
    int kind;
    int time;
    float level;
    float pitch;
    float yaw;
    char pad_0014[0x10];
    float amplitude;
    int pad_0028;
};

struct Title {
    int unk_0000[2];
    int unk_0008;
    char pad_000C[0x144];
    float pad_0150[2];
    char pad_0158[0x120];
    int pad_0278[2];
};

struct Link {
    signed char kind;
    signed char test;
    unsigned short key;
    unsigned short next;
    unsigned short arg;
};

struct Span {
    float unk_00;
    float pad_04;
};

#endif

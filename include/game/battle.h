#ifndef GAME_BATTLE_H
#define GAME_BATTLE_H

/* Battle and fighter combat layouts (0x8C010380-0x8C02E6C0). A field is named after its offset until its use is
 * known; a union lists the types the code reads it with. */

/* SHC 5.1 built-in functions (the machine.h, private.h and math.h names) */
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

typedef struct Vec3 Vec3;
typedef struct Mtx Mtx;
typedef struct Step Step;
typedef struct Vec4 Vec4;
typedef struct Dash Dash;
typedef struct Shake Shake;
typedef struct Hist Hist;
typedef struct Fighter Fighter;
typedef struct Key Key;
typedef struct KeySet KeySet;
typedef struct GameState GameState;
typedef struct Argb Argb;
typedef struct System System;
typedef struct ColorWork ColorWork;
typedef struct GameTime GameTime;
typedef struct IntVec IntVec;
typedef struct MtxPair MtxPair;
typedef struct Object Object;
typedef struct ItemTable ItemTable;
typedef struct Item Item;
typedef struct Pose Pose;
typedef struct Header Header;
typedef struct Model Model;
typedef struct RecPart RecPart;
typedef struct Rec Rec;
typedef struct Replay Replay;
typedef struct Camera Camera;
typedef struct Shot Shot;
typedef struct Bone Bone;
typedef struct Ik Ik;
typedef struct Select Select;
typedef struct Row8 Row8;
typedef struct Row16 Row16;
typedef struct RowTable RowTable;
typedef struct CamRow CamRow;
typedef struct MoveInfo MoveInfo;
typedef struct Tape Tape;
typedef struct Copy Copy;
typedef struct Hit Hit;
typedef struct Title Title;
typedef struct Link Link;
typedef struct Span Span;
typedef struct MessageSlot MessageSlot;
typedef struct MenuItem MenuItem;
typedef struct Entry Entry;
typedef struct Slot Slot;
typedef struct Glyph Glyph;
typedef struct Font Font;
typedef struct TextWork TextWork;
typedef struct Light Light;
typedef struct Pvr Pvr;
typedef struct Tex Tex;
typedef struct Mesh Mesh;
typedef struct Pad Pad;
typedef struct Scene Scene;
typedef struct Part Part;
typedef struct Shape Shape;
typedef struct Eye Eye;
typedef struct Material Material;
typedef struct Index Index;
typedef struct Drill Drill;
typedef struct MoveTable MoveTable;
typedef struct Damage Damage;
typedef struct Who Who;
typedef struct Body Body;
typedef struct {
    unsigned char at, op;
    short arg;
} Cmd;
typedef struct {
    float a, b;
    int n;
    float c, d;
} Blur;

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
    float pad_0000;
    float pad_0004;
    int pad_0008;
    float pad_000C;
    float pad_0010;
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
    char pad_0008[0x7A];
    signed char unk_0082;
    char pad_0083[0x21];
    short unk_00A4;
    char pad_00A6[0x1E];
    int unk_00C4;
    char pad_00C8[0x68];
    int unk_0130;
    char pad_0134[0x68];
    float unk_019C;
    char pad_01A0[0x60];
    float unk_0200;
    char pad_0204[0x60];
    int body_mask;
    int attack_mask;
    int target_mask;
    int push_mode;
    unsigned int node_flag_bits;
    char pad_0278[0x8];
    float edge_distance;
    float edge_angle;
    char pad_0288[0xC];
    Vec4 edge_contacts[4];
    float unk_02D4[2];
    float unk_02DC[4];
    float weapon_morph;
    char pad_02F0[0x4];
    float motion_turn;
    float motion_hip_x;
    char pad_02FC[0x4];
    float motion_hip_z;
    char pad_0304[0x4];
    Vec4 limb_goals[2];
    Vec4 foot_pin_a;
    Vec4 foot_pin_b;
    char pad_0348[0x4];
    float unk_034C;
    int tumble_matrix;
    Mtx mtx_354;
    Mtx mtx_394;
    Mtx mtx_3D4;
    float wind_x;
    float wind_y;
    float wind_z;
    char pad_0420[0x4];
    float push_weight;
    float tumble_spin_x;
    float tumble_spin_y;
    float tumble_spin_z;
    char pad_0434[0x54EC];
    int trail_index;
    Vec4 trail_points[4];
    char pad_5964[0x2A0];
    int damage_taken;
    int damage_dealt;
    int side;
    int player_number;
    int control_type;
    int ai_behavior;
    int ai_difficulty;
    int ai_stage;
    int saved_control_type;
    int unk_5C28;
    int borrowed_style_kind;
    union {
        signed char b_5C30;
        int i_5C30;
    } character;
    char pad_5C34[0x4];
    int costume;
    int history[32];
    int moveset;
    int file_character;
    int move_family;
    int announcer_character;
    int selected_character;
    int unk_5CD0;
    int locked_style;
    char *profile;
    short *setup_row;
    float mass_ratio;
    int on_right_side;
    char pad_5CE8[0x4];
    int unk_5CEC;
    char pad_5CF0[0x4];
    int continue_state;
    int continue_timer;
    int join_locked;
    int glow_hue;
    int glow_sat;
    int glow_value;
    float glow_level;
    int body_file_key;
    int body_load_status;
    int motion_file_key;
    int motion_load_status;
    int weapon_file_key;
    int weapon_load_status;
    int style;
    Who *style_row;
    Body *style_profile;
    int opponent_side;
    Fighter *opponent;
    int body_parts_kind;
    int body_parts_character;
    int weapon_variant;
    int unk_5D48;
    int whip_extended;
    int form;
    int form_time;
    int visible_parts;
    Blur blur[2];
    int saved_character;
    int saved_costume;
    int saved_weapon_variant;
    int body_data;
    int weapon_data;
    int active;
    Model *model;
    int unk_5DA0;
    int unk_5DA4;
    int hidden;
    MtxPair *pose_matrices;
    Mtx *root_matrix;
    MtxPair *last_pose_matrices;
    Mtx *last_root_matrix;
    int overlay_pose;
    char pad_5DC0[0x1A7C];
    int expression;
    int unk_7840;
    float voice_tone;
    float voice_tone_base;
    int hit_sound_a;
    int hit_sound_b;
    int unk_7854;
    int unk_7858;
    int swing_kind;
    int attack_sound;
    int attack_sound_variant;
    int attack_sound_count;
    int hit_sound;
    int hit_sound_variant;
    int hit_sound_count;
    union {
        short s_7878;
        unsigned short w_7878;
    } gamepad_held;
    union {
        short s_787A;
        unsigned short w_787A;
    } gamepad_pressed;
    short unk_787C;
    short gamepad_repeat;
    char pad_7880[0x8];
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
    int turn_pending;
    float motion_base_turn;
    float opponent_angle;
    float opponent_angle_abs;
    float last_opponent_angle;
    char pad_7924[0x4];
    float lying_roll;
    float lying_pitch;
    float last_lying_roll;
    float last_lying_pitch;
    int lying_roll_direction;
    int lying_pitch_direction;
    float move_turn;
    float lying_angle;
    int hit_sector;
    int lying_roll_quadrant;
    int lying_pitch_quadrant;
    int homing_enabled;
    int homing_window;
    int homing_ease;
    int homing_split;
    float homing_strength;
    int homing_locks_angle;
    int homing_frames;
    float homing_angle;
    int homing_params;
    int homing_active;
    float scaled_distance;
    float distance_scale;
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
    float last_move_z;
    char pad_79C0[0x4];
    float smooth_move_x;
    char pad_79C8[0xC];
    float approach_delta;
    float smooth_approach_delta;
    int hold_distance_on;
    float hold_distance;
    float min_hold_distance;
    float hold_distance_step;
    float turn_offset;
    int turn_offset_mode;
    int turn_offset_frames;
    float turn_offset_step;
    float turn_offset_target;
    char pad_7A00[0x4];
    int motion_id;
    int motion_pack_id;
    int motion_flags;
    char pad_7A10[0x10];
    int motion_packs[12];
    int motion_pack;
    int hold_next_move;
    int move_variation;
    int continue_motion;
    int motion_status;
    int header_only;
    int next_move_delay;
    int skip_cancel_rules;
    int unk_7A70;
    float next_move_frame;
    int next_move;
    int queued_move;
    int next_move_on_counter;
    int next_move_on_hit;
    int next_move_on_guard;
    int last_move_number;
    int alternate_next_move;
    int follow_header;
    int unk_7A98;
    int unk_7A9C;
    int early_end_frame;
    float base_speed;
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
    float pose_updates;
    char pad_7AD8[0x4];
    float pose_blend;
    float pose_blend_step;
    int pose_blend_mode;
    union {
        void *g_7AE8;
        int i_7AE8;
    } pose_blend_source;
    int pose_blend_delay;
    int unk_7AF0;
    Vec4 limb_goal_drift[4];
    int foot_pin_mode;
    int foot_pinned[2];
    int blend_motion_id;
    float blend_rate;
    int unk_7B48;
    int reaction_move;
    int guard_impact_move;
    char pad_7B54[0x8];
    int move_bank_data[2];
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
    int current_bank_data;
    unsigned char *move_header;
    unsigned char *start_move_header;
    char *cancel_rules;
    Link *link;
    char pad_7BE0[0x8];
    char *throw_data;
    char *reaction_moves_standing;
    char *reaction_moves_lying;
    char *reaction_moves_guard;
    char pad_7BF8[0x8];
    char *sector_table;
    char *attack;
    int throw_attack[9];
    int script_counter;
    int move_counts[2];
    int move_id;
    int move_number;
    int move_bank;
    int last_move_id;
    int move_flags;
    int flags_to_set;
    int flags_to_keep;
    int is_running;
    int reaction;
    int lying_side;
    int back_turned;
    int crouching;
    int lying;
    int airborne;
    int unk_7C70;
    int unk_7C74;
    int is_backdashing;
    int throw_role;
    int guard;
    int guard_point;
    int air_flags;
    int outside_active_frames;
    int attack_phase;
    char pad_7C94[0x4];
    int unk_7C98;
    int unk_7C9C;
    int unk_7CA0;
    int unk_7CA4;
    int unk_7CA8;
    int attack_started;
    char pad_7CB0[0x8];
    int round_wins;
    int rounds_to_win;
    int unk_7CC0;
    int defeat_kind;
    int win_streak;
    signed char trail[64];
    int rounds_since_entry;
    int rounds_survived;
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
    float charge_limit;
    float unk_7D44;
    char pad_7D48[0x4];
    float damage_scale;
    float handicap_scale;
    float life;
    float life_recovery;
    float max_life;
    float attack_scale;
    float defense_scale;
    float knockback_scale;
    float life_bonus;
    float life_bonus_time;
    float life_bonus_damage;
    float life_bonus_scale;
    int attack_code;
    int attack_height;
    float attack_damage;
    int attack_limbs;
    int attack_result;
    char *incoming_attack;
    Step step[5];
    int knockback_index;
    float incoming_heading;
    int incoming_attack_code;
    int incoming_attack_height;
    int incoming_attack_mask;
    int incoming_attack_phase;
    float incoming_damage;
    int contact_point[4];
    int contact_bone;
    unsigned int attack_swing;
    float attack_swing_pitch;
    float attack_swing_yaw;
    Step next_step[5];
    int lock_guard_height;
    int hit_locks_guard_height;
    int attack_stance_rule;
    int hit_stance_rule;
    int move_stance_rule;
    float damage;
    float pending_damage;
    float stun_time;
    float stun_power;
    float unk_7E44;
    float down_time;
    float down_power;
    float pending_down_time;
    char pad_7E54[0x4];
    int combo_count;
    int air_combo_count;
    int counter_kind;
    int counter_flags;
    void *counter_entry;
    float damage_multiplier;
    float push_multiplier;
    float stun_multiplier;
    int unk_7E78;
    int eight_way_run_state;
    char pad_7E80[0x4];
    int eight_way_run_time;
    Span *span;
    int can_fall_off_ring;
    int ringout_state;
    char pad_7E94[0x4];
    int ringout_phase;
    char pad_7E9C[0xC];
    int ring_edge_rules;
    float ground_height;
    float frames_to_landing;
    int landed;
    char pad_7EB8[0x4];
    int unk_7EBC;
    char pad_7EC0[0x8];
    float run_buildup;
    float run_speed_scale;
    float unk_7ED0;
    float unk_7ED4;
    float movement_buildup;
    float unk_7EDC;
    float run_buildup_step;
    char pad_7EE4[0x4];
    int look_mode;
    int last_look_mode;
    Vec4 look;
    float look_offset_a;
    float look_offset_b;
    int contact_blend_on;
    float contact_blend_step;
    int contact_decay_time;
    float contact_blend;
    int contact_blend_motion;
    int contact_free_time;
    int guard_impact_on;
    int attack_power;
    int trail_power;
    char pad_7F2C[0x4];
    int constant_event_count;
    int event_count;
    Cmd late[8];
    int order_count;
    char pad_7F5C[0x10];
    int dim_state;
    int dim_time;
    float dim_level;
    float dim_target;
    float dim_step;
    Shake first_hit_shake;
    Shake second_hit_shake;
    char pad_8028[0x20];
    float camera_follow_rate;
    char pad_804C[0x8];
    int unk_8054;
    char pad_8058[0xC];
    int unk_8064;
    int unk_8068;
    unsigned short unk_806C[4];
    unsigned char unk_8074[4];
    unsigned char unk_8078[4];
    unsigned char use_count[1000];
    Hist hist[256];
    int history_index;
    int dir_time[10];
    float tracked_x;
    float tracked_y;
    float tracked_z;
    char pad_869C[0x4];
    float track_scale;
    float trackability;
    float track_bonus;
    float hud_text_x;
    char pad_86B0[0x8];
    float motion_rate;
    float unk_86BC;
    int unk_86C0;
    int mission_hit_count;
    int unk_86C8;
    int mission_glow;
    int life_steal_on;
    int floor_slippery;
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
    char pad_0010[0x4];
    short gamepad_held;
    union {
        short s_0016;
        unsigned short w_0016;
    } gamepad_pressed;
    short unk_0018;
    short gamepad_repeat;
    char pad_001C[0x48];
    int rule;
    int battle_time;
    int paused;
    int round_number;
    int scene;
    int scene_time;
    int saved_scene;
    int round_time;
    int sudden_death;
    int round_result;
    int clock;
    char pad_0090[0x2];
    short clock_seconds;
    char pad_0094[0x2];
    short time_up;
    int total_time;
    short total_min;
    short total_sec;
    short total_frac;
    short total_time_overflow;
    int saved_total_time[3];
    int stage_time;
    char pad_00B4[0x8];
    int body_push_on;
    float fighter_distance;
    float fighter_angle;
    int cpu_side;
    Fighter *cpu_fighter;
    int player_side;
    Fighter *player_fighter;
    void *menu_fighter;
    char pad_00DC[0xC];
    int info_panel_shown;
    int info_panel_enabled;
    Fighter *inferno_fighter;
    int inferno_side;
    int inferno_forced;
    char pad_00FC[0x18];
    float inferno_level;
    int forced_boss_opponent;
    int unk_011C;
    char pad_0120[0x4];
    int subtitle_state;
    int subtitle_time;
    int subtitle_text;
    int solo_rounds;
    int versus_rounds;
    int round_seconds;
    float solo_damage_scale;
    float versus_damage_scale;
    float handicap_scale_1p;
    float handicap_scale_2p;
    int ai_difficulty;
    int ai_behavior;
    char pad_0154[0x4];
    int continue_disabled;
    char pad_015C[0x14];
    int attack_guard_point_enabled;
    int skip_round_call;
    char pad_0178[0x1C];
    int unk_0194;
    int heights_overlap;
    float middle_x;
    float middle_y;
    float middle_z;
    char pad_01A8[0x4];
    int stage_id;
    int stage_base_index;
    char pad_01B4[0xC];
    int current_stage;
    KeySet set[3];
    float wind_x;
    float wind_y;
    float wind_z;
    char pad_02D8[0x4];
    float ground_level;
    float fall_level;
    char pad_02E4[0x4];
    CamRow *start_positions;
    char pad_02EC[0x18];
    int stage_number;
    int rounds_to_win;
    int max_rounds;
    char pad_0310[0x8];
    int winner_side;
    int loser_side;
    int continue_side;
    int battle_outcome;
    int is_versus;
    int round_was_versus;
    int last_is_versus;
    char pad_0334[0x8];
    int streak_side;
    int bodies_touch;
    int screen_side_swap_enabled;
    int counter_scales;
    float wind_strength;
    void *wind_update;
    int replay_recording;
    float replay_position;
    char pad_035C[0x4];
    float replay_length;
    int replay_event_index;
    int replay_play_index;
    int replay_mode;
    Rec *record;
    int *event;
    char pad_0378[0x1C];
    int forced_counter_type;
    int unk_0398;
    int unk_039C;
    int unk_03A0;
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
    int previous_mode;
    int return_mode;
    int previous_main_mode;
    int frame_bit_1;
    int frame_bit_2;
    int frame_bit_4;
    int frame_bit_8;
    int frame_bit_16;
    int frame_bit_32;
    int play_kind;
    int demo_kind;
    int attract_count;
    int region;
    int language;
    int unk_00F0;
    int start_prompt;
    int unk_00F8;
    int soft_reset_enabled;
    int exit_requested;
    int sound_ready;
    int unk_0108;
    unsigned char machine_id[8];
    int game_frame;
    int paused;
    int pause_menu_open;
    char pad_0120[0xC];
    int pause_delay;
    int pause_player;
    char pad_0134[0x4];
    int pause_allowed;
    int pause_menu_type;
    char pad_0140[0x4];
    int replay_on;
    int screen_visible;
    int active_stage_draw_flags;
    char pad_0150[0x4];
    int hits[2];
    int fighter_draw_flags[2];
    int skin_override[2];
    int fighter_alpha[2];
    int fighter_shade[2];
    int face_detail;
    int effects_on;
    char pad_0184[0x4];
    int unk_0188;
    int stage_on;
    char pad_0190[0x8];
    int unk_0198;
    int disc_only;
    char pad_01A0[0x4];
    int body_file_size[2];
    int body_unpacked_size[2];
    int body_file_source[2];
    int motion_file_size[2];
    int motion_unpacked_size[2];
    int motion_file_source[2];
    int weapon_file_size[2];
    int weapon_unpacked_size[2];
    int weapon_file_source[2];
    int unk_01EC;
    char pad_01F0[0x10];
    int save_reason;
    char pad_0204[0xC];
    int unk_0210;
    int settings_changed;
    char pad_0218[0x4];
    int active_fighters;
    int common_data_end;
    int motion_load_done[2];
    int body_load_done[2];
    int weapon_load_done[2];
    char pad_023C[0x4];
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
    float brightness;
    char pad_02F8[0xC];
    float scene_brightness;
    float stage_brightness;
    char pad_030C[0xC];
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
    char pad_034B[0x1];
    int unk_034C;
    int load_error;
    char pad_0354[0x16];
    short unk_036A;
    char pad_036C[0xC4];
    int vblank_count;
    int vblank_odd;
    char pad_0438[0xC];
    float hud_text_y;
    char pad_0448[0x20];
    int background_color;
    char pad_046C[0x4];
    int unk_0470;
    int unk_0474;
};

struct ColorWork {
    int pad_0000;
    int hue;
    int sat;
    int value;
    int red;
    int green;
    int blue;
    float red_float;
    float green_float;
    float blue_float;
    char pad_0028[0x13C];
    int has_last_pick;
    int last_pick;
};

struct GameTime {
    int ticks;
    short min;
    short sec;
    short frac;
    short overflow;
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
    Fighter *skin;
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
    char pad_026E[0x4];
    short look_offset;
    char pad_0274[0xE68];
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
    int yaw_speed;
    float ease_rate;
    float angle_ease_rate;
    float position_ease_rate;
    char pad_0090[0x14];
    int last_mode;
    char pad_00A8[0x20];
    float target_offset_y;
    char pad_00CC[0x34];
    float view_yaw;
    char pad_0104[0x8];
    int view_matrix;
    char pad_0110[0x3C];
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

struct Select {
    union {
        int mode;
        RowTable *rows;
    } head;
    int ai_behavior;
    char pad_0008[0x4];
    int ai_stage;
    int ai_difficulty;
    char pad_0014[0x8];
    int practice_menu_state;
    int unk_0020;
    char pad_0024[0x4];
    int record_state;
    int record_time;
    char pad_0030[0x90];
    int team_size[2];
    char pad_00C8[0x9C];
    unsigned short player_team_characters[16];
    unsigned short player_team_costumes[16];
    unsigned short player_team_styles[16];
    unsigned short player_team_metal[16];
    unsigned short enemy_team_characters[16];
    unsigned short enemy_team_costumes[16];
    unsigned short enemy_team_styles[16];
    unsigned short enemy_team_metal[16];
    int mission_seconds;
    int time_up_result;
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
    float wind_phase;
    char pad_03B8[0x10];
    int enemy_defeats;
    int max_attack_level[2];
    char condition_text[2][64];
};

struct Row8 {
    int code;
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
    char pad_0050[0x70];
    int stage_id;
    int ring_edge_rules;
    int seconds;
    int time_rule;
    char pad_00D0[0x8];
    int condition;
};

struct CamRow {
    short x;
    short z;
    unsigned short dist;
    unsigned short angle;
};

struct MoveInfo {
    int flags;
    char pad_0004[0xC];
    unsigned short attack;
    char pad_0012[0x1];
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
    float wind_x;
    float wind_y;
    float wind_z;
    char pad_0020[0x4];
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
    float unk_0000;
    float pad_0004;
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

struct Pad {
    unsigned short pad_0000;
    unsigned short pad_0002;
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

struct Drill {
    char pad_0000[0x28];
    int state;
    int time;
    int count;
    unsigned short held[120];
    unsigned short pressed[120];
};

struct MoveTable {
    int move[2][8];
    int kind[2][8];
    int level[2][8];
};

struct Damage {
    char pad_0000[0x150];
    float total[2];
    char pad_0158[0xBC];
    float last;
    float last_multiplier;
    float sum;
    int multiplier_show_time;
    int combo_show_time;
    char pad_0228[0x20];
    int combo_count;
    char pad_024C[0x2C];
    int count[2];
};

/* A character's row: which moves, body and weapon it uses */
struct Who {
    char pad_0000[0x8];
    signed char unk_0008;
    signed char moveset;
    signed char unk_000A;
    signed char body_parts_character;
    signed char hit_sound_a;
    signed char hit_sound_b;
    signed char unk_000E;
    signed char unk_000F;
    signed char unk_0010[4];
    unsigned short unk_0014;
    char pad_0016[0x6];
    unsigned short min_hold_distance;
    unsigned short distance_scale;
    char pad_0020[0x8];
};

struct Body {
    char pad_0000[0x6C];
};

#endif

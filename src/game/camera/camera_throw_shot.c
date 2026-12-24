/* @unit 8c0c4ce0-8c0c6420 @fill NOP:00 -round=zero -speed */
/* Camera cuts during throws, and the interpolation of recorded camera tracks. */
#include "game/raw_access.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    float time, slope, value;
} Key;

typedef struct ThrowFighter ThrowFighter;
struct ThrowFighter {
    char pad_0000[0x5C0C];
    int side;
    char pad_5C10[0x5D38 - 0x5C10];
    ThrowFighter *opponent;
    char pad_5D3C[0x5DAC - 0x5D3C];
    int pose_matrices;
    char pad_5DB0[0x78CC - 0x5DB0];
    float last_pos_x;
    char pad_78D0[4];
    float last_pos_z;
    char pad_78D8[0x78F8 - 0x78D8];
    float angle;
};

typedef struct {
    int numbers[2];
    unsigned int weights[2];
    int blend_in[2];
    int blend_out[2];
    int unk_20[2];
    int mirror[2];
    int side_lock[2];
    int no_hold[2];
} ShotSide;

typedef struct {
    ShotSide side[2];
} ShotEntry;

typedef struct {
    char pad_00[0x24];
    ShotEntry entry[1];
} ShotTable;

typedef struct {
    ThrowFighter *player;
    char pad_04[4];
    int unk_08;
    int unk_0C;
    int unk_10;
    int unk_14[2];
    int unk_1C;
    float origin_x;
    float origin_z;
    float angle;
    int active;
    char pad_30[0x9C - 0x30];
    float move_x;
    float move_z;
    char pad_B8[0xC8 - 0xB8];
    char pad_CC[0xD8 - 0xCC];
} CameraMove;

typedef struct {
    int mode;
    int mode_time;
    char pad_08[0x48 - 8];
    float target_x, target_y, target_z;
    char pad_54[4];
    float distance;
    char pad_5C[0x64 - 0x5C];
    float distance_speed, pitch;
    char pad_6C[0x7C - 0x6C];
    float yaw;
    char yaw_step[4];
    float ease_rate;
    char pad_88[0xB8 - 0x88];
    float pitch_offset, yaw_offset, roll_offset;
    float target_offset_x;
    float target_offset_y;
    float target_offset_z;
    char pad_D0[0xF8 - 0xD0];
    int unk_F8;
    char pad_FC[0x14C - 0xFC];
    int throw_shot_override;
    int last_throw_shot_override;
} CameraData;

typedef struct {
    int *motion_files[2];
    ShotTable *shot_tables[2];
    int throw_tables[2];
    int unk_18[2];
} CameraTrackFiles;

extern CameraMove g_camera_move;
extern CameraData g_camera_state;
extern CameraTrackFiles g_camera_track_files;
typedef union {
    int w;
    struct {
        unsigned int v : 32;
    } b;
} Cell;
extern Cell g_camera_move_mode;
extern char g_camera_number_error_msg[];

extern void camera_reset_move_state(void);
extern int camera_get_fighter_line_side(void);
extern int camera_find_shot_table_index(int no, ShotTable *table);
extern void debug_log_stub(char *format, ...);
extern int rand(void);

/* Throws 20 to 34 are the ones that keep the slot chosen before. */
#define FIRST_LOCKED_THROW 20
#define LAST_LOCKED_THROW 34

#pragma inline(in_range)
static int in_range(int no)
{
    int result = 0;

    if (no >= FIRST_LOCKED_THROW && no <= LAST_LOCKED_THROW) {
        result = 1;
    }
    return result;
}

void camera_begin_throw_shot(ThrowFighter *player)
{
    register ThrowFighter *other;
    CameraData *cam;
    CameraMove *camera_move;
    int no_turn;
    int victim_pose;
    int thrower_pose;
    float f;
    camera_move = &g_camera_move;
    other = player->opponent;
    cam = &g_camera_state;
    camera_move->player = player;
    no_turn = 0;
    victim_pose = other->pose_matrices;
    thrower_pose = player->pose_matrices;
    while (0)
        if (victim_pose || thrower_pose)
            camera_move++; /* SHC regalloc barrier */
    if (0)
        camera_move->player = player; /* SHC regalloc barrier */
    cam->mode = SC_CAM_THROW_SHOT;
    cam->mode_time = 0;
    camera_move->move_x = 0.0f;
    camera_move->move_z = 0.0f;
    camera_move->origin_x = other->last_pos_x;
    camera_move->origin_z = other->last_pos_z;
    f = +0.25f - player->angle;
    camera_move->angle = f;
    cam->distance_speed = 0.0f;
    cam->target_offset_x = 0.0f;
    cam->target_offset_y = 0.0f;
    cam->target_offset_z = 0.0f;
    cam->ease_rate = 0.0f;
    camera_move->active = 1;
}

extern int g_camera_throw_mirror, g_camera_throw_blend_in, g_camera_throw_blend_out,
    g_camera_throw_shot_numbers[2], g_camera_throw_shot_count;
extern struct {
    int v;
} g_camera_throw_state;
extern int g_camera_throw_slot, g_camera_throw_number, g_camera_throw_no_hold;
extern volatile int g_camera_throw_side_locked;
extern struct {
    int v;
    int side;
} g_camera_throw_side_lock;
extern float g_camera_throw_move_x, g_camera_throw_move_z;

/* Weights of the shots: four bytes to a word, highest first. */
#define TOP_BYTE 0xFF000000
#define WEIGHTS_PER_WORD 4
#define LIST_END 0xFF
#define RAND_PER_PERCENT 327
#define DEFAULT_BLEND_IN 10
#define DEFAULT_BLEND_OUT 30
#define CAMERA_MOVE_MODE_THROW 3
#define BITS_PER_BYTE 8

/* Chooses the camera shot of a throw and starts it. The table of the character lists up to eight shots per throw, for
 * each side of the line, with a weight in percent; one is drawn by chance. For throw numbers 20 to 34 the slot chosen
 * last time is used again. Returns the number of the shot, or -1 without a table. */
int camera_select_throw_shot(ThrowFighter *player, int throw_no)
{
    CameraData *cam = &g_camera_state;
    register int found;
    register int result;
    register int side;
    register int index;
    int *file;
    int table_index;
    register int done;
    ShotEntry *entry;
    ShotTable *table;
    ShotEntry *base;
    register unsigned int limit;
    register int bits;
    unsigned int word;
    register unsigned int value;
    register unsigned int next;
    int slot;
    register int word_index;
    register int bytes_left;
    register unsigned int sum;
    register unsigned int mask;
    register unsigned int half;

    result = 0;
    found = 0;
    index = player->side;
    done = 0;
    camera_reset_move_state();
    g_camera_throw_no_hold = 0;
    g_camera_throw_move_x = 0.0f;
    g_camera_throw_move_z = 0.0f;
    file = g_camera_track_files.motion_files[index];
    g_camera_throw_shot_count = *file;
    /* An override forces one shot. */
    if (cam->throw_shot_override != 0) {
        g_camera_move_mode.w = CAMERA_MOVE_MODE_THROW;
        g_camera_throw_shot_numbers[0] = cam->throw_shot_override - 1;
        g_camera_throw_shot_numbers[1] = cam->throw_shot_override - 1;
        g_camera_throw_state.v = 0;
        cam->last_throw_shot_override = cam->throw_shot_override;
        camera_begin_throw_shot(player);
        return 0;
    }
    /* On which side of the line is the thrower? */
    if (!in_range(throw_no)) {
        table_index = camera_get_fighter_line_side();
        if (player->side != 0)
            side = table_index;
        else
            side = 1 - table_index;
    } else {
        side = g_camera_throw_side_lock.side;
    }
    if (g_camera_track_files.throw_tables[player->side] == 0) {
        cam->mode = SC_CAM_BATTLE;
        return -1;
    }
    table = g_camera_track_files.shot_tables[index];
    if (throw_no == FIRST_LOCKED_THROW)
        table_index = g_camera_throw_side_lock.v;
    else
        table_index = throw_no;
    table_index = camera_find_shot_table_index(table_index, table);
    base = table->entry;
    entry = base + table_index;
    g_camera_throw_number = throw_no;
    /* Draw a number from 0 to 100 and add up the weights until they pass it. Four weights are packed in one word,
     * highest byte first; 0xFF ends the list. */
    limit = rand() / RAND_PER_PERCENT;
    if (0)
        done = 1; /* SHC regalloc barrier */
    if (side == 0 && done == 0) {
        for (sum = 0, word_index = 0; word_index < 2; word_index++) {
            for (mask = TOP_BYTE, bytes_left = WEIGHTS_PER_WORD; bytes_left > 0;
                 mask >>= BITS_PER_BYTE, bytes_left--) {
                word = entry->side[0].weights[word_index];
                value = word;
                value &= mask;
                value >>= (bytes_left - 1) * BITS_PER_BYTE;
                next = mask;
                next >>= BITS_PER_BYTE;
                next &= word;
                next >>= (bytes_left - 2) * BITS_PER_BYTE;
                sum += value;
                if (next == LIST_END)
                    sum += next;
                if (value == LIST_END && bytes_left == WEIGHTS_PER_WORD) {
                    done = 1;
                    break;
                }
                if (in_range(throw_no) == 1) {
                    if (g_camera_throw_slot == WEIGHTS_PER_WORD - bytes_left) {
                        bits = entry->side[0].numbers[word_index] & mask;
                        result = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                        if (result == LIST_END) {
                            debug_log_stub(g_camera_number_error_msg,
                                           word_index - bytes_left + WEIGHTS_PER_WORD);
                            result = 0;
                            g_camera_throw_mirror = 0;
                            g_camera_throw_side_lock.v = 0;
                            g_camera_throw_no_hold = 0;
                            g_camera_throw_slot = word_index - bytes_left + WEIGHTS_PER_WORD;
                            g_camera_throw_blend_in = DEFAULT_BLEND_IN;
                            g_camera_throw_blend_out = DEFAULT_BLEND_OUT;
                            done = 1;
                            break;
                        }
                        bits = entry->side[0].blend_in[word_index] & mask;
                        g_camera_throw_blend_in = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                        bits = entry->side[0].blend_out[word_index] & mask;
                        g_camera_throw_blend_out = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                        bits = entry->side[0].mirror[word_index] & mask;
                        g_camera_throw_mirror = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                        bits = entry->side[0].side_lock[word_index] & mask;
                        g_camera_throw_side_lock.v = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                        bits = entry->side[0].no_hold[word_index] & mask;
                        g_camera_throw_no_hold = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                        g_camera_throw_slot = word_index - bytes_left + WEIGHTS_PER_WORD;
                        found = 1;
                        break;
                    }
                    if (0)
                        done = 20; /* SHC regalloc barrier */
                } else if (sum > limit && value != 0) {
                    bits = entry->side[0].numbers[word_index] & mask;
                    result = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                    if (result == LIST_END) {
                        debug_log_stub(g_camera_number_error_msg,
                                       word_index - bytes_left + WEIGHTS_PER_WORD);
                        result = 0;
                        g_camera_throw_mirror = 0;
                        g_camera_throw_side_lock.v = 0;
                        g_camera_throw_no_hold = 0;
                        g_camera_throw_slot = word_index - bytes_left + WEIGHTS_PER_WORD;
                        g_camera_throw_blend_in = DEFAULT_BLEND_IN;
                        g_camera_throw_blend_out = DEFAULT_BLEND_OUT;
                        done = 1;
                        break;
                    }
                    bits = entry->side[0].blend_in[word_index] & mask;
                    g_camera_throw_blend_in = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                    bits = entry->side[0].blend_out[word_index] & mask;
                    g_camera_throw_blend_out = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                    bits = entry->side[0].mirror[word_index] & mask;
                    g_camera_throw_mirror = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                    bits = entry->side[0].side_lock[word_index] & mask;
                    g_camera_throw_side_lock.v = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                    bits = entry->side[0].no_hold[word_index] & mask;
                    g_camera_throw_no_hold = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                    g_camera_throw_slot = word_index - bytes_left + WEIGHTS_PER_WORD;
                    while (0)
                        table_index = 0; /* SHC regalloc barrier */
                    g_camera_throw_side_lock.side = side;
                    while (0)
                        if (found || bytes_left)
                            ; /* SHC regalloc barrier */
                    found = 1;
                    break;
                }
            }
            if (found)
                break;
            if (done)
                break;
        }
    } else {
        for (sum = 0, word_index = 0; word_index < 2; word_index++) {
            for (mask = TOP_BYTE, bytes_left = WEIGHTS_PER_WORD; bytes_left > 0;
                 mask = half, bytes_left--) {
                word = entry->side[1].weights[word_index];
                value = word & mask;
                value >>= (bytes_left - 1) * BITS_PER_BYTE;
                half = mask >> BITS_PER_BYTE;
                next = word & half;
                next >>= (bytes_left - 2) * BITS_PER_BYTE;
                sum += value;
                if (next == LIST_END)
                    sum += next;
                if (value == LIST_END && bytes_left == WEIGHTS_PER_WORD) {
                    done = 1;
                    break;
                }
                if (in_range(throw_no) == 1) {
                    if (g_camera_throw_slot == WEIGHTS_PER_WORD - bytes_left) {
                        bits = entry->side[1].numbers[word_index] & mask;
                        result = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                        if (result == LIST_END) {
                            slot = word_index - bytes_left + WEIGHTS_PER_WORD;
                            debug_log_stub(g_camera_number_error_msg, slot);
                            result = 0;
                            g_camera_throw_mirror = 0;
                            g_camera_throw_side_lock.v = 0;
                            g_camera_throw_no_hold = 0;
                            g_camera_throw_slot = slot;
                            g_camera_throw_blend_in = DEFAULT_BLEND_IN;
                            g_camera_throw_blend_out = DEFAULT_BLEND_OUT;
                            done = 1;
                            break;
                        }
                        bits = entry->side[1].blend_in[word_index] & mask;
                        g_camera_throw_blend_in = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                        bits = entry->side[1].blend_out[word_index] & mask;
                        g_camera_throw_blend_out = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                        bits = entry->side[1].mirror[word_index] & mask;
                        g_camera_throw_mirror = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                        bits = entry->side[1].side_lock[word_index] & mask;
                        g_camera_throw_side_lock.v = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                        bits = entry->side[1].no_hold[word_index] & mask;
                        g_camera_throw_no_hold = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                        g_camera_throw_slot = word_index - bytes_left + WEIGHTS_PER_WORD;
                        found = 1;
                        break;
                    }
                } else if (sum > limit && value != 0) {
                    bits = entry->side[1].numbers[word_index] & mask;
                    result = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                    if (result == LIST_END) {
                        slot = word_index - bytes_left + WEIGHTS_PER_WORD;
                        debug_log_stub((char *)&g_camera_number_error_msg, slot);
                        result = 0;
                        g_camera_throw_mirror = 0;
                        g_camera_throw_side_lock.v = 0;
                        g_camera_throw_no_hold = 0;
                        g_camera_throw_slot = slot;
                        g_camera_throw_blend_in = DEFAULT_BLEND_IN;
                        g_camera_throw_blend_out = DEFAULT_BLEND_OUT;
                        if (0)
                            g_camera_throw_state.v = half; /* SHC regalloc barrier */
                        done = 1;
                        break;
                    }
                    bits = entry->side[1].blend_in[word_index] & mask;
                    g_camera_throw_blend_in = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                    bits = entry->side[1].blend_out[word_index] & mask;
                    g_camera_throw_blend_out = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                    bits = entry->side[1].mirror[word_index] & mask;
                    g_camera_throw_mirror = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                    bits = entry->side[1].side_lock[word_index] & mask;
                    g_camera_throw_side_lock.v = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                    bits = entry->side[1].no_hold[word_index] & mask;
                    g_camera_throw_no_hold = bits >> (bytes_left - 1) * BITS_PER_BYTE;
                    g_camera_throw_slot = word_index - bytes_left + WEIGHTS_PER_WORD;
                    g_camera_throw_side_lock.side = side;
                    found = 1;
                    break;
                }
            }
            if (found)
                break;
            if (done)
                break;
        }
    }
    /* Start the shot. */
    if (g_camera_throw_side_lock.v != 0) {
        g_camera_throw_side_locked = 1;
    } else {
        g_camera_throw_side_locked = 0;
    }
    g_camera_move_mode.b.v = CAMERA_MOVE_MODE_THROW;
    if (0)
        ; /* SHC regalloc barrier */
    g_camera_throw_state.v = 0;
    *(g_camera_throw_shot_numbers + index) = result;
    camera_begin_throw_shot(player);
    return result;
}

/* Scales of the values in a track. */
#define KEY_VALUE_SCALE 10.0f
#define KEY_SLOPE_SCALE 600.0f
#define TRACK_CHANNELS 6 /* eye and target */

float camera_hermite_interpolate(Key *from, Key *to, float time, int unused)
{
    float from_value;
    float to_value;
    float from_slope;
    float to_slope;
    float length;
    float unused_gap;
    float length_squared;
    float result;
    float from_time;

    from_value = from->value / KEY_VALUE_SCALE;
    to_value = to->value / KEY_VALUE_SCALE;
    from_slope = from->slope / KEY_SLOPE_SCALE;
    to_slope = to->slope / KEY_SLOPE_SCALE;
    from_time = from->time;
    length = to->time - from_time;
    length_squared = length * length;
    unused_gap = to_value - from_value;
    time -= from_time;
    if (0)
        from_time = from->time; /* SHC regalloc barrier */
    result =
        ((to_value - from_value) * (3.0f * length - time * 2.0f) - from_slope * length_squared +
         (from_slope + to_slope) * (+length * time - length_squared)) /
            length * time * time / length_squared +
        +from_slope * time;
    result += from_value;
    return result;
}

typedef struct {
    unsigned char pad[0x5c0c];
    int side;
} TrackFighter;

extern int archive_get_entry(int a, int b);
extern int g_camera_throw_tables[];
extern int g_camera_extra_data[];
extern float g_camera_track_scale;

void camera_set_fighter_throw_tracks(TrackFighter *f, int table, int table_data)
{
    g_camera_track_files.motion_files[f->side] = (int *)archive_get_entry(table, 0);
    g_camera_throw_tables[f->side] = table_data;
    g_camera_extra_data[f->side] = archive_get_entry(table, 1);
    g_camera_track_scale = 1.0f;
}

void camera_set_fighter_shot_table(TrackFighter *f, int table, int table_data)
{
    g_camera_track_files.shot_tables[f->side] = (ShotTable *)table;
    g_camera_track_files.unk_18[f->side] = table_data;
}

void camera_set_fighter_shot_extra(TrackFighter *f, int extra)
{
    g_camera_extra_data[f->side] = extra;
}

typedef struct {
    short first, last;
} KeyRange;

typedef struct {
    short start, end;
    KeyRange ch[6];
} Motion;

typedef struct {
    int count;
    Motion motion[1];
} MotionFile;

typedef struct {
    int count;
    Key key[1];
} KeyTable;

typedef struct {
    float x, y, z, w;
} MotionOut;

extern int g_camera_track_source;
extern MotionOut g_camera_track_points[2];

/* Reads a throw track at frame "time": the six curves give the eye and the point it looks at. Returns the last frame of
 * the track, or -1 when it is over or missing. */
int camera_eval_throw_track(int shot_no, int index, float time)
{
    float out[6];
    MotionFile *file;
    Motion *motion;
    Motion *base;
    KeyTable *keys;
    Key *key;
    Key *cur;
    Key *prev;
    int channel;
    int key_no;
    int unused_j;
    int count;
    short start;
    short end;
    float first_frame;
    float frame;
    MotionOut *point;

    g_camera_track_source = 0;
    file = (MotionFile *)g_camera_track_files.motion_files[index];
    base = file->motion;
    count = file->count;
    keys = (KeyTable *)(base + count);
    if ((unsigned int)shot_no < (unsigned int)count) {
        motion = base + shot_no;
        start = motion->start;
        end = motion->end;
        if (end - start - 1 > time) {
            first_frame = start;
            frame = start + time;
            for (channel = 0; channel < TRACK_CHANNELS; channel++) {
                if (0)
                    prev++; /* SHC regalloc barrier */
                if (0)
                    time = first_frame; /* SHC regalloc barrier */
                /* Find the two keys around this frame and interpolate. */
                key_no = motion->ch[channel].first;
                key = keys->key;
                cur = key + key_no;
                while (cur->time < frame) {
                    key_no++;
                    cur = key + key_no;
                }
                if (0)
                    keys++; /* SHC regalloc barrier */
                if (key_no == 0)
                    key_no = 1;
                if (0)
                    prev->value = key->value; /* SHC regalloc barrier */
                prev = key + (key_no - 1);
                if (key_no <= motion->ch[channel].last) {
                    key += key_no;
                    out[channel] =
                        camera_hermite_interpolate(prev, key, time + first_frame, channel);
                } else
                    out[channel] = prev->value;
            }
            point = g_camera_track_points;
            point[0].x = out[0];
            point[0].y = out[1];
            point[0].z = out[2];
            point[1].x = out[3];
            point[1].y = out[4];
            point[1].z = out[5];
            if (time != end - start - 1)
                return end;
        }
    }
    return -1;
}

typedef struct {
    int unk_00;
    char pad_04[0x44 - 0x04];
    MotionOut v[2];
    int track_source;
} ShotOut;

typedef struct {
    char pad[0x5C30];
    int character;
} IntroFighter;

extern MotionFile *g_camera_intro_tracks, *g_camera_demo_tracks;
extern IntroFighter g_fighters;
extern struct {
    float scale, b, c;
} g_character_size_camera_scales[];

/* Reads round intro track "track_no" at frame "time": the six curves give the eye and the point it looks at. Returns the
 * last frame of the track, or -1 when it is over or missing. */
int camera_eval_round_intro_track(int track_no, float time)
{
    float out[6];
    MotionOut *eye;
    int key_no;
    KeyTable *volatile keys;
    MotionOut *look_at;
    short end;
    float now;
    int count;
    Key *prev;
    Key *key;
    short start;
    int unused_j;
    int channel;
    int *unused_mp;
    float first_frame;
    MotionFile *file;
    Key *cur;
    Motion *base;
    Motion *motion;

    file = g_camera_intro_tracks;
    base = file->motion;
    count = file->count;
    keys = (KeyTable *)&base[count];
    g_camera_track_source = 2;
    if ((unsigned int)track_no < (unsigned int)count) {
        motion = base + track_no;
        start = motion->start;
        end = motion->end;
        if (end - start - 1 > time) {
            first_frame = start;
            now = start + time;
            if (0)
                start = 0;
            ; /* SHC regalloc barrier */
            for (channel = 0; channel < TRACK_CHANNELS; channel++) {
                if (0)
                    prev++; /* SHC regalloc barrier */
                if (0)
                    time = first_frame; /* SHC regalloc barrier */
                key_no = motion->ch[channel].first;
                key = keys->key;
                cur = key + key_no;
                while (cur->time <= now) {
                    key_no++;
                    cur = key + key_no;
                }
                if (key_no == 0)
                    key_no = 1;
                if (0)
                    prev->value = key->value; /* SHC regalloc barrier */
                prev = key + (key_no - 1);
                if (key_no <= motion->ch[channel].last) {
                    key += key_no;
                    out[channel] =
                        camera_hermite_interpolate(prev, key, time + first_frame, channel);
                } else
                    out[channel] = prev->value;
            }
            look_at = &g_camera_track_points[1];
            eye = g_camera_track_points;
            eye->x = out[0];
            eye->y = out[1];
            if (0)
                start = 0;
            ; /* SHC regalloc barrier */
            eye->z = out[2];
            look_at->x = out[3];
            look_at->y = out[4];
            look_at->z = out[5];
            if (time != end - start - 1)
                return end;
            return -1;
        }
    }
    return -1;
}

/* Where the points of a move record start. */
#define MOVE_EYE_OFFSET 68
#define MOVE_LOOK_AT_OFFSET 84

/* Reads a demo track like camera_eval_throw_track(), and scales the result to the size of the first fighter's
 * character. */
int camera_eval_demo_track(int track_no, float time)
{
    float out[6];
    ShotOut *move;
    MotionOut *eye;
    MotionOut *look_at;
    float *unused_e;
    MotionFile *file;
    Motion *motion;
    Motion *base;
    KeyTable *volatile keys;
    Key *key;
    Key *cur;
    Key *prev;
    int channel;
    int key_no;
    int unused_j;
    int count;
    short start;
    short end;
    short frame;
    float scale;
    IntroFighter *fighter;
    float *unused_p;
    MotionOut *unused_pv;
    file = g_camera_demo_tracks;
    base = file->motion;
    count = file->count;
    keys = (KeyTable *)(base + count);
    move = (ShotOut *)&g_camera_move;
    move->track_source = 2;
    if ((unsigned int)track_no < (unsigned int)count) {
        motion = base + track_no;
        start = motion->start;
        end = motion->end;
        if (end - start - 1 > time) {
            frame = (float)start;
            for (channel = 0; channel < TRACK_CHANNELS; channel++) {
                key_no = motion->ch[channel].first;
                key = keys->key;
                cur = key + key_no;
                while (cur->time <= frame + time) {
                    key_no++;
                    cur = key + key_no;
                }
                if (0)
                    prev++; /* SHC regalloc barrier */
                if (key_no == 0)
                    key_no = 1;
                if (0)
                    prev->value = key->value; /* SHC regalloc barrier */
                if (0)
                    frame = 0; /* SHC regalloc barrier */
                if (0)
                    frame++; /* SHC regalloc barrier */
                prev = key + (key_no - 1);
                if (key_no <= motion->ch[channel].last) {
                    key += key_no;
                    out[channel] = camera_hermite_interpolate(prev, key, time + frame, channel);
                } else
                    out[channel] = prev->value;
            }
            eye = (MotionOut *)((char *)&(*move) + MOVE_EYE_OFFSET);
            look_at = (MotionOut *)((char *)&(*move) + MOVE_LOOK_AT_OFFSET);
            fighter = (IntroFighter *)&g_fighters;
            scale = g_character_size_camera_scales[fighter->character].scale;
            for (channel = 0; channel < TRACK_CHANNELS; channel++)
                out[channel] *= scale;
            eye->x = out[0];
            eye->y = out[1];
            eye->z = out[2];
            look_at->x = out[3];
            look_at->y = out[4];
            look_at->z = out[5];
            if (end - start - 1 > time)
                return end;
        }
    }
    return -1;
}

typedef struct ShotFighter ShotFighter;
struct ShotFighter {
    char pad_0000[0x288];
    float push_x, push_z;
    char pad_0290[0x5C0C - 0x290];
    int side;
    char pad_5C10[0x5C30 - 0x5C10];
    int character;
    char pad_5C34[0x5D38 - 0x5C34];
    ShotFighter *opponent;
    char pad_5D3C[0x7914 - 0x5D3C];
    float motion_base_turn;
};

typedef struct {
    float x, z, angle;
    int unk_0C, mirror_axis, distance_percent, unk_18;
    float sx, sy; /* 1C */
    float ax, ay, az; /* 24 */
    int unk_30;
    float bx, by, bz; /* 34 */
    int unk_40, unk_44;
    float from_x, from_y, from_z; /* 48 */
    int unk_54[5];
    float from_dist, from_pitch, from_yaw; /* 68 */
    int unk_74[2];
    float move_x, move_z; /* 7C */
} ThrowShot;

extern int g_system_paused, g_camera_throw_active;
extern unsigned int g_camera_shot_used_mask;
extern ThrowShot g_camera_throw_shot;
extern char g_camera_atan_pitch_error_msg[], g_camera_atan_yaw_error_msg[];
extern int math_nearly_equal(float a, float b);
extern float atan2f(float y, float x);
extern float math_wrap_half_turn(float x);
extern void camera_update_battle_view(int n, int mode);

#define LERP(a, b, t) ((a) + ((b) - (a)) * (t))
#define TURN(a, b, t) ((a) + math_wrap_half_turn((b) - (a)) * (t))

#pragma inline(irate)
static float irate(int part, int whole)
{
    return (float)part / (float)whole;
}

#pragma inline(rate)
static float rate(unsigned int part, unsigned int whole)
{
    return (float)part / (float)whole;
}

/* Playing the shot. The camera stands at three quarters of the recorded distance. */
#define TRACK_DISTANCE_SHARE 3072.0f
#define HOLD_FRAMES 16 /* the battle camera is kept this long before the shot */
#define THROW_WITHOUT_HOLD 4
#define NO_BLEND 255
#define PERCENT 100.0f
#define INFERNO_MIN_DISTANCE 4.3f

/* Runs the camera shot of a throw. The track is recorded for one direction, so its points are mirrored, turned and
 * moved to where the throw takes place. The shot blends in from the view before it and at its end back into the
 * battle view. */
void camera_update_throw_shot(void)
{
    ShotFighter *thrower;
    CameraData *camera;
    int pause;
    int end;
    int used;
    float turn_x;
    float turn_yaw;
    register float delta_x;
    register float delta_y;
    register float delta_z;
    register float gap;
    register float from;
    register float to;
    float pitch;
    float yaw;
    float blend;
    int shot_number;
    int kind;
    register int base;
    int now;
    float dist;
    int percent;
    register float flat_len;
    float eye_x;
    float eye_z;
    float look_x;
    float look_z;
    float old_look_x;
    float old_look_z;
    float old_eye_x;
    float old_eye_z;
    float turned_x;
    float turned_z;
    float sine;
    float cosine;
    unsigned int blend_time;
    unsigned int blend_frames;
    int side;
    ShotFighter *victim;

    pause = g_system_paused;
    thrower = (ShotFighter *)g_camera_move.player;
    used = 0;
    side = thrower->side;
    shot_number = g_camera_throw_shot_numbers[(camera = &g_camera_state, side)];
    camera->pitch_offset = 0.0f;
    camera->yaw_offset = 0.0f;
    camera->roll_offset = 0.0f;
    turn_x = 0.0f;
    turn_yaw = 0.0f;
    g_camera_track_source = g_camera_shot_used_mask = used;
    end = camera_eval_throw_track(shot_number, side, (float)camera->mode_time);
    if (pause) {
        camera->mode_time--;
        while (0)
            camera->mode = pause; /* SHC regalloc barrier */
        return;
    }
    /* The shot is over: back to the battle camera. */
    if (camera->mode_time >= end || end < 0) {
        g_camera_throw_active = 0;
        camera->mode = SC_CAM_BATTLE;
        if (g_camera_throw_blend_out == 0) {
            camera_update_battle_view(1, 0);
            camera->ease_rate = 1.0f;
        } else {
            camera_update_battle_view(1, 0);
            camera->ease_rate = 0.0f;
        }
        camera->unk_F8 = 0;
        camera->mode_time = 0;
        return;
    }
    delta_x = g_camera_throw_shot.bx - g_camera_throw_shot.ax;
    delta_y = g_camera_throw_shot.by - g_camera_throw_shot.ay;
    delta_z = g_camera_throw_shot.bz - g_camera_throw_shot.az;
    if (0)
        delta_x += delta_y; /* SHC regalloc barrier */
    dist = sqrt(delta_x * delta_x + delta_y * delta_y + delta_z * delta_z) * TRACK_DISTANCE_SHARE /
           SC_FIXED_ONE;
    /* First frame: note which way the thrower faces. */
    if (camera->mode_time == 1) {
        blend = thrower->motion_base_turn;
        if (math_nearly_equal(blend, -0.5f)) {
            turn_x = -SC_QUARTER_TURN;
            turn_yaw = 0.5f;
        }
        if (math_nearly_equal(blend, -0.25f)) {
            turn_x = 0.0f;
            turn_yaw = SC_QUARTER_TURN;
        }
        if (math_nearly_equal(blend, 0.25f)) {
            turn_x = -0.5f;
            turn_yaw = -SC_QUARTER_TURN;
        }
        if (math_nearly_equal(blend, 0.0f)) {
            turn_x = SC_QUARTER_TURN;
            turn_yaw = 0.0f;
        }
        if (math_nearly_equal(blend, -0.25f) || math_nearly_equal(blend, 0.25f))
            g_camera_throw_shot.mirror_axis = 0;
        else
            g_camera_throw_shot.mirror_axis = 1;
        g_camera_throw_shot.sx = turn_x;
        g_camera_throw_shot.sy = turn_yaw;
    }
    turn_x = g_camera_throw_shot.sx;
    turn_yaw = g_camera_throw_shot.sy;
    kind = g_camera_throw_shot.mirror_axis;
    g_camera_throw_shot.move_x += thrower->push_x;
    g_camera_throw_shot.move_z += thrower->push_z;
    if (camera->mode_time <= HOLD_FRAMES && g_camera_throw_number != THROW_WITHOUT_HOLD &&
        g_camera_throw_no_hold == 0)
        return;
    /* Mirror, turn and move the recorded points. */
    if (g_camera_throw_mirror != 0) {
        if (kind == 1 || g_camera_throw_mirror == 2)
            g_camera_throw_shot.ax = -g_camera_throw_shot.ax;
        else
            g_camera_throw_shot.az = -g_camera_throw_shot.az;
    }
    delta_x = (look_x = g_camera_throw_shot.bx) - (eye_x = g_camera_throw_shot.ax);
    delta_y = g_camera_throw_shot.by - g_camera_throw_shot.ay;
    delta_z = (look_z = g_camera_throw_shot.bz) - (eye_z = g_camera_throw_shot.az);
    turn_x = g_camera_throw_shot.angle - turn_x;
    fsca((int)(turn_x * SC_ANGLE_UNITS), &sine, &cosine);
    old_look_z = look_z;
    old_look_x = look_x;
    turned_x = old_look_x * cosine - old_look_z * sine;
    turned_z = old_look_x * sine + old_look_z * cosine;
    g_camera_throw_shot.bx = turned_x;
    g_camera_throw_shot.bz = turned_z;
    old_eye_x = eye_x;
    old_eye_z = eye_z;
    turned_x = old_eye_x * cosine - old_eye_z * sine;
    turned_z = old_eye_x * sine + old_eye_z * cosine;
    g_camera_throw_shot.ax = turned_x;
    g_camera_throw_shot.az = turned_z;
    g_camera_throw_shot.ax += g_camera_throw_shot.x + g_camera_throw_shot.move_x;
    g_camera_throw_shot.az += g_camera_throw_shot.z + g_camera_throw_shot.move_z;
    g_camera_throw_shot.bx += g_camera_throw_shot.x + g_camera_throw_shot.move_x;
    g_camera_throw_shot.bz += g_camera_throw_shot.z + g_camera_throw_shot.move_z;
    if (0)
        delta_x = delta_z; /* SHC regalloc barrier */
    /* Angles from the eye to the point it looks at. */
    flat_len = sqrt(delta_x * delta_x + delta_z * delta_z);
    if (math_nearly_equal(delta_y, 0.0f) && math_nearly_equal(flat_len, 0.0f)) {
        pitch = SC_QUARTER_TURN;
        debug_log_stub(g_camera_atan_pitch_error_msg, delta_y, flat_len);
    } else
        pitch = atan2f(delta_y, flat_len) * SC_RADIANS_TO_TURNS;
    if (math_nearly_equal(delta_z, 0.0f) && math_nearly_equal(delta_x, 0.0f)) {
        yaw = -SC_QUARTER_TURN;
        debug_log_stub(g_camera_atan_yaw_error_msg, delta_x, delta_z);
    } else
        yaw = -(atan2f(delta_z, delta_x) * SC_RADIANS_TO_TURNS);
    if (g_camera_throw_number != THROW_WITHOUT_HOLD && g_camera_throw_no_hold == 0)
        base = HOLD_FRAMES;
    else
        base = 0;
    if (camera->mode_time == base + 1) {
        g_camera_throw_shot.from_x = camera->target_x;
        g_camera_throw_shot.from_y = camera->target_y;
        g_camera_throw_shot.from_z = camera->target_z;
        g_camera_throw_shot.from_dist = camera->distance;
        g_camera_throw_shot.from_yaw = camera->yaw;
        g_camera_throw_shot.from_pitch = camera->pitch;
    }
    /* Blend in. */
    blend_frames = g_camera_throw_blend_in;
    now = camera->mode_time;
    if ((unsigned int)now <= (unsigned int)((int)blend_frames + base) && blend_frames != 0 &&
        blend_frames != NO_BLEND) {
        blend = irate(now - base - 1, blend_frames);
        blend_frames;
        blend_frames;
        blend_frames;
        blend_frames;
        blend_frames;
        camera->target_x = g_camera_throw_shot.bx;
        camera->target_y = g_camera_throw_shot.by;
        camera->target_z = g_camera_throw_shot.bz;
        to = g_camera_throw_shot.bx;
        from = g_camera_throw_shot.from_x;
        camera->target_x = LERP(from, to, blend);
        to = g_camera_throw_shot.by;
        from = g_camera_throw_shot.from_y;
        camera->target_y = LERP(from, to, blend);
        to = g_camera_throw_shot.bz;
        from = g_camera_throw_shot.from_z;
        camera->target_z = LERP(from, to, blend);
        to = pitch;
        from = g_camera_throw_shot.from_pitch;
        camera->pitch = TURN(from, to, blend);
        to = yaw - g_camera_throw_shot.angle - turn_yaw;
        from = g_camera_throw_shot.from_yaw;
        camera->yaw = TURN(from, to, blend);
        percent = g_camera_throw_shot.distance_percent;
        camera->distance = dist;
        if (percent)
            camera->distance += (float)percent * dist / PERCENT;
        from = g_camera_throw_shot.from_dist;
        to = camera->distance;
        camera->distance = LERP(from, to, blend);
        if (0)
            camera->mode = blend_frames; /* SHC regalloc barrier */
        used = 1;
    }
    /* Blend out into the battle view. */
    blend_frames = g_camera_throw_blend_out;
    if (blend_frames > 1 && blend_frames != NO_BLEND &&
        (unsigned int)(g_camera_state.mode_time + 2) > end - blend_frames) {
        blend_time = camera->mode_time + 2 - (end - blend_frames);
        if (blend_time > blend_frames)
            blend_time = blend_frames;
        blend = rate(blend_time, blend_frames);
        camera_update_battle_view(1, 0);
        blend_frames;
        g_camera_throw_shot.from_x = camera->target_x;
        g_camera_throw_shot.from_y = camera->target_y;
        g_camera_throw_shot.from_z = camera->target_z;
        g_camera_throw_shot.from_dist = camera->distance;
        g_camera_throw_shot.from_yaw = camera->yaw;
        g_camera_throw_shot.from_pitch = camera->pitch;
        camera->target_x = g_camera_throw_shot.bx;
        camera->target_y = g_camera_throw_shot.by;
        camera->target_z = g_camera_throw_shot.bz;
        gap = g_camera_throw_shot.from_x - g_camera_throw_shot.bx;
        camera->target_x += gap * blend;
        gap = g_camera_throw_shot.from_y - g_camera_throw_shot.by;
        camera->target_y += gap * blend;
        gap = g_camera_throw_shot.from_z - g_camera_throw_shot.bz;
        camera->target_z += gap * blend;
        from = pitch;
        camera->pitch = TURN(from, g_camera_throw_shot.from_pitch, blend);
        from = yaw - g_camera_throw_shot.angle - turn_yaw;
        to = g_camera_throw_shot.from_yaw;
        camera->yaw = TURN(from, to, blend);
        camera->distance = dist;
        from = camera->distance;
        to = g_camera_throw_shot.from_dist;
        camera->distance = LERP(from, to, blend);
        used = 1;
    }
    /* In between: just the track. */
    if (!used) {
        camera->target_x = g_camera_throw_shot.bx;
        camera->target_y = g_camera_throw_shot.by;
        camera->target_z = g_camera_throw_shot.bz;
        camera->pitch = pitch;
        camera->yaw = yaw - g_camera_throw_shot.angle - turn_yaw;
        camera->distance = dist;
    }
    if (0)
        camera->mode_time = shot_number; /* SHC regalloc barrier */
    camera->ease_rate = 1.0f;
    camera->unk_F8 = 0;
    /* Stay further away from Inferno. */
    victim = thrower->opponent;
    if (victim->character == SC_CHAR_INFERNO || thrower->character == SC_CHAR_INFERNO) {
        if (INFERNO_MIN_DISTANCE > camera->distance)
            camera->distance = INFERNO_MIN_DISTANCE;
    }
}

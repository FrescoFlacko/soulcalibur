/* @unit 8c0c3d00-8c0c4aa0 -round=zero -speed */
/* Camera tracks of round intros, demos and the opening. */
#include "game/opening_scene.h"
#include "game/sc_gameplay_defs.h"
typedef struct {
    int unk_00[4];
    unsigned int length; /* 0x10 */
    int unk_14[6];
    int active; /* 0x2C */
    int unk_30[9];
    float x, y, z; /* 0x54 */
    int unk_60[2];
    float from_x, from_y, from_z; /* 0x68 */
    int unk_74[5];
    float from_roll; /* 0x88 */
    float from_pitch; /* 0x8C */
    float from_yaw; /* 0x90 */
    float from_a8; /* 0x94 */
} CameraMove;
typedef struct {
    float pitch, yaw, unk_8, roll, x, y, z;
} CameraGoal;
typedef struct {
    int opening_tracks, unk_04;
    int shot_tables[2];
    int opening_throw_table, unk_14;
    int unk_18[2];
} CameraTrackFiles;
extern CameraState g_camera_state;
extern CameraMove g_camera_move;
extern CameraGoal g_camera_fixed_intro_goal;
extern CameraTrackFiles g_camera_track_files;
extern float g_camera_track_scale;
extern int g_camera_extra_data[2];
extern void camera_update_battle_view(int a, int b);

/* The fixed fly-in of the first round at the Hoko Temple. */
#define FIXED_INTRO_FRAMES 60
#define FIXED_INTRO_MOVE_FRAMES 50
#define FIXED_INTRO_WAIT 10
#define FIXED_INTRO_PITCH 0.05f
#define FIXED_INTRO_YAW (-0.082004f)
#define FIXED_INTRO_X 9.627393f
#define FIXED_INTRO_Y 11.921146f
#define FIXED_INTRO_Z (-32.178341f)
#define FIXED_INTRO_DISTANCE 20.186112f

/* The round intro without a track: for 60 frames the camera glides from one fixed place to the battle view. */
void camera_update_fixed_round_intro(void)
{
    CameraState *cam = &g_camera_state;
    register CameraMove *move = &g_camera_move;
    int now = cam->mode_time;
    CameraGoal *goal;
    unsigned int elapsed;
    unsigned int len;
    register float pitch, yaw, share;
    float one = 1.0f;
    float distance;
    register float gap;
    if (now >= FIXED_INTRO_FRAMES) {
        cam->mode = SC_CAM_BATTLE;
        camera_update_battle_view(0, 0);
        cam->ease_rate = one;
        move->active = 0;
    } else {
        goal = &g_camera_fixed_intro_goal;
        if (now == 0) {
            goal->pitch = FIXED_INTRO_PITCH;
            goal->yaw = FIXED_INTRO_YAW;
            goal->unk_8 = 0.0f;
            goal->x = FIXED_INTRO_X;
            goal->y = FIXED_INTRO_Y;
            goal->z = FIXED_INTRO_Z;
            goal->roll = FIXED_INTRO_DISTANCE;
        }
        pitch = goal->pitch;
        yaw = goal->yaw;
        distance = goal->roll;
        move->x = goal->x;
        move->y = goal->y;
        move->z = goal->z;
        move->length = FIXED_INTRO_MOVE_FRAMES;
        if ((unsigned int)cam->mode_time > FIXED_INTRO_WAIT) {
            len = move->length;
            elapsed = cam->mode_time - (FIXED_INTRO_FRAMES - len);
            if (elapsed > len)
                elapsed = len;
            share = (float)elapsed / (float)len;
            camera_update_battle_view(-1, 0);
            move->from_x = cam->target_x;
            move->from_y = cam->target_y;
            move->from_z = cam->target_z;
            move->from_roll = cam->distance;
            move->from_yaw = cam->yaw;
            move->from_pitch = cam->pitch;
            move->from_a8 = cam->roll;
            cam->target_x = move->x;
            cam->target_y = move->y;
            cam->target_z = move->z;
            gap = move->from_x - move->x;
            cam->target_x += share * gap;
            gap = move->from_y - move->y;
            cam->target_y += share * gap;
            gap = move->from_z - move->z;
            cam->target_z += share * gap;
            gap = move->from_pitch - pitch;
            cam->pitch = pitch;
            cam->pitch += share * gap;
            gap = move->from_yaw - yaw;
            cam->yaw = yaw;
            cam->yaw = cam->yaw + share * gap;
            cam->distance = distance;
            gap = move->from_roll - distance;
            cam->distance += share * gap;
        } else {
            cam->target_x = move->x;
            cam->target_y = move->y;
            cam->target_z = move->z;
            cam->pitch = pitch;
            cam->yaw = yaw;
            cam->distance = distance;
        }
        cam->ease_rate = one;
        *(int *)((char *)cam + 0xF8) = 0;
    }
}
void camera_set_opening_tracks(int track, int track_data)
{
    CameraTrackFiles *track_files = &g_camera_track_files;
    track_files->opening_tracks = track;
    track_files->opening_throw_table = track_data;
    g_camera_track_scale = 1.0f;
}
void camera_set_fighter_shot_table_raw(Fighter *p, int table, int table_data)
{
    g_camera_track_files.shot_tables[p->side] = table;
    g_camera_track_files.unk_18[p->side] = table_data;
}
void camera_set_fighter_shot_extra_raw(Fighter *p, int extra)
{
    g_camera_extra_data[p->side] = extra;
}
typedef struct {
    int unk_00, unk_04;
    int flip; /* 0x08 */
    int unk_0C;
    unsigned int length; /* 0x10 */
    int no; /* 0x14 */
    int unk_18[2];
    float origin_x, origin_z, yaw_offset;
    int active; /* 0x2C */
    int unk_30[2];
    int use_fixed_intro;
    int unk_3C[2];
    float ax, ay, az; /* 0x44 */
    int unk_50;
    float bx, by, bz; /* 0x54 */
    int unk_60;
    int track_source;
    float from_x, from_y, from_z; /* 0x68 */
    int unk_74[5];
    float from_dist, from_pitch, from_yaw, from_a8; /* 0x88 */
    int unk_98[11];
    float roll;
    char pad_C8[0x110 - 0xC8];
    char count; /* 0x110 */
    float speed; /* 0x114 */
} ShotMove;
extern int g_system_paused;
extern float atan2f(float y, float x);
extern int rand(void);
#define MOVE (*(ShotMove *)&g_camera_move)
void camera_start_track(int track_no)
{
    CameraState *cam = &g_camera_state;
    ShotMove *move = &MOVE;
    cam->mode = SC_CAM_MANUAL;
    move->no = track_no;
    cam->mode_time = 1;
    if (0)
        move++; /* SHC regalloc barrier */
    move->active = 1;
    move->yaw_offset = 0.0f;
    move->origin_z = 0.0f;
    move->origin_x = 0.0f;
    move->use_fixed_intro = 0;
    cam->smooth_pitch = 0.0f;
    cam->smooth_yaw = 0.0f;
    cam->smooth_roll = 0.0f;
    cam->ease_rate = 1.0f;
}
int camera_eval_track(Fighter *player, unsigned int no, float t);

/* Playing a recorded track. The camera stands at three quarters of the recorded distance. */
#define TRACK_START_TIME 0.001f
#define TRACK_LEAST_TIME (-0.01f)
#define TRACK_FIRST_FRAME_END 1.01f
#define TRACK_DISTANCE_SHARE 3072.0f
#define TRACK_ROLL_SCALE 36.0f
#define TRACK_CHANNELS 7 /* eye, target and roll */
#define RAND_PER_PERCENT 327
#define EVEN_CHANCE 50
#define ROUND_INTRO_BLEND_FRAMES 42
#define RAND_RANGE 0x8000
#define DEMO_TRACK_FLAGS 20

/* Shows frame "time" of a recorded track: from the eye and the point it looks at it works out target, angles and
 * distance. At the end the camera changes to SC_CAM_MANUAL. */
void camera_play_track(Fighter *player, float time)
{
    int pause = g_system_paused;
    ShotMove *move = &MOVE;
    CameraState *cam = &g_camera_state;
    register int track_no, end;
    register float delta_x, delta_y, delta_z;
    float dist, flat_len, pitch, yaw;
    if (time < TRACK_START_TIME) {
        move->yaw_offset = 0.0f;
        move->origin_z = 0.0f;
        move->origin_x = 0.0f;
        move->use_fixed_intro = 0;
        cam->smooth_pitch = 0.0f;
        cam->smooth_yaw = 0.0f;
        cam->smooth_roll = 0.0f;
    }
    cam->distance_speed = 0.0f;
    cam->target_offset_x = 0.0f;
    cam->target_offset_y = 0.0f;
    cam->target_offset_z = 0.0f;
    cam->pitch_offset = 0.0f;
    cam->yaw_offset = 0.0f;
    cam->roll_offset = 0.0f;
    move->track_source = 2;
    move->active = 1;
    track_no = move->no;
    if (track_no < 0)
        track_no = 0;
    if (TRACK_LEAST_TIME > time)
        return;
    if (TRACK_FIRST_FRAME_END > time)
        time = 1.0f;
    end = camera_eval_track(player, track_no, time);
    if (!((float)end + -0.5f > time)) {
        cam->mode = SC_CAM_MANUAL;
        move->active = 0;
        return;
    }
    {
        float delta_x, delta_y, delta_z;
        delta_x = move->bx - move->ax;
        delta_y = move->by - move->ay;
        delta_z = move->bz - move->az;
        dist = sqrt(delta_x * delta_x + delta_y * delta_y + delta_z * delta_z) *
               TRACK_DISTANCE_SHARE / SC_FIXED_ONE;
        if (0)
            dist = delta_x + delta_z; /* SHC regalloc barrier */
    }
    if (pause) {
        cam->mode_time--;
        return;
    }
    delta_x = move->bx - move->ax;
    delta_y = move->by - move->ay;
    delta_z = move->bz - move->az;
    flat_len = sqrt(delta_x * delta_x + delta_z * delta_z);
    if (!delta_y && !flat_len)
        pitch = SC_QUARTER_TURN;
    else
        pitch = atan2f(delta_y, flat_len) * SC_RADIANS_TO_TURNS;
    if (0)
        cam->target_y = delta_y; /* SHC regalloc barrier */
    if (!delta_z && !delta_x)
        yaw = -SC_QUARTER_TURN;
    else
        yaw = -(atan2f(delta_z, delta_x) * SC_RADIANS_TO_TURNS);
    cam->target_x = move->bx;
    cam->target_y = move->by;
    cam->target_z = move->bz;
    cam->pitch = pitch;
    cam->yaw = yaw + -SC_QUARTER_TURN;
    cam->distance = dist;
    cam->roll = move->roll / TRACK_ROLL_SCALE;
    cam->ease_rate = 1.0f;
    cam->unk_F8 = 0;
}
void camera_sample_track_points(Fighter *player, float *eye, float *look_at, float time)
{
    ShotMove *move = &MOVE;
    int track_no = move->no;
    int end;
    if (track_no < 0)
        track_no = 0;
    if (0.0f > time)
        return;
    end = camera_eval_track(player, track_no, time);
    if (0)
        eye++; /* SHC regalloc barrier */
    eye[0] = move->ax;
    eye[1] = move->ay;
    eye[2] = move->az;
    look_at[0] = move->bx;
    look_at[1] = move->by;
    look_at[2] = move->bz;
    if (!((float)end + -0.5f > time))
        return;
}
typedef struct {
    float time, slope, value;
} Key;
typedef struct {
    short first, last;
} Range;
typedef struct {
    short start, end;
    Range channel[7];
} Track;
typedef struct {
    unsigned int count;
    Track track[1];
} TrackFile;
typedef struct {
    int count;
    Key key[1];
} KeyFile;
typedef struct {
    float x, y, z;
    int pad;
} TrackPoint;
typedef struct {
    float x, y, z;
} CameraScale;
extern int g_camera_track_source;
extern TrackPoint g_camera_track_points[2];
extern float g_camera_track_roll;
extern CameraScale g_character_size_camera_scales[];
extern float camera_hermite_interpolate(Key *a, Key *b, float t, int unused);
/* Reads track "track_no" at frame "time": eye, point it looks at and roll. The positions are scaled to the size of the
 * character. Returns the last frame of the track, or -1 when it is over or missing. */
int camera_eval_track(Fighter *player, unsigned int track_no, float time)
{
    short start;
    TrackFile *file = *(TrackFile **)&g_camera_track_files;
    unsigned int count;
    Track *tracks;
    Track *track;
    KeyFile *keys;
    short end;
    int channel;
    Key *next;
    float unused_ti;
    float unused_r;
    register float *unused_o;
    int unused_n;
    int key_no;
    Key *cur;
    Range *channels;
    float *roll;
    Range *range;
    Key *prev;
    float out[TRACK_CHANNELS];
    float *value;
    register float scale;
    float base;
    register TrackPoint *eye;
    Key *key;
    TrackPoint *look_at;
    float now;
    if (0)
        prev = file; /* SHC regalloc barrier */
    tracks = file->track;
    count = file->count;
    g_camera_track_source = 2;
    keys = (KeyFile *)&tracks[count];
    if (track_no >= count) {
        return -1;
    }
    track = &tracks[track_no];
    start = track->start;
    end = track->end;
    if (!((float)(end - start - 1) > time)) {
        return -1;
    }
    now = base = start;
    now += time;
    for (channel = 0; channel < TRACK_CHANNELS; channel++) {
        channels = track->channel;
        range = &channels[channel];
        key = keys->key;
        key_no = range->first;
        if (0)
            out[channel] = prev->value; /* SHC regalloc barrier */
        for (cur = &key[key_no]; !(cur->time > now); cur = &key[key_no]) {
            key_no++;
        }
        if (key_no == 0) {
            if (0)
                track = range; /* SHC regalloc barrier */
            if (0)
                base = time; /* SHC regalloc barrier */
            key_no = 1;
        }
        prev = &key[key_no - 1];
        if (key_no <= range->last) {
            next = &key[key_no];
            out[channel] = camera_hermite_interpolate(prev, next, time + base, channel);
        } else {
            out[channel] = prev->value;
        }
    }
    eye = g_camera_track_points;
    look_at = eye + 1;
    scale = g_character_size_camera_scales[player->character].x;
    value = out;
    roll = &out[6];
    for (; value < roll;) {
        *value *= scale;
        value++;
        *value *= scale;
        value++;
        *value *= scale;
        value++;
    }
    eye->x = out[0];
    eye->y = out[1];
    eye->z = out[2];
    look_at->x = out[3];
    look_at->y = out[4];
    look_at->z = out[5];
    g_camera_track_roll = ((float *)&out)[6];
    if (time != end - start - 1) {
        return end;
    }
    return -1;
}
typedef struct {
    char pad_000[0x70];
    int round_number;
    char pad_074[0x1AC - 0x74];
    int stage_id;
    char pad_1B0[0x2E8 - 0x1B0];
    short *start_positions;
} MatchState;
extern MatchState g_match;
extern Fighter g_fighters[2];
extern int g_camera_demo_flags[];
extern int g_camera_demo_tracks[];
extern int camera_eval_round_intro_track(int n, float t);
typedef struct {
    char pad_0000[0x7CB8];
    int round_wins;
    char pad_7CBC[0x86DC - 0x7CBC];
} IntroFighter;
typedef struct {
    int unk_00[2];
    unsigned int flip : 32;
} MoveFlip; /* same word, stored without the shared zero */
void camera_update_round_intro(void)
{
    int pause = g_system_paused;
    CameraState *cam = &g_camera_state;
    ShotMove *shot = &MOVE;
    float time = (float)cam->mode_time * shot->speed;
    MatchState *match = &g_match;
    register short *start = match->start_positions;
    register int end;
    int track;
    IntroFighter *p, *other;
    register unsigned int len;
    unsigned int blend_time;
    int wins_1, wins_2;
    register float delta_x, delta_y, delta_z, gap;
    float span_x, span_y, span_z, lead, dist, flat_length, pitch, yaw, rot, rate;
    if (time == 0.0f) {
        if (0)
            track = start[1]; /* SHC regalloc barrier */
        shot->origin_x = start[0] / SC_MILLI;
        if (0)
            wins_1++; /* SHC regalloc barrier */
        shot->origin_z = start[1] / SC_MILLI;
        shot->yaw_offset = -(int)(unsigned short)start[3] / SC_FIXED_ONE;
        shot->no = rand() / (RAND_RANGE / shot->count);
        shot->use_fixed_intro = 0;
        track = shot->no;
        if (track == 3)
            track = 1;
        if (0)
            track = start[0]; /* SHC regalloc barrier */
        if (track == 6)
            track = 2;
        if (track == 7)
            track = 5;
        shot->no = track;
        if (match->stage_id == SC_STAGE_HOKO_TEMPLE && match->round_number == 1) {
            shot->use_fixed_intro = 1;
            camera_update_fixed_round_intro();
            return;
        }
        shot->flip = 1;
        p = other = (IntroFighter *)g_fighters;
        other += 1;
        wins_1 = p->round_wins;
        wins_2 = other->round_wins;
        ((MoveFlip *)shot)->flip = 0;
        if (wins_1 > wins_2) {
            shot->flip = 1;
            if (0)
                shot->no += wins_1; /* SHC regalloc barrier */
        } else if (wins_1 == wins_2) {
            if (rand() / RAND_PER_PERCENT < EVEN_CHANCE)
                shot->flip = 1;
        }
        cam->smooth_pitch = 0.0f;
        cam->smooth_yaw = 0.0f;
    }
    if (shot->use_fixed_intro == 1) {
        camera_update_fixed_round_intro();
        return;
    }
    cam->distance_speed = 0.0f;
    cam->target_offset_x = 0.0f;
    cam->target_offset_y = 0.0f;
    cam->target_offset_z = 0.0f;
    cam->pitch_offset = 0.0f;
    cam->yaw_offset = 0.0f;
    cam->roll_offset = 0.0f;
    shot->track_source = 2;
    shot->active = 1;
    {
        short *start = match->start_positions;
        rot = -(int)(unsigned short)start[3] / SC_FIXED_ONE;
    }
    end = shot->no;
    if (end < 0 || end > shot->count)
        end = 0;
    if (0)
        end++; /* SHC regalloc barrier */
    else
        end = camera_eval_round_intro_track(end, time);
    if (shot->flip == 1) {
        shot->bx = -shot->bx;
        shot->ax = -shot->ax;
    }
    span_x = shot->bx - shot->ax;
    if (0) {
        span_x++;
        span_z++;
    } /* SHC regalloc barrier */
    span_y = shot->by - shot->ay;
    span_z = shot->bz - shot->az;
    dist = sqrt(span_x * span_x + span_y * span_y + span_z * span_z) * TRACK_DISTANCE_SHARE /
           SC_FIXED_ONE;
    if (!((float)end > time)) {
        cam->mode = SC_CAM_BATTLE;
        camera_update_battle_view(0, 0);
        cam->unk_08 = 1;
        shot->active = 0;
        return;
        if (0)
            wins_1 = wins_2; /* SHC regalloc barrier */
    }
    if (pause) {
        cam->mode_time--;
        return;
    }
    delta_x = shot->bx - shot->ax;
    delta_y = shot->by - shot->ay;
    delta_z = shot->bz - shot->az;
    shot->ax += shot->origin_x;
    shot->az += shot->origin_z;
    shot->bx += shot->origin_x;
    shot->bz += shot->origin_z;
    flat_length = sqrt(delta_x * delta_x + delta_z * delta_z);
    if (!delta_y && !flat_length)
        pitch = SC_QUARTER_TURN;
    else {
        pitch = atan2f(delta_y, flat_length) * SC_RADIANS_TO_TURNS;
        if (0)
            cam->target_y = delta_y + delta_z; /* SHC regalloc barrier */
    }
    if (!delta_z && !delta_x)
        yaw = -SC_QUARTER_TURN;
    else
        yaw = -(atan2f(delta_z, delta_x) * SC_RADIANS_TO_TURNS);
    lead = 2.0f;
    shot->length = ROUND_INTRO_BLEND_FRAMES;
    yaw = yaw - rot + SC_QUARTER_TURN;
    if (time + lead > (float)(unsigned int)(end - ROUND_INTRO_BLEND_FRAMES)) {
        len = shot->length;
        blend_time = (unsigned int)(time - (float)(end - len) + lead);
        if (blend_time > len)
            blend_time = len;
        rate = (float)blend_time / (float)len;
        camera_update_battle_view(-1, 0);
        shot->from_x = cam->target_x;
        shot->from_y = cam->target_y;
        shot->from_z = cam->target_z;
        shot->from_dist = cam->distance;
        shot->from_yaw = cam->yaw;
        shot->from_pitch = cam->pitch;
        shot->from_a8 = cam->roll;
        cam->target_x = shot->bx;
        cam->target_y = shot->by;
        cam->target_z = shot->bz;
        gap = shot->from_x - shot->bx;
        cam->target_x += rate * gap;
        gap = shot->from_y - shot->by;
        cam->target_y += rate * gap;
        gap = shot->from_z - shot->bz;
        cam->target_z += rate * gap;
        {
            float from = pitch, pitch_gap;
            pitch_gap = shot->from_pitch - from;
            cam->pitch = from;
            cam->pitch += rate * pitch_gap;
        }
        gap = shot->from_yaw - yaw;
        cam->yaw = yaw;
        cam->yaw += rate * gap;
        if (0)
            flat_length = gap; /* SHC regalloc barrier */
        cam->distance = dist;
        gap = shot->from_dist - dist;
        cam->distance += rate * gap;
    } else {
        cam->target_x = shot->bx;
        cam->target_y = shot->by;
        cam->target_z = shot->bz;
        cam->pitch = pitch;
        cam->yaw = yaw;
        cam->distance = dist;
    }
    cam->ease_rate = 1.0f;
    cam->unk_F8 = 0;
}
void camera_set_demo_tracks(int track, int track_data)
{
    int i;
    g_camera_demo_tracks[0] = track;
    g_camera_demo_tracks[3] = track_data;
    for (i = 0; i < DEMO_TRACK_FLAGS; i++)
        g_camera_demo_flags[i] = 0;
}
void camera_set_demo_extra_data(int extra)
{
    g_camera_extra_data[0] = extra;
}
void camera_reset_demo_origin(Fighter *p)
{
    ShotMove *move = &MOVE;
    CameraState *cam;
    move->origin_x = *(float *)((char *)p + 0x78BC);
    move->origin_z = *(float *)((char *)p + 0x78C4);
    move->yaw_offset = -SC_QUARTER_TURN;
    cam = &g_camera_state;
    cam->smooth_pitch = 0.0f;
    cam->smooth_yaw = 0.0f;
}

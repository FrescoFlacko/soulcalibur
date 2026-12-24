/* @unit 8c0a6080-8c0a6dc0 @fill NOP:00 -round=zero -speed */
/* Face and hand animation: plays expression scripts and blends the face poses. */

#include "game/node_list.h"
#include "game/sc_gameplay_defs.h"

typedef struct Item {
    struct Item *prev, *next;
    int state;
    int key;
    unsigned int value;
} Item;

typedef struct {
    float x, y, z, w;
} Quat;
typedef struct {
    float m[16];
} Matrix;
typedef struct {
    float u, v;
} Uv;

/* One step of a script: a frame and what to do on it. */
typedef struct {
    short frame, target, value, start_frame;
} Step;
typedef struct {
    short start, length, script, unk_06;
} Motion;
typedef struct {
    short first, last;
} Pair;

typedef struct {
    float frame; /* 0x00 */
    float time; /* 0x04 */
    float start; /* 0x08 */
    float length; /* 0x0C */
    float rate; /* 0x10 */
    int timer; /* 0x14 */
    int wait; /* 0x18 */
    int *blink; /* 0x1C */
    int kind; /* 0x20 */
    Pair pair; /* 0x24 */
    Step *script; /* 0x28 */
    Step *step; /* 0x2C */
} Player;

/* A run of bones turning from one pose to another. */
typedef struct {
    int first; /* 0x00 */
    int count; /* 0x04 */
    int time; /* 0x08 */
    float rate; /* 0x0C */
    float phase; /* 0x10 */
    float scale; /* 0x14 */
    Quat *now; /* 0x18 */
    Quat *from; /* 0x1C */
    Quat *to; /* 0x20 */
} Turn;

typedef struct {
    int unk_00;
    int count; /* 0x04 */
    int time; /* 0x08 */
    float rate; /* 0x0C */
    float phase; /* 0x10 */
    float scale; /* 0x14 */
    float now; /* 0x18 */
    float from; /* 0x1C */
    float to; /* 0x20 */
} Slide;

typedef struct {
    NodeList list; /* 0x000 */
    Item item[8]; /* 0x00C */
    Turn turn[3]; /* 0x0AC */
    Slide slide; /* 0x118 */
    Quat now[2][16]; /* 0x13C */
    Quat pose[16][16]; /* 0x33C */
} Body;

typedef struct {
    Uv uv[3][16];
    char unk_180[72];
    Uv *target[3]; /* 0x1C8 */
} Texture;

typedef struct {
    char unk_00[20];
    unsigned short wait;
} Source;
typedef struct {
    char unk_00[24];
    short x, y, z, parent;
} Bone;

typedef struct {
    char unk_000[12];
    Bone *bone; /* 0x00C */
    char unk_010[0x1D4 - 16];
    Matrix *matrix; /* 0x1D4 */
    char unk_1d8[0x25C - 0x1D8];
    Uv uv[3]; /* 0x25C */
} Model;

typedef struct {
    char unk_0000[0x438];
    Body body; /* 0x0438 */
    Player play; /* 0x1774 */
    Step script[1024]; /* 0x17A4 */
    Motion motion[48]; /* 0x37A4 */
    Texture texture; /* 0x3924 */
    int flags; /* 0x3AF8 */
    char unk_3afc[0x5C00 - 0x3AFC];
    float mouth_open;
    int damage_taken;
    int damage_dealt;
    char unk_5c0c[0x5CC0 - 0x5C0C];
    int file_character; /* 0x5CC0 */
    char unk_5cc4[0x5CD8 - 0x5CC4];
    Source *profile; /* 0x5CD8 */
    char unk_5cdc[0x5D9C - 0x5CDC];
    Model *model; /* 0x5D9C */
    char unk_5da0[0x783C - 0x5DA0];
    int expression; /* 0x783C */
    char unk_7840[0x7F04 - 0x7840];
    float look_offset_b; /* 0x7F04 */
    char unk_7f08[0x86DC - 0x7F08];
} Work; /* 0x86DC bytes */

typedef struct {
    int offset, size;
} Entry;
typedef struct {
    char unk_00[28];
    unsigned short count;
} PoseFile;

extern Pair g_face_expression_pairs[];
extern int g_face_blink_tables[2][18];
extern int g_face_wake_blink_sequence[32];
extern float g_face_scale_table[16];
extern float g_face_slide_offsets[4];
extern float g_face_mouth_open_table[];
extern int g_system_game_frame, g_system_paused;
extern Work g_fighters[2];
extern Step g_face_common_scripts[];
extern int g_face_common_flags;
extern int rand(void);
extern void math_mtx_mul(Matrix *to, Matrix *a, Matrix *b);
extern void math_mtx_rot_zyx(Matrix *to, float x, float y, float z);
extern void node_list_init(NodeList *list, int count, int size);
extern void node_list_take(NodeList *list, Item **node);
extern void node_list_release(NodeList *list, Item **node);
extern void lz_decompress(void *from, void *to);

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define ALIGN32(x) (((int)(x) + 31) & ~31)

void face_reset(Work *work);
void face_set_expression(Work *work, int kind);
int face_request_pose(Work *work, int key, int value);

/* Bits of Work.flags: what the loaded face file has. */
#define FACE_HAS_TEXTURE_SCRIPTS 8
#define FACE_HAS_MOTIONS 16
#define FACE_FLAGS_POSES 3
#define FACE_FLAG_11 0x800
#define FACE_FLAGS_POSES_11 0x803
#define FACE_SCRIPT_LENGTH_FLAG 1024
#define FACE_BONES 16
#define POSE_FILE_HEADER 32
#define MAX_REQUESTS 8
#define DEFAULT_LENGTH 15.0f

/* Load the hand and face data that follows the model file and start its player. */
void face_load(Work *work, register Entry *file)
{
    register int flags;
    register Body *body;
    register int left;
    register Quat *to;
    PoseFile *block;
    Quat *from;
    char *data;
    register Texture *texture;
    register Entry *entry;
    register Uv **target;
    register Uv *uv;

    entry = file;
    data = (char *)file;
    flags = 0;
    if (g_face_common_flags & 1) {
        data += entry[1].offset;
        entry += 2;
        if (entry->size > 0) {
            texture = &work->texture;
            lz_decompress(data, texture);
            target = texture->target;
            uv = work->model->uv;
            *target++ = uv++;
            *target++ = uv++;
            *target = uv;
            flags = FACE_FLAGS_POSES;
            if (work->file_character != SC_CHAR_NIGHTMARE &&
                work->file_character != SC_CHAR_INFERNO)
                flags = FACE_FLAGS_POSES_11;
        }
        data += ABS(entry->size);
        entry++;
        if (entry->size > 0) {
            lz_decompress(data, work->script);
            flags |= FACE_HAS_TEXTURE_SCRIPTS;
        }
        data += ABS(entry->size);
        entry++;
        if (entry->size > 0) {
            lz_decompress(data, work->motion);
            flags |= FACE_HAS_MOTIONS;
        }
        data += ABS(entry->size);
        block = (PoseFile *)ALIGN32(data);
        body = &work->body;
        from = (Quat *)(ALIGN32(data) + POSE_FILE_HEADER);
        to = body->pose[0];
        for (left = block->count * FACE_BONES; left > 0; left--)
            *to++ = *from++;
    } else
        flags = FACE_FLAG_11;
    work->flags = flags;
    face_reset(work);
    work->damage_taken = work->damage_dealt = 0;
}

void face_reset_all(void)
{
    Work *work;
    int i;

    work = g_fighters;
    i = 2;
    for (; i > 0; i--, work++)
        face_reset(work);
}

/* Groups of bones that turn on their own: bone 11, bone 10, and 1 to 9. */
#define GROUP_1_BONE 11
#define GROUP_2_BONE 10
#define GROUP_3_COUNT 9

/* Puts a face back to its first pose. Blinking starts at a random time when the profile has an expression, and three
 * groups of bones (11, 10 and 1 to 9) are set to turn at rest from the current pose. */
void face_reset(Work *work)
{
    Player *play;
    Body *body;
    Turn *turn;
    Slide *slide;
    Quat *from;
    Quat *to;
    int i;
    int flags;

    node_list_init(&work->body.list, MAX_REQUESTS, sizeof(Item));
    play = &work->play;
    flags = work->flags;
    play->step = 0;
    work->expression = 0;
    if (flags & 2) {
        play->wait = work->profile->wait;
        play->timer = -play->wait - (rand() & SC_ROLL_256);
        face_set_expression(work, 0);
    } else {
        play->timer = play->wait = play->frame = 0.0f;
        play->length = DEFAULT_LENGTH;
    }
    play->blink = g_face_blink_tables[g_system_game_frame & 1];
    body = &work->body;
    turn = body->turn;
    turn->first = GROUP_1_BONE;
    turn->count = 1;
    turn->time = 0;
    turn->phase = 0.0f;
    turn->rate = 0.0f;
    turn->scale = 1.0f;
    turn->now = &body->now[0][GROUP_1_BONE];
    turn->from = &body->now[1][GROUP_1_BONE];
    turn++;
    turn->first = GROUP_2_BONE;
    turn->count = 1;
    turn->time = 0;
    turn->phase = 0.0f;
    turn->rate = 0.0f;
    turn->scale = 1.0f;
    turn->now = &body->now[0][GROUP_2_BONE];
    turn->from = &body->now[1][GROUP_2_BONE];
    turn++;
    turn->first = 1;
    turn->count = GROUP_3_COUNT;
    turn->time = 0;
    turn->phase = 0.0f;
    turn->rate = 0.0f;
    turn->scale = 1.0f;
    turn->now = &body->now[0][1];
    turn->from = &body->now[1][1];
    slide = &body->slide;
    slide->count = slide->time = 0;
    slide->now = slide->from = slide->to = 0.0f;
    slide->rate = slide->phase = 0.0f;
    slide->scale = 1.0f;
    work->look_offset_b = 0.0f;
    from = body->pose[0];
    to = body->now[0];
    for (i = FACE_BONES; i > 0; i--)
        *to++ = *from++;
}

/* Expressions. 3 and 4 wake up, 8 to 10 keep the eyes as they are. */
#define EXPRESSION_WAKE 3
#define EXPRESSION_WAKE_2 4
#define EXPRESSION_STILL_1 8
#define EXPRESSION_STILL_2 9
#define EXPRESSION_STILL_3 10
#define WAKE_BLINK_FRAMES 32

/* Steps of a script that do more than set a pose. */
#define STEP_START_BLINKING (-3)
#define STEP_STOP_BLINKING (-4)

/* Key of a request: what to set below, how strongly above bit 12. */
#define KEY_BLEND 0x8000
#define KEY_BLEND_2ND 0x8001
#define KEY_BLEND_3RD 0x8002
#define KEY_TARGET_MASK 0xFFF
#define KEY_STRENGTH_SHIFT 12
#define KEY_STRENGTH_MASK 15
#define KEY_STRENGTH_BITS 0xF000
#define TARGET_LOOK 3
#define REQUESTS_PER_FRAME 4
#define TURN_FRAMES 4
#define TURN_RATE 0.25f
#define SLIDE_TIME_MASK 3
#define SLIDE_TIME_UNIT 4
#define TURN_GROUPS 3
#define SLIDE_KEEP 0.94f
#define FACE_FIRST_BONE 18
#define POSITION_SCALE 16000.0f
#define SCRIPT_RATE_SCALE 0.4f

/* One frame: step the script, start the turns it asked for, blend the poses and place the bones. */
void face_update(Work *work)
{
    Player *play;
    register int kind;
    register int timer;
    register int value;
    register int id;
    register Step *step;
    register Body *body;
    Body *last;
    register Item *item;
    Item *node;
    register int count;
    register Turn *turn;
    register Slide *slide;
    register int bones_left;
    int which;
    register Uv *uv;
    register Uv *target;
    register Texture *texture;
    register unsigned int key;
    register Quat *swap;
    register float remaining;
    float k;
    register float strength;
    register Quat *to;
    register Quat *from;
    register Quat *now;
    register Model *model;
    register Turn *part;
    register Quat *rot;
    register Matrix *root;
    register Matrix *matrix;
    register Bone *bone;
    register int first;
    int left;
    int i;
    register int j;
    register float w;

    /* Step the script and collect the keys that start now. */
    if (!g_system_paused) {
        play = &work->play;
        kind = work->expression;
        if (play->kind != kind)
            face_set_expression(work, kind);
        timer = play->timer;
        if (timer < 0) {
            timer++;
            if (!timer) {
                timer++;
                play->blink = g_face_blink_tables[g_system_game_frame & 1];
            }
            play->timer = timer;
        } else {
            kind -= EXPRESSION_WAKE;
            if (kind == 0 || kind == 1) {
                if (timer) {
                    if (timer >= WAKE_BLINK_FRAMES) {
                        work->expression = 0;
                        play->timer = 0;
                        face_set_expression(work, 0);
                    } else {
                        value = g_face_wake_blink_sequence[timer];
                        timer++;
                        play->timer = timer;
                        if (value != -1) {
                            face_request_pose(work, kind, value);
                            face_request_pose(work, kind | KEY_BLEND, value);
                        }
                    }
                }
            } else if (timer) {
                value = play->blink[timer];
                if (value == -2) {
                    value = play->pair.first;
                    id = 0;
                    play->timer = -play->wait - (rand() & SC_ROLL_256);
                } else {
                    timer++;
                    id = 0;
                    play->timer = timer;
                }
                if (value != -1) {
                    face_request_pose(work, id, value);
                    face_request_pose(work, id | KEY_BLEND, value);
                    id++;
                    face_request_pose(work, id, value);
                    face_request_pose(work, id | KEY_BLEND, value);
                }
            }
        }
        step = play->step;
        if (step) {
            if (step->frame == STEP_START_BLINKING) {
                play->timer = -play->wait - (rand() & SC_ROLL_256);
                step++;
            } else if (step->frame == STEP_STOP_BLINKING) {
                play->timer = 0;
                face_request_pose(work, 0, play->pair.first);
                face_request_pose(work, 1, play->pair.first);
                face_request_pose(work, KEY_BLEND, play->pair.first);
                face_request_pose(work, KEY_BLEND_2ND, play->pair.first);
                step++;
            }
            while (step->frame <= play->frame) {
                if (step->frame < 0)
                    break;
                face_request_pose(work, step->target, step->value);
                step++;
            }
            play->frame += play->rate;
            if (step->frame == -2) {
                if (!(play->frame < 0.0f))
                    play->frame = step->start_frame;
                else
                    play->frame += play->rate;
                if (play->frame == 0.0f) {
                    if (step->value != -1 && step->value <= play->time) {
                        play->step++;
                        play->frame = play->step->frame - 4;
                    } else {
                        play->step += step->target;
                        play->frame = play->step->frame;
                    }
                } else
                    play->step = step;
            } else if (step->frame == -1) {
                play->step = 0;
                face_request_pose(work, 0, play->pair.first);
                face_request_pose(work, 1, play->pair.first);
                face_request_pose(work, KEY_BLEND, play->pair.first);
                face_request_pose(work, KEY_BLEND_2ND, play->pair.first);
                face_request_pose(work, 2, play->pair.last);
            } else if (play->frame == play->start) {
                play->step = play->script;
                play->frame = 0.0f;
            } else
                play->step = step;
            play->time += play->rate;
        }
    }
    /* Start the turns of those keys. */
    body = &work->body;
    item = (Item *)body->list.used;
    for (count = 0; count < MAX_REQUESTS; count++) {
        if (!item)
            break;
        if (count < REQUESTS_PER_FRAME) {
            id = item->key;
            which = id & KEY_TARGET_MASK;
            id = ((unsigned int)id >> KEY_STRENGTH_SHIFT) & KEY_STRENGTH_MASK;
            if (which == TARGET_LOOK) {
                slide = &body->slide;
                slide->scale = g_face_scale_table[id];
                key = item->value;
                slide->from = slide->now;
                slide->to = g_face_slide_offsets[key >> 2];
                key = ((key & SLIDE_TIME_MASK) + 2) * SLIDE_TIME_UNIT;
                slide->count = key;
                slide->time = key;
                slide->rate = 1.0f / key;
                slide->phase = 0.0f;
            } else {
                texture = &work->texture;
                if (id) {
                    turn = &body->turn[which];
                    turn->time = TURN_FRAMES;
                    turn->rate = TURN_RATE;
                    turn->phase = 0.0f;
                    turn->scale = g_face_scale_table[id];
                    swap = turn->from;
                    turn->from = turn->now;
                    turn->now = swap;
                    turn->to = &body->pose[item->value][turn->first];
                    if (which == 2)
                        work->mouth_open =
                            g_face_mouth_open_table[item->value] * g_face_scale_table[id];
                } else if (which != 2) {
                    uv = &texture->uv[which][item->value];
                    target = texture->target[which];
                    if (uv->u != -1.0f)
                        *target = *uv;
                }
            }
            node = item;
            node_list_release(&body->list, &node);
            item = node;
        } else {
            item->state++;
            item = item->next;
        }
    }
    last = &work->body;
    /* Move every turn along its curve. */
    if (!g_system_paused) {
        turn = last->turn;
        i = TURN_GROUPS;
        for (; i > 0; i--) {
            if (turn->time > 0) {
                remaining = turn->phase += turn->rate;
                remaining = 1.0f - remaining;
                turn->time--;
                remaining *= remaining;
                bones_left = turn->count;
                to = turn->to;
                from = turn->from;
                k = 1.0f - remaining;
                now = turn->now;
                strength = k * turn->scale;
                for (; bones_left > 0; bones_left--) {
                    now->x = from->x * remaining + to->x * k;
                    now->y = from->y * remaining + to->y * strength;
                    now->z = from->z * remaining + to->z * strength;
                    now->w = from->w * remaining + to->w * strength;
                    from++;
                    now++;
                    to++;
                }
            }
            turn++;
        }
        slide = &last->slide;
        if (slide->time > 0) {
            remaining = slide->phase += slide->rate;
            remaining = 1.0f - remaining;
            slide->time--;
            remaining *= remaining;
            strength = (1.0f - remaining) * slide->scale;
            slide->now = slide->from * remaining + slide->to * strength;
        }
        slide->now *= SLIDE_KEEP;
    }
    /* Place the bones. */
    part = last->turn;
    model = work->model;
    root = model->matrix + 2;
    matrix = root + FACE_FIRST_BONE;
    bone = model->bone + FACE_FIRST_BONE;
    j = TURN_GROUPS;
    for (; j > 0; j--) {
        first = part->first;
        rot = part->now;
        matrix += first;
        bone += first;
        for (left = part->count; left > 0; left--, matrix++, bone++) {
            w = rot->x;
            math_mtx_rot_zyx(matrix, rot->y, rot->z, rot->w);
            matrix->m[0] *= w;
            matrix->m[1] *= w;
            matrix->m[2] *= w;
            matrix->m[12] = bone->x / POSITION_SCALE;
            matrix->m[13] = bone->y / POSITION_SCALE;
            matrix->m[14] = bone->z / POSITION_SCALE;
            math_mtx_mul(matrix, &root[bone->parent], matrix);
            rot++;
        }
        first += part->count;
        matrix -= first;
        bone -= first;
        part++;
    }
    work->look_offset_b = last->slide.now;
}

/* Play script `index`. */
void face_play_script(Work *work, int index, float scale)
{
    Player *play;
    Motion *motion;

    if (work->flags & 2) {
        play = &work->play;
        motion = &work->motion[index];
        play->frame = play->time = 0.0f;
        play->length = motion->length;
        play->start = motion->start;
        play->rate = scale * SCRIPT_RATE_SCALE + 1.0f;
        if (motion->script >= 0)
            play->step = play->script = &work->script[motion->script];
        else
            play->step = play->script = &g_face_common_scripts[-motion->script - 1];
    }
}

void face_set_expression(Work *work, int kind)
{
    Player *play;

    play = &work->play;
    play->kind = kind;
    if (work->flags & 2) {
        play->pair = g_face_expression_pairs[kind];
        if (kind == 1) {
            play->wait = work->profile->wait / 2;
            if (play->timer >= 0)
                play->timer = -play->wait - (rand() & SC_ROLL_256);
        } else if (kind == EXPRESSION_WAKE || kind == EXPRESSION_WAKE_2) {
            play->timer = 1;
        } else if (kind == EXPRESSION_STILL_1 || kind == EXPRESSION_STILL_2 ||
                   kind == EXPRESSION_STILL_3) {
            play->timer = 0;
        } else {
            play->wait = work->profile->wait;
            if (play->timer >= 0)
                play->timer = -play->wait - (rand() & SC_ROLL_256);
        }
        face_request_pose(work, 0, play->pair.first);
        face_request_pose(work, 1, play->pair.first);
        face_request_pose(work, KEY_BLEND, play->pair.first);
        face_request_pose(work, KEY_BLEND_2ND, play->pair.first);
        if (!play->step)
            face_request_pose(work, KEY_BLEND_3RD, play->pair.last);
    }
}
void face_set_script_length(Work *work, int value)
{
    if (work->flags & FACE_SCRIPT_LENGTH_FLAG)
        work->play.length = (float)value;
}

int face_request_pose(Work *work, int key, int value)
{
    register NodeList *list;
    register Item *item;
    Item *found;
    register int id;
    int group;
    register int differs;
    register int item_blends;

    list = &work->body.list;
    item = (Item *)list->used;
    id = key & KEY_TARGET_MASK;
    group = key & KEY_STRENGTH_BITS;
    for (; item; item = item->next) {
        if (id == (item->key & KEY_TARGET_MASK)) {
            differs = group ? 1 : 0;
            item_blends = item->key & KEY_STRENGTH_BITS ? 1 : 0;
            differs ^= item_blends;
            if (!differs) {
                item->key = key;
                item->value = value;
                item->state = 1;
                return 0;
            }
        }
    }
    node_list_take(list, &found);
    item = found;
    if (item) {
        item->key = key;
        item->value = value;
        item->state = 1;
        return 0;
    }
    return -1;
}

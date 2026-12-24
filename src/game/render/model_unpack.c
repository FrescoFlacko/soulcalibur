/* @unit 8c0421c0-8c042a00 -round=zero -speed */
/* Unpacks the models of a fighter: body, weapon, shadow and other shapes. */
#include "game/sc_ui_defs.h"

#define WEAPON_FLEX_1 0x200 /* weapon kinds that bend; they differ in length and softness */
#define WEAPON_FLEX_2 0x300

typedef struct {
    int word[4];
} Block;
typedef struct {
    char *strips;
    char *data;
    short *tex;
    unsigned short count;
    short unk_0E;
    int unk_10;
    short unk_14;
    short has_tex;
    char pad_18[8];
} Node;
typedef struct {
    int unk_00[2];
    int ofs[2];
    int tex_id;
    int unk_14;
    char *mtx;
    unsigned short count;
    unsigned short kind;
    Node node[1];
} Head;
typedef struct {
    int count;
    int ofs[1];
} Pack;
typedef struct {
    char b[64];
} Tex;

typedef struct Actor Actor;
typedef struct Look Look;

struct Actor {
    Head *head;
    Head *body;
    Head *extra;
    Node *head_node;
    Node *body_node;
    Node *extra_node;
    char pad_0018[0x180];
    signed char body_draw_mode;
    char pad_0199[0x1];
    signed char weapon_draw_mode;
    char pad_019B[0x5];
    short body_part_count;
    char pad_01A2[0x4];
    short weapon_part_count;
    char pad_01A8[0x4];
    short shadow_part_count;
    char pad_01AE[0x2];
    int weapon_part_mask;
    char pad_01B4[0x8];
    short mood;
    char pad_01BE[0x2];
    short blink;
    char pad_01C2[0x2];
    float sway_side;
    float sway_front;
    short flash_shade;
    short flash_alpha;
    unsigned char *skin;
    void *joints;
    void *other_joints;
    char pad_01DC[0x50];
    int blend;
    int shine_color;
    float shine_size;
    float shine_u;
    float shine_v;
    signed char weapon_blue;
    signed char weapon_green;
    signed char weapon_red;
    char pad_0243[0x1];
    signed char weapon_extra_blue;
    signed char weapon_extra_green;
    signed char weapon_extra_red;
    char pad_0247[0x1];
    unsigned short tint_u;
    unsigned short tint_v;
    char pad_024C[0x20];
    short look;
    char pad_026E[0x6A];
    int weapon_flex;
    char pad_02DC[0x40];
    Block block[1];
    char pad_032C[0x10dc - 0x32c];
    char pose[0x45d8 - 0x10dc];
    int unk_45D8;
};

struct Look {
    short unk_0000;
    short most;
    short least;
    short lift;
    char pad_0008[0x10];
    float turn_rate;
    float tilt_rate;
    float turn;
    float tilt;
    char pad_0028[0x4];
    float mtx[16];
    int unk_6C;
};

extern Actor g_fighter_models[2];
extern unsigned char g_model_lights[][0x90];
extern Tex g_fighter_weapon_textures[], g_fighter_body_textures[];
extern int g_system_skin_override[];
extern char g_skin_override_face_jpeg[];
extern int lz_decompress(char *src, char *dst);
extern void kmLoadTexture(Tex *tex, char *data, int a, int b);
extern void math_mtx_set_scale(float *mtx, float scale);
extern void texture_replace_from_image(Tex *tex, char *name, char *data);
typedef struct {
    int on;
} Slot;
typedef struct {
    int slot[2];
} Slots;
typedef struct {
    short a, b;
} Two;
extern void *memset(void *p, int c, unsigned int n);

extern void model_set_weapon_color(int, float, float, float);
extern void model_setup_weapon_flex(int, float, float, float, float, float);

static void Move(int *offset, Head *head)
{
    int i;
    for (i = 0; offset + i < head->ofs + 2 && offset[i] > 0; i++)
        offset[i] += (int)head;
}
static void Move2(int *offset, Head *head)
{
    int *link;
    for (link = offset; link < head->ofs + 2 && *link > 0; link++)
        *offset++ += (int)head;
}
static void Move3(int *offset, Head *head)
{
    int *link, *out;
    for (link = offset, out = offset; link < head->ofs + 2 && *link > 0; link++)
        *out++ += (int)head;
}
static char *Pose(Actor *actor, int which);
/* Unpacks the body of a model and moves its parts into place. */
char *model_unpack_weapon(int who, int unused, char *buffer, Pack *pack)
{
    Actor *actor;
    Node *node;
    Head *head;
    Block *to;
    Block *from;
    int *offset;
    int texture;
    int i;
    int size;
    actor = &g_fighter_models[who];
    model_set_weapon_color(who, 224.0f, 224.0f, SC_COLOR_MAX_F);
    actor->body = 0;
    actor->body_node = 0;
    (*(g_fighter_models + who)).weapon_draw_mode = 0;
    actor->weapon_part_count = 0;
    actor->blink = 0;
    actor->mood = 0;
    actor->sway_side = actor->sway_front = 0.0f;
    head = (Head *)buffer;
    size = lz_decompress(((char *)pack) + pack->ofs[0], buffer);
    buffer = buffer + size;
    g_fighter_models[who].skin = (((unsigned char *)g_model_lights) + (who * 0x90)) + 0x90;
    actor->body = head;
    node = head->node;
    g_fighter_models[who].body_node = node;
    g_fighter_models[who].weapon_part_count = head->count;
    actor->weapon_part_mask = -1;
    head->mtx += (int)head;
    for (i = 0; i < head->count; i++, node++) {
        node->data += (int)head;
        if (node->has_tex) {
            node->tex = (short *)(((char *)node->tex) + ((int)head));
            if ((texture = *node->tex) != 0)
                head->tex_id = texture;
        }
    }
    if (head->tex_id) {
        float softness = 0.09f;
        switch (head->tex_id) {
        case WEAPON_FLEX_1:
            model_setup_weapon_flex(who, 29.0f, softness, -1.0f, 0.08f, 0.08f);
            break;
        case WEAPON_FLEX_2:
            model_setup_weapon_flex(who, 15.0f, 0.05f, softness, 0.15f, 0.0f);
            break;
        }
        node = head->node;
        to = actor->block;
        from = (Block *)node->data;
        for (i = 0; i < node->count; i++)
            *(to++) = *(from++);
    }
    {
        int *at;
        int *all;
        int *link;
        all = head->ofs;
        for (link = all, at = all; link < (head->ofs + 2); link++, at++) {
            if ((*link) <= 0)
                break;
            *at += (int)head;
        }
    }
    if (pack->count > 1)
        kmLoadTexture(&(*(g_fighter_weapon_textures + who)), ((char *)pack) + pack->ofs[1], 0, 0);
    return buffer;
}

/* Unpacks the head of a model. The face picture can come from a player's own card. */
char *model_unpack_body(int who, char *buffer, Pack *pack, int mode)
{
    Actor *actor = &g_fighter_models[who];
    Look *motion;
    Head *head;
    Node *node;
    char *image;
    int i;
    int low;
    int high;
    int *to;
    int *offset = pack->ofs;
    int size;
    if (mode != 2) {
        actor->look = 0;
        actor->flash_shade = 0;
        actor->flash_alpha = SC_COLOR_MAX;
        actor->head = 0;
        actor->head_node = 0;
        actor->body_part_count = 0;
        actor->body_draw_mode = 0;
        g_fighter_models[who].blend = 45;
        g_fighter_models[who].shine_size = -0.125f;
        g_fighter_models[who].shine_u = 0.0f;
        g_fighter_models[who].shine_v = 0.0f;
        actor->shine_color = -1;
        buffer = (char *)(((int)(buffer + SC_ALIGN_32)) & ~SC_ALIGN_32);
        head = (Head *)buffer;
        size = lz_decompress(((char *)pack) + (*offset), buffer);
        buffer = buffer + size;
        node = head->node;
        actor->head = head;
        actor->head_node = node;
        actor->body_part_count = head->count;
        actor->skin = (((unsigned char *)g_model_lights) + (who * 0x90)) + 0x90;
        actor->skin[131] = 0xff;
        actor->skin[130] = 0;
        motion = (Look *)(&actor->look);
        motion->most = 0x1800;
        motion->least = -0x1800;
        motion->lift = 0;
        motion->turn_rate = 0.25f;
        motion->tilt_rate = 0.25f;
        motion->tilt = 0.0f;
        motion->turn = 0.0f;
        math_mtx_set_scale(motion->mtx, 1.0f);
        actor->joints = actor->pose;
        actor->other_joints = &actor->pose[0x1a80];
        head->mtx += (int)head;
        for (i = 0; i < head->count; i++, node++) {
            node->data += (int)head;
            if (node->has_tex)
                *(int *)&node->tex += (int)head;
        }
    }
    {
        Head *face = actor->head;
        if (((face != 0) && (mode != 1)) && (pack->count > 1)) {
            image = ((char *)pack) + pack->ofs[1];
            if (*(short **)&g_system_skin_override[who]) {
                texture_replace_from_image(&g_fighter_body_textures[who], g_skin_override_face_jpeg,
                                           ((char *)pack) + (*offset));
                if (0) /* SHC regalloc barrier */
                    *image = 1;
            } else {
                if (face->tex_id & 0x1000000) {
                    to = (int *)(image + 0x1ff80);
                    high = actor->tint_u;
                    low = actor->tint_v;
                    high = high | (high << 16);
                    low = low | (low << 16);
                    for (i = 64; i > 0; i -= 4) {
                        to[0] = high;
                        to[1] = low;
                        to += 2;
                    }
                }
                kmLoadTexture(&g_fighter_body_textures[who], image, 0, 0);
            }
        }
    }
    return buffer;
}

char *model_unpack_shadow(int id, char *buffer, Pack *pack)
{
    Actor *actor = &g_fighter_models[id];
    Head *head;
    Node *node;
    int i, size;
    char *source;
    int *offset;

    actor->extra = 0;
    actor->extra_node = 0;
    actor->shadow_part_count = 0;
    pack = (Pack *)((char *)pack + pack->ofs[0]);
    size = lz_decompress((char *)pack, buffer);
    head = (Head *)buffer;
    actor->extra = (Head *)buffer;
    node = head->node;
    actor->extra_node = node;
    actor->shadow_part_count = head->count;
    head->mtx += (int)head;
    for (i = 0; i < head->count; i++, node++)
        node->data += (int)head;
    if (0)
        head->count = pack->count; /* SHC regalloc barrier */
    return buffer + size;
}

typedef struct {
    int unk_00[3];
    char *end;
    Tex *tex;
    int unk_14;
    char *mtx;
    short count;
    short kind;
    Node node[1];
} Set;

char *model_unpack_shape(Set **out, char *buffer, Pack *pack, Tex *texture)
{
    Set *set;
    Node *node;
    char *end;
    int i, size;

    *out = 0;
    set = (Set *)buffer;
    size = lz_decompress((char *)pack + pack->ofs[0], buffer);
    if (set->kind == 0x606) {
        node = set->node;
        for (i = 0; i < set->count; i++, node++) {
            node->data += (int)set;
            if (node->strips)
                node->strips += (int)set;
        }
    } else if (set->kind == 0x414) {
        node = set->node;
        set->mtx += (int)set;
        for (i = 0; i < set->count; i++, node++) {
            node->data += (int)set;
            if (node->has_tex)
                node->tex = (short *)((char *)node->tex + (int)set);
        }
    }
    buffer += size;
    set->tex = texture;
    set->end = buffer;
    end = set->end + set->count * 64;
    *out = set;
    for (i = 1; i < pack->count; i++, texture++)
        kmLoadTexture(texture, (char *)pack + *(int *)((char *)pack + (i + 1) * 4), 0, 0);
    return end;
}

void model_set_weapon_part_mask(int id, int mask)
{
    mask <<= 1;
    g_fighter_models[id].weapon_part_mask = mask |= 1;
}

void model_set_weapon_flex_enabled(int id, int enabled)
{
    g_fighter_models[id].weapon_flex = enabled;
}

void model_set_weapon_color(int id, float red, float green, float blue)
{
    Actor *actor = &g_fighter_models[id];
    int extra_red, extra_green, extra_blue;

    extra_red = extra_green = extra_blue = 0;

    red *= 2.0f;
    if (red > SC_COLOR_MAX_F) {
        extra_red = (int)(red - SC_COLOR_MAX_F);
        extra_red /= 4;
        red = SC_COLOR_MAX_F;
    }
    green *= 2.0f;
    if (green > SC_COLOR_MAX_F) {
        extra_green = (int)(green - SC_COLOR_MAX_F);
        extra_green /= 4;
        green = SC_COLOR_MAX_F;
    }
    blue *= 2.0f;
    if (blue > SC_COLOR_MAX_F) {
        extra_blue = (int)(blue - SC_COLOR_MAX_F);
        extra_blue /= 4;
        blue = SC_COLOR_MAX_F;
    }
    actor->weapon_red = (int)red;
    actor->weapon_green = (int)green;
    actor->weapon_blue = (int)blue;
    actor->weapon_extra_red = extra_red;
    actor->weapon_extra_green = extra_green;
    actor->weapon_extra_blue = extra_blue;
}

void model_setup_weapon_flex(int id, float speed, float param7, float param9, float param12,
                             float param15)
{
    int *flex = &g_fighter_models[id].weapon_flex;

    memset(flex, 0, 0xe04);
    flex[0] = 1;
    flex[1] = speed * SC_ANGLE_UNITS / 60.0f;
    ((float *)flex)[7] = param7;
    ((float *)flex)[8] = 0.025f;
    ((float *)flex)[9] = param9;
    ((float *)flex)[12] = param12;
    ((float *)flex)[15] = param15;
}

void model_set_look_limits(int id, int unused1, int unused2, short x, short y, short z, float scale)
{
    Actor *actor = &g_fighter_models[id];
    Look *look = (Look *)&actor->look;

    look->most = x;
    look->least = y;
    look->lift = z;
    look->turn_rate = scale;
    look->tilt_rate = 0.25f;
    math_mtx_set_scale(look->mtx, 1.0f);
}

static char *Pose(Actor *actor, int which)
{
    return (char *)actor + 0x10dc + which * 0x1a80;
}

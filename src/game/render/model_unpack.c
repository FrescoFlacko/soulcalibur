/* @unit 8c0421c0-8c042a00 -round=zero -speed */
typedef struct { int word[4]; } Block;
typedef struct { char *strips; char *data; short *tex; unsigned short count; short unk_0E; int unk_10; short unk_14; short has_tex; char pad_18[8]; } Node;
typedef struct { int unk_00[2]; int ofs[2]; int tex_id; int unk_14; char *mtx; unsigned short count; unsigned short kind; Node node[1]; } Head;
typedef struct { int count; int ofs[1]; } Pack;
typedef struct { char b[64]; } Tex;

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
    char pad_032C[0x10dc-0x32c]; char pose[0x45d8-0x10dc];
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
typedef struct {int on;} Slot; typedef struct {int slot[2];} Slots; typedef struct {short a,b;} Two;
extern void *memset(void *p, int c, unsigned int n);

extern void model_set_weapon_color(int, float, float, float);
extern void model_setup_weapon_flex(int, float, float, float, float, float);

static void Move(int *ofs, Head *head)
{
    int i;
    for (i = 0; ofs + i < head->ofs + 2 && ofs[i] > 0; i++) ofs[i] += (int)head;
}
static void Move2(int *ofs, Head *head)
{
    int *p;
    for (p = ofs; p < head->ofs + 2 && *p > 0; p++) *ofs++ += (int)head;
}
static void Move3(int *ofs, Head *head)
{
    int *p, *q;
    for (p = ofs, q = ofs; p < head->ofs + 2 && *p > 0; p++) *q++ += (int)head;
}
static char *Pose(Actor *actor, int which);
/* Unpacks the body of a model and moves its parts into place. */
char *model_unpack_weapon(int who, int unused, char *buffer, Pack *pack) {
    Actor *actor;
    Node *node;
    Head *head;
    Block *to;
    Block *from;
    int *ofs;
    int tex;
    int i;
    int size;
    actor = &g_fighter_models[who];
    model_set_weapon_color(who, 224.0f, 224.0f, 255.0f);
    actor->body = 0;
    actor->body_node = 0;
    (*(g_fighter_models + who)).weapon_draw_mode = 0;
    actor->weapon_part_count = 0;
    actor->blink = 0;
    actor->mood = 0;
    actor->sway_side = actor->sway_front = 0.0f;
    head = (Head *) buffer;
    size = lz_decompress(((char *) pack) + pack->ofs[0], buffer);
    buffer = buffer + size;
    g_fighter_models[who].skin = (((unsigned char *) g_model_lights) + (who * 0x90)) + 0x90;
    actor->body = head;
    node = head->node;
    g_fighter_models[who].body_node = node;
    g_fighter_models[who].weapon_part_count = head->count;
    actor->weapon_part_mask = -1;
    head->mtx += (int) head;
    for (i = 0; i < head->count; i++, node++) {
        node->data += (int) head;
        if (node->has_tex) {
            node->tex = (short *) (((char *) node->tex) + ((int) head));
            if ((tex = *node->tex) != 0) head->tex_id = tex;
        }
    }
    if (head->tex_id) {
        float b = 0.09f;
        switch (head->tex_id) {
            case 0x200:
                model_setup_weapon_flex(who, 29.0f, b, -1.0f, 0.08f, 0.08f);
                break;
            case 0x300:
                model_setup_weapon_flex(who, 15.0f, 0.05f, b, 0.15f, 0.0f);
                break;
        }
        node = head->node;
        to = actor->block;
        from = (Block *) node->data;
        for (i = 0; i < node->count; i++)
            *(to++) = *(from++);
    }
    {
        int *at;
        int *all;
        int *p;
        all = head->ofs;
        for (p = all, at = all; p < (head->ofs + 2); p++, at++) {
            if ((*p) <= 0)
                break;
            *at += (int) head;
        }
    }
    if (pack->count > 1)
        kmLoadTexture(&(*(g_fighter_weapon_textures + who)), ((char *) pack) + pack->ofs[1], 0, 0);
    return buffer;
}

/* Unpacks the head of a model. The face picture can come from a player's own card. */
char *model_unpack_body(int who, char *buffer, Pack *pack, int mode) {
    Actor *actor = &g_fighter_models[who];
    Look *motion;
    Head *head;
    Node *node;
    char *image;
    int i;
    int low;
    int high;
    int *to;
    int *ofs = pack->ofs;
    int size;
    if (mode != 2) {
        actor->look = 0;
        actor->flash_shade = 0;
        actor->flash_alpha = 0xff;
        actor->head = 0;
        actor->head_node = 0;
        actor->body_part_count = 0;
        actor->body_draw_mode = 0;
        g_fighter_models[who].blend = 45;
        g_fighter_models[who].shine_size = -0.125f;
        g_fighter_models[who].shine_u = 0.0f;
        g_fighter_models[who].shine_v = 0.0f;
        actor->shine_color = -1;
        buffer = (char *) (((int) (buffer + 31)) & (-32));
        head = (Head *) buffer;
        size = lz_decompress(((char *) pack) + (*ofs), buffer);
        buffer = buffer + size;
        node = head->node;
        actor->head = head;
        actor->head_node = node;
        actor->body_part_count = head->count;
        actor->skin = (((unsigned char *) g_model_lights) + (who * 0x90)) + 0x90;
        actor->skin[131] = 0xff;
        actor->skin[130] = 0;
        motion = (Look *) (&actor->look);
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
        head->mtx += (int) head;
        for (i = 0; i < head->count; i++, node++) {
            node->data += (int) head;
            if (node->has_tex)
                *(int *)&node->tex += (int) head;
        }
    }
    {
        Head *face = actor->head;
        if (((face != 0) && (mode != 1)) && (pack->count > 1)) {
            image = ((char *) pack) + pack->ofs[1];
            if (*(short **)&g_system_skin_override[who]) {
                texture_replace_from_image(&g_fighter_body_textures[who], g_skin_override_face_jpeg, ((char *) pack) + (*ofs));
                if (0) /* SHC regalloc barrier */
                    *image = 1;
            }
            else
            {
                if (face->tex_id & 0x1000000) {
                    to = (int *) (image + 0x1ff80);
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

char *model_unpack_shadow(int id, char *buf, Pack *pack)
{
    Actor *a = &g_fighter_models[id];
    Head *head;
    Node *node;
    int i, size;
    char *src;
    int *ofs;

    a->extra = 0;
    a->extra_node = 0;
    a->shadow_part_count = 0;
    pack = (Pack *)((char *)pack + pack->ofs[0]);
    size = lz_decompress((char *)pack, buf);
    head = (Head *)buf;
    a->extra = (Head *)buf;
    node = head->node;
    a->extra_node = node;
    a->shadow_part_count = head->count;
    head->mtx += (int)head;
    for (i = 0; i < head->count; i++, node++)
        node->data += (int)head;
    if (0) head->count = pack->count; /* SHC regalloc barrier */
    return buf + size;
}

typedef struct { int unk_00[3]; char *end; Tex *tex; int unk_14; char *mtx; short count; short kind; Node node[1]; } Set;

char *model_unpack_shape(Set **out, char *buf, Pack *pack, Tex *tex)
{
    Set *set;
    Node *node;
    char *end;
    int i, size;

    *out = 0;
    set = (Set *)buf;
    size = lz_decompress((char *)pack + pack->ofs[0], buf);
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
    buf += size;
    set->tex = tex;
    set->end = buf;
    end = set->end + set->count * 64;
    *out = set;
    for (i = 1; i < pack->count; i++, tex++)
        kmLoadTexture(tex, (char *)pack + *(int *)((char *)pack + (i + 1) * 4), 0, 0);
    return end;
}

void model_set_weapon_part_mask(int id, int n)
{
    n <<= 1;
    g_fighter_models[id].weapon_part_mask = n |= 1;
}

void model_set_weapon_flex_enabled(int id, int n)
{
    g_fighter_models[id].weapon_flex = n;
}

void model_set_weapon_color(int id, float r, float g, float b)
{
    Actor *a = &g_fighter_models[id];
    int hr, hg, hb;

    hr = hg = hb = 0;

    r *= 2.0f;
    if (r > 255.0f) {
        hr = (int)(r - 255.0f);
        hr /= 4;
        r = 255.0f;
    }
    g *= 2.0f;
    if (g > 255.0f) {
        hg = (int)(g - 255.0f);
        hg /= 4;
        g = 255.0f;
    }
    b *= 2.0f;
    if (b > 255.0f) {
        hb = (int)(b - 255.0f);
        hb /= 4;
        b = 255.0f;
    }
    a->weapon_red = (int)r;
    a->weapon_green = (int)g;
    a->weapon_blue = (int)b;
    a->weapon_extra_red = hr;
    a->weapon_extra_green = hg;
    a->weapon_extra_blue = hb;
}

void model_setup_weapon_flex(int id, float a, float b, float c, float d, float e)
{
    int *p = &g_fighter_models[id].weapon_flex;

    memset(p, 0, 0xe04);
    p[0] = 1;
    p[1] = a * 65536.0f / 60.0f;
    ((float *)p)[7] = b;
    ((float *)p)[8] = 0.025f;
    ((float *)p)[9] = c;
    ((float *)p)[12] = d;
    ((float *)p)[15] = e;
}

void model_set_look_limits(int id, int unused1, int unused2, short x, short y, short z, float scale)
{
    Actor *a = &g_fighter_models[id];
    Look *m = (Look *)&a->look;

    m->most = x;
    m->least = y;
    m->lift = z;
    m->turn_rate = scale;
    m->tilt_rate = 0.25f;
    math_mtx_set_scale(m->mtx, 1.0f);
}

static char *Pose(Actor *actor, int which)
{
    return (char *)actor + 0x10dc + which * 0x1a80;
}

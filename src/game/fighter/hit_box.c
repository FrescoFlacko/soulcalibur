/* @unit 8c04b2c0-8c04c9e0 @fill NOP:00 -round=zero -speed */
/* Cloth set-up, despite the file name: reads a model's link texts and builds its cloth links, attachments and body colliders.
   The shapes that decide hits are in combat/collision_shapes.c. */
#include <private.h>
#include "game/sc_gameplay_defs.h"
#include <machine.h>
/* The "if (0)" and "if (77) ; else" lines are matching aids: they emit no code.
 * The pushing functions are declared as plain ints because SHC then loads each address where it is used. */
typedef struct {
    float x, y, z, w;
} Point;
typedef struct {
    int unk_00;
    Point *points;
    int unk_08;
    unsigned short count;
    short unk_0E;
    int unk_10[4];
} Part;
typedef struct {
    int unk_00[7];
    unsigned short count;
} Names;
typedef struct {
    Names *hit_names, *hurt_names;
    int unk_08;
    void *hits, *hurts;
} Model;
typedef struct {
    float xx, xy, xz, w0, yx, yy, yz, w1, zx, zy, zz, w2, x, y, z, w;
} Matrix;
typedef struct {
    char unk_0000[732];
    float angle[5708]; /* 0x02DC */
    int side; /* 0x5C0C */
    char unk_5C10[32];
    int character; /* 0x5C30 */
    char unk_5C34[244];
    int style; /* 0x5D28 */
    char unk_5D2C[112];
    Model *model; /* 0x5D9C */
    int unk_5DA0[3];
    Matrix *pose_matrices; /* 0x5DAC */
} Actor;
/* A bone that hangs from another one */
typedef struct {
    short unk_00, bone, parent, angle;
    float x, y, z;
} Hang;
typedef struct {
    float size, right, left, top, bottom, front, back;
    int unk_1C[26];
} Box;
typedef struct {
    int *push;
    short shape, part;
    float depth, width;
} Limb;
typedef struct {
    Box *at[2][18];
} Boxes;
/* A shape that can hit: "id" holds a shape and a depth first, then the limb made from them */
typedef struct {
    unsigned short kind;
    short unk_02;
    int unk_04[9];
    struct {
        int v[4];
    } id;
    struct {
        float v[4];
    } width;
} Shape;
typedef struct {
    int count;
    Shape *shapes[1];
} Shapes;
typedef struct {
    Shapes *shapes[2][2];
    int unk_10;
    Box *box[2][18];
    int unk_A4[9];
    short count[2][2];
} Hits;
extern Hits g_cloth_state;
extern Boxes g_cloth_collider_table;
extern float g_character_size_table[][3];
extern float g_borrowed_style_size_table[][2];
extern void math_mtx_rot_y(Matrix *, float), math_mtx_mul(Matrix *, Matrix *, Matrix *),
    math_mtx_scale_axes(Matrix *, float);
Limb *cloth_build_body_links(), *cloth_build_weapon_links();
extern void *fighter_alloc_style_work(Actor *, Limb *);
void cloth_set_collider_shape(Limb *, int);
Box *cloth_measure_bone_box(Actor *, Limb *, Box *);
extern int cloth_push_out_sphere, cloth_push_out_neg_y, cloth_push_out_pos_y, cloth_push_out_neg_z,
    cloth_push_out_pos_z, cloth_push_out_capsule_x, cloth_push_out_capsule_z;

typedef struct {
    short x, y, z;
} Turn;
typedef struct {
    float x, y, z;
} Place;
extern Place g_attachment_offsets[];
extern Turn g_attachment_turns[];
extern signed char g_attachment_size_columns[];
extern void math_mtx_rot_zyx_bams(Matrix *, int, int, int);

/* Hangs a bone from its parent, in one of the fixed ways. */
void cloth_place_fixed_attachment(Actor *actor, Hang *hang)
{
    Matrix *parent = &actor->pose_matrices[hang->parent];
    Matrix *bone = &actor->pose_matrices[hang->bone];
    int way = hang->angle;
    float size = g_character_size_table[actor->character][g_attachment_size_columns[way]];
    Turn *turn = &g_attachment_turns[way];
    Place *place;
    math_mtx_rot_zyx_bams(bone, turn->x, turn->y, turn->z);
    place = &g_attachment_offsets[way];
    bone->x = place->x * size;
    bone->y = place->y * size;
    bone->z = place->z * size;
    math_mtx_mul(bone, parent, bone);
    if (actor->character == SC_CHAR_EDGE_MASTER || actor->character == SC_CHAR_INFERNO)
        size = g_borrowed_style_size_table[actor->style][actor->character == SC_CHAR_INFERNO];
    else
        size = g_character_size_table[actor->character][2];
    if (size != 1.0f)
        math_mtx_scale_axes(bone, size);
}

/* Hangs a bone from its parent, in the size of the character. */
void cloth_place_scaled_attachment(Actor *actor, Hang *hang)
{
    Matrix *parent = &actor->pose_matrices[hang->parent];
    Matrix *bone = &actor->pose_matrices[hang->bone];
    float size = g_character_size_table[actor->character][0];
    math_mtx_rot_y(bone, actor->angle[hang->angle]);
    bone->x = hang->x * size;
    bone->y = hang->y * size;
    bone->z = hang->z * size;
    math_mtx_mul(bone, parent, bone);
    if (actor->character == SC_CHAR_EDGE_MASTER || actor->character == SC_CHAR_INFERNO)
        size = g_borrowed_style_size_table[actor->style][actor->character == SC_CHAR_INFERNO];
    else
        size = g_character_size_table[actor->character][2];
    if (size != 1.0f)
        math_mtx_scale_axes(bone, size);
}

#define COLLIDERS 18
#define LINK_BONES 4

/* Makes the limbs of the shapes that hit. */
Limb *cloth_setup_body_links(Actor *actor, Limb *given)
{
    Limb *limb;
    Shape **from;
    int i;
    Box **box;
    Shape *shape;
    Shapes *shapes;
    int left;
    int k;
    box = g_cloth_state.box[actor->side];
    k = COLLIDERS;
    do {
        *box++ = 0;
        *box++ = 0;
        *box++ = 0;
        k -= 3;
    } while (k > 0);
    if (77)
        ;
    else
        given = 0; /* SHC regalloc barrier */
    g_cloth_state.count[actor->side][0] = 0;
    if (given) {
        shapes = (Shapes *)given;
        given = cloth_build_body_links(actor, given);
        if (given) {
            from = shapes->shapes;
            left = shapes->count;
            limb = given;
            g_cloth_state.shapes[actor->side][0] = shapes;
            if (77)
                ;
            else
                from = 0; /* SHC regalloc barrier */
            while (left-- > 0) {
                shape = *from++;
                switch (shape->kind) {
                case 0:
                case 4:
                case 3:
                    for (i = 0; i < LINK_BONES; i++) {
                        if ((short)shape->id.v[i] >= 0) {
                            int kind = (short)shape->id.v[i], depth = (short)(shape->id.v[i] >> 16);
                            limb->width = ((float *)&shape->width)[i];
                            cloth_set_collider_shape(limb, kind);
                            if (limb->push) {
                                shape->id.v[i] = (int)limb;
                                limb->depth = depth / SC_MILLI;
                                limb =
                                    (Limb *)cloth_measure_bone_box(actor, limb, (Box *)(limb + 1));
                            } else
                                shape->id.v[i] = 0;
                        } else
                            shape->id.v[i] = 0;
                    }
                    if (77)
                        ;
                    else
                        from = from; /* SHC regalloc barrier */
                }
            }
            given = limb;
            goto done;
        }
    }
    given = (Limb *)shapes;
    g_cloth_state.shapes[actor->side][0] = 0;
done:
    return given;
}

/* Makes the limbs of the shapes that can be hit. */
void *cloth_setup_weapon_links(Actor *actor, Limb *given)
{
    Shapes *shapes;
    Shape *shape;
    Shape **from;
    int i;
    Limb *limb;
    int left;
    g_cloth_state.count[actor->side][1] = 0;
    shapes = (Shapes *)given;
    given = cloth_build_weapon_links(actor);
    if (given) {
        from = shapes->shapes;
        left = shapes->count;
        limb = given;
        g_cloth_state.shapes[actor->side][1] = shapes;
        while (left-- > 0) {
            shape = *from++;
            switch (shape->kind) {
            case 0:
                for (i = 0; i < LINK_BONES; i++) {
                    if ((short)shape->id.v[i] >= 0) {
                        int kind = (short)shape->id.v[i], depth = (short)(shape->id.v[i] >> 16);
                        cloth_set_collider_shape(limb, kind);
                        if (limb->push) {
                            shape->id.v[i] = (int)limb;
                            limb->depth = depth / SC_MILLI;
                            limb->width = ((float *)&shape->width)[i];
                            limb = (Limb *)cloth_measure_bone_box(actor, limb, (Box *)(limb + 1));
                        } else
                            shape->id.v[i] = 0;
                    } else
                        shape->id.v[i] = 0;
                }
                if (0)
                    limb = 0; /* SHC regalloc barrier */
            }
        }
        given = limb;
    } else {
        given = (Limb *)shapes;
        g_cloth_state.shapes[actor->side][1] = 0;
    }
    {
        void *work = fighter_alloc_style_work(actor, given);
        return work;
    }
}

/* Sets the body part a hit shape belongs to and the function that pushes points out of it. */
void cloth_set_collider_shape(Limb *limb, int shape)
{
    limb->shape = shape;
    limb->depth = 0.0f;
    switch (shape) {
    case 0:
        limb->part = 3;
        limb->push = &cloth_push_out_neg_y;
        break;
    case 1:
        limb->part = 15;
        limb->push = &cloth_push_out_capsule_x;
        break;
    case 2:
        limb->part = 18;
        limb->push = &cloth_push_out_capsule_x;
        break;
    case 3:
        limb->part = 14;
        limb->push = &cloth_push_out_capsule_x;
        break;
    case 4:
        limb->part = 17;
        limb->push = &cloth_push_out_capsule_x;
        break;
    case 5:
        limb->part = 6;
        limb->push = &cloth_push_out_capsule_x;
        break;
    case 6:
        limb->part = 10;
        limb->push = &cloth_push_out_capsule_x;
        break;
    case 7:
        limb->part = 10;
        limb->push = &cloth_push_out_capsule_x;
        break;
    case 8:
        limb->part = 11;
        limb->push = &cloth_push_out_capsule_x;
        break;
    case 9:
        limb->part = 4;
        limb->push = &cloth_push_out_capsule_z;
        break;
    case 10:
        limb->part = 13;
        limb->push = &cloth_push_out_neg_y;
        break;
    case 11:
        limb->part = 3;
        limb->push = &cloth_push_out_capsule_x;
        break;
    case 12:
        limb->part = 13;
        limb->push = &cloth_push_out_pos_y;
        break;
    case 13:
        limb->part = 13;
        limb->push = &cloth_push_out_capsule_x;
        break;
    case 14:
        limb->part = 2;
        limb->push = &cloth_push_out_capsule_x;
        break;
    case 15:
        limb->part = 13;
        limb->push = &cloth_push_out_sphere;
        break;
    case 16:
        limb->part = 14;
        limb->push = &cloth_push_out_neg_z;
        break;
    case 17:
        limb->part = 3;
        limb->push = &cloth_push_out_pos_y;
        break;
    case 18:
        limb->part = 17;
        limb->push = &cloth_push_out_pos_z;
        break;
    case 19:
        limb->part = 2;
        limb->push = &cloth_push_out_neg_y;
        break;
    case 20:
        limb->part = 14;
        limb->push = &cloth_push_out_neg_y;
        break;
    case 21:
        limb->part = 17;
        limb->push = &cloth_push_out_neg_y;
        break;
    case 22:
        limb->part = 14;
        limb->push = &cloth_push_out_pos_z;
        break;
    case 23:
        limb->part = 17;
        limb->push = &cloth_push_out_neg_z;
        break;
    case 24:
        limb->part = 14;
        limb->push = &cloth_push_out_pos_y;
        break;
    case 25:
        limb->part = 17;
        limb->push = &cloth_push_out_pos_y;
        break;
    default:
        limb->part = 2;
        limb->push = 0;
        break;
    }
}

/* Bones the colliders hang from, and the ways a bone's box is measured. */
#define NODE_BOX_ACROSS 4
#define BOX_INSET 8.0f
#define BOX_WIDTH_MARGIN 0.1f
#define BOX_LONG_SIDE 7.0f

/* Measures the box around a body part, once for each side. */
Box *cloth_measure_bone_box(Actor *actor, Limb *limb, Box *next)
{
    int part = limb->part;
    if (!g_cloth_collider_table.at[actor->side][part - 2]) {
        Part *from;
        Point *at;
        int count;
        Box *box = next;
        float right, left, top, bottom, front, back;
        g_cloth_collider_table.at[actor->side][part - 2] = box;
        from = &((Part *)actor->model->hits)[part - 2];
        at = from->points;
        count = from->count - 1;
        right = left = at->x;
        top = bottom = at->y;
        front = back = at->z;
        while (at++, count-- > 0) {
            if (0)
                top++; /* SHC regalloc barrier */
            if (0)
                back = front; /* SHC regalloc barrier */
            if (at->x > right)
                right = at->x;
            else if (at->x < left)
                left = at->x;
            if (0)
                bottom++; /* SHC regalloc barrier */
            if (0)
                back = left; /* SHC regalloc barrier */
            if (at->y > top)
                top = at->y;
            else if (at->y < bottom)
                bottom = at->y;
            if (at->z > front)
                front = at->z;
            else if (at->z < back)
                back = at->z;
        }
        box->right = right - (right - left) / BOX_INSET + BOX_WIDTH_MARGIN;
        box->top = top - (top - bottom) / BOX_INSET;
        box->front = front - (front - back) / BOX_INSET;
        box->left = (right - left) / BOX_INSET + left - BOX_WIDTH_MARGIN;
        box->bottom = (top - bottom) / BOX_INSET + bottom;
        box->back = back + (front - back) / BOX_INSET;
        if (part != NODE_BOX_ACROSS)
            box->size = BOX_LONG_SIDE * ((top - bottom + (front - back)) / 4.0f) / BOX_INSET;
        else
            box->size = (right - left + top - bottom) / 4.0f * BOX_LONG_SIDE / BOX_INSET;
        next = box + 1;
        if (0)
            box->size = 0; /* SHC regalloc barrier */
    }
    return next;
}

/* Gives the largest x of a part's points, at least 0. */
float cloth_get_part_length(Part *part)
{
    Point *at = part->points;
    int count = part->count;
    float most = 0.0f;
    while (count-- > 0) {
        if (at->x > most)
            most = at->x;
        at++;
    }
    return most;
}

typedef struct {
    signed char v[4];
} Four;
/* What the text of a shape says */
typedef struct {
    struct {
        signed char v[4];
    } bone;
    short from[4], to[4]; /* 0x04 */
    signed char id, group, number, plain, kind, own; /* 0x14 */
    short size, power, speed, link, turn, fifth, solid; /* 0x1A */
} Spec;
/* A shape as the game uses it */
typedef struct Made {
    unsigned short kind;
    short id, group, plain;
    float size, power, speed, reach, turn; /* 0x08 */
    short number, own; /* 0x1C */
    struct Made *link; /* 0x20 */
    float unk_24;
    struct {
        int v[4];
    } bone;
    float to[4]; /* 0x38 */
    int unk_48[5];
    Matrix place; /* 0x5C */
} Made;
typedef struct {
    int unk_00[2];
    char *text;
    int unk_0C;
    short turn_x, turn_y, turn_z, skip, x, y, z, after;
} Item;
typedef struct {
    char unk_0000[23600];
    int character;
    int unk_5C34;
    int costume;
    char unk_5C3C[10912];
} Fighter;
extern Fighter g_fighters[2];
extern void memory_clear_words(void *, int);
float cloth_get_part_length(Part *);
#define NUMBER(n)                                 \
    for (n = 0; c = *text, c >= '0' && c <= '9';) \
    n = n * 10 + *text - '0', text++
#define VALUE(n)                               \
    for (n = 0; *text >= '0' && *text <= '9';) \
    n = n * 10 + *text - '0', text++

/* The first 32 entries of a body are its bones, no links. */
#define BODY_BONES 32
#define BODY_LINK_SHIFT 12
#define WEAPON_LINK_BASE 96

/* Values a text can leave out. */
#define DEFAULT_SPEED 256
#define DEFAULT_POWER 256
#define DEFAULT_SIZE 120

/* Kinds of link. */
#define LINK_KIND_K 3
#define LINK_KIND_P 4
#define LINK_KIND_M 5

/* Some costumes need a stronger or weaker pull. */
#define POWER_BONUS 10
#define POWER_BONUS_TAKI 20
#define POWER_LOSS_SOPHITIA 40
#define POWER_BONUS_XIANGHUA 5

/* Sizes of the parts of a link behind its header, and the scales of its numbers. */
#define LINK_REST_BYTES 148
#define LINK_BOX_BYTES 12
#define SIZE_SCALE 0.0001f
#define EIGHT_BIT_SCALE 0.00390625f /* 1/256 */
#define POSITION_SCALE 16000.0f
#define TO_SCALE 0.001f

/* Links marked `k`: fixed sizes, turns and depths in rows of three from 46 on. */
#define SOLID_SIZE 0.013f
#define FIRST_SOLID_LINK 46
#define SOLID_ROW 3
#define SOLID_TO (-33)
#define SOLID_NODE_4 0x1c0004
#define SOLID_NODE_3 0x1c0003
#define SOLID_NODE_13 0x6000d
#define SOLID_NODE_13_BACK 0x28000d
#define BACK_ROWS_FIRST 58
#define BACK_ROWS_LAST 75
#define SOLID_TURN 22
#define SOLID_TURN_BACK 44
#define NO_TURN (-2.0f)
#define DEGREES_PER_HALF_TURN 180
#define BAMS_HALF_TURN 32768

/* Reads the texts of the shapes of a model and makes the shapes. Gives the size of what it wrote. */
int cloth_parse_link_texts(Item *item, int *out, int count, int side, int base)
{
    int *list;
    int *start = out;
    int total;
    int at;
    Item *items = item;
    int k;
    int c;
    int number;
    int from;
    int shift;
    int *head;
    int who = g_fighters[side].character, dress = g_fighters[side].costume;
    int first;
    Spec *spec;
    Spec specs[62];
    int minus;
    Made *made[62];
    int i;
    Made *shape;
    char *text, *words;
    if (!item)
        return 0;
    if (base == 0) {
        first = BODY_BONES;
        if (count - BODY_BONES <= 0)
            return 0;
        from = first;
        item += from;
        shift = BODY_LINK_SHIFT;
    } else {
        from = first = 0;
        shift = 0;
    }
    /* First read the text of every item into a spec. */
    memory_clear_words(made, sizeof made);
    spec = specs;
    total = 0;
    i = from;
    while (i < count) {
        memory_clear_words(spec, sizeof *spec);
        spec->speed = DEFAULT_SPEED;
        spec->power = DEFAULT_POWER;
        spec->turn = -1;
        spec->link = -1;
        for (k = 0; k < LINK_BONES; k++)
            spec->bone.v[k] = -1;
        if (item->skip > 0) {
            if (base == 0) {
                spec->id = i + 2;
                spec->group = item->after + 2;
            } else {
                spec->id = i + base;
                if (item->after >= 0)
                    spec->group = item->after + base;
                else
                    spec->group = -1;
            }
            words = item->text;
            spec->kind = -1;
            number = -1;
            text = words + 2;
            while (*text == ' ' || *text == '\t')
                text++;
            switch (*text++) {
            case 0:
                break;
            case 'o':
                c = *text;
                if (c >= '0' && c <= '9')
                    NUMBER(spec->size);
                else
                    spec->size = DEFAULT_SIZE;
                number = 0;
                spec->kind = number;
                total++;
                break;
            case 'r':
                spec->kind = 2;
                spec->number = *text++ - '1';
                total++;
                if (77)
                    ;
                else
                    start++; /* SHC regalloc barrier */
                number = 0;
                break;
            case 'v':
                spec->kind = 1;
                spec->number = *text++ - '1';
                total++;
                number = 0;
                break;
            default:
                spec->id = -1;
                break;
            }
            if (number >= 0 && spec->kind >= 0)
                goto read;
        }
        spec->id = -1;
        goto next;
    read:
        while (*text) {
            switch (*text++) {
            case 'w':
                NUMBER(spec->power);
                break;
            case 'r':
                NUMBER(spec->speed);
                break;
            case 'h':
                NUMBER(number);
                for (k = 0; k < LINK_BONES; k++)
                    if (spec->bone.v[k] < 0) {
                        spec->bone.v[k] = number;
                        break;
                    }
                if (k >= LINK_BONES)
                    break;
                at = k << 1;
                minus = 0;
                if (*text != '_')
                    break;
                text++;
                k = 0;
                if (*text == '-') {
                    minus = 1;
                    text++;
                }
                for (; *text >= '0' && *text <= '9';)
                    k = k * 10 + *text - '0', text++;
                *(short *)((char *)spec->from + at) = !minus ? k : -k;
                if (*text != '_')
                    break;
                text++;
                k = 0;
                if (*text == '-') {
                    minus = 1;
                    text++;
                }
                for (; *text >= '0' && *text <= '9';)
                    k = k * 10 + *text - '0', text++;
                *(short *)((char *)spec->to + at) = !minus ? k : -k;
                break;
            case 'j':
                c = *text;
                if (c >= '0' && c <= '9')
                    spec->number = *text++ - '0';
                break;
            case 'y':
                spec->own = 1;
                break;
            case 'l':
                VALUE(number);
                spec->turn = number;
                break;
            case 'p':
                spec->kind = LINK_KIND_P;
                break;
            case 'b':
                spec->plain = 1;
                break;
            case 'f':
                VALUE(number);
                spec->link = number;
                break;
            case 'm':
                spec->fifth = 1;
                break;
            case 'k':
                spec->kind = LINK_KIND_K;
                spec->solid = 1;
                break;
            }
            if (0)
                ; /* SHC regalloc barrier */
        }
    next:
        i++;
        item++;
        spec++;
    }
    /* Then build the shapes behind a list of their addresses. */
    if (total <= 0)
        return 0;
    head = out;
    item = items + first;
    (char *)out += total * 4 + 4;
    if (0)
        item++; /* SHC regalloc barrier */
    list = (*head = total, head + 1);
    spec = specs;
    shape = (Made *)out;
    if (0)
        k = 0; /* SHC regalloc barrier */
    while (total-- > 0) {
        while (spec->id < 0)
            spec++, item++;
        *list++ = (int)shape;
        shape->id = spec->id;
        shape->group = spec->group;
        switch (shape->kind = spec->kind) {
        case LINK_KIND_P:
            switch (who) {
            case SC_CHAR_SEUNG_MINA:
                spec->power += POWER_BONUS;
                break;
            case SC_CHAR_TAKI:
                spec->power += POWER_BONUS_TAKI;
                break;
            case SC_CHAR_SOPHITIA:
                if (!dress)
                    spec->power += POWER_BONUS;
                else
                    spec->power -= POWER_LOSS_SOPHITIA;
                break;
            case SC_CHAR_IVY:
                spec->power += POWER_BONUS;
                break;
            case SC_CHAR_XIANGHUA:
                if (dress == 2)
                    spec->power += POWER_BONUS;
                else
                    spec->power += POWER_BONUS_XIANGHUA;
                break;
            }
        case LINK_KIND_K:
        case 0:
            made[shape->id - base - first - 2] = shape;
            if (spec->fifth)
                shape->kind = LINK_KIND_M;
            shape->plain = spec->plain == 0;
            memory_clear_words(&shape->size, LINK_REST_BYTES);
            shape->size = spec->size * SIZE_SCALE;
            shape->power = spec->power * EIGHT_BIT_SCALE;
            shape->speed = spec->speed * EIGHT_BIT_SCALE;
            shape->number = spec->number;
            shape->reach = cloth_get_part_length((Part *)item);
            shape->bone.v[0] = spec->bone.v[0] | spec->from[0] << 16;
            shape->bone.v[1] = spec->bone.v[1] | spec->from[1] << 16;
            shape->bone.v[2] = spec->bone.v[2] | spec->from[2] << 16;
            shape->bone.v[3] = spec->bone.v[3] | spec->from[3] << 16;
            if (spec->solid) {
                shape->size = SOLID_SIZE;
                for (k = 0; k < LINK_BONES; k++) {
                    if (*(signed char *)(k + (int)spec) < 0)
                        break;
                    if (((Four *)spec)->v[k] == 4) {
                        if ((shape->id - FIRST_SOLID_LINK) % SOLID_ROW == 2)
                            spec->to[k] = 0;
                        else
                            spec->to[k] = SOLID_TO;
                        shape->bone.v[k] = SOLID_NODE_4;
                    }
                    if (*(signed char *)(k + (int)spec) == 3) {
                        if ((shape->id - FIRST_SOLID_LINK) % SOLID_ROW == 2)
                            spec->to[k] = 0;
                        else
                            spec->to[k] = SOLID_TO;
                        shape->bone.v[k] = SOLID_NODE_3;
                    }
                    if (((signed char *)spec)[k] == 13) {
                        if (shape->id >= BACK_ROWS_FIRST && shape->id <= BACK_ROWS_LAST)
                            shape->bone.v[k] = SOLID_NODE_13_BACK;
                        else
                            shape->bone.v[k] = SOLID_NODE_13;
                    }
                }
                spec->own = 0;
                switch (shape->id) {
                case 55:
                case 76:
                    spec->own = 1;
                case 46:
                case 47:
                case 48:
                case 49:
                case 50:
                case 51:
                case 52:
                case 53:
                case 54:
                case 56:
                case 57:
                case 77:
                case 78:
                case 79:
                case 80:
                case 81:
                case 82:
                case 83:
                case 84:
                    spec->turn = SOLID_TURN;
                    break;
                case 58:
                case 73:
                    spec->own = 1;
                case 59:
                case 60:
                case 61:
                case 62:
                case 63:
                case 64:
                case 65:
                case 66:
                case 67:
                case 68:
                case 69:
                case 70:
                case 71:
                case 72:
                case 74:
                case 75:
                    spec->turn = SOLID_TURN_BACK;
                    break;
                default:
                    spec->turn = -1;
                    break;
                }
            }
            math_mtx_rot_zyx_bams(&shape->place, item->turn_x, item->turn_y, item->turn_z);
            shape->place.x = item->x / POSITION_SCALE;
            shape->place.y = item->y / POSITION_SCALE;
            shape->place.z = item->z / POSITION_SCALE;
            shape->own = spec->own;
            if (spec->turn < 0)
                shape->turn = NO_TURN;
            else {
                float sine;
                fsca(spec->turn * BAMS_HALF_TURN / DEGREES_PER_HALF_TURN, &sine, &shape->turn);
            }
            if (spec->link < 0)
                shape->link = 0;
            else if (made[spec->link + shift]) {
                shape->link = made[spec->link + shift];
                shape->unk_24 = 0.0f;
            } else
                shape->link = 0;
            shape->to[0] = spec->to[0] * TO_SCALE;
            shape->to[1] = spec->to[1] * TO_SCALE;
            if (77)
                ;
            else
                total = -1; /* SHC regalloc barrier */
            shape->to[2] = spec->to[2] * TO_SCALE;
            shape->to[3] = spec->to[3] * TO_SCALE;
            shape = (Made *)((char *)&shape->size + LINK_REST_BYTES);
            break;
        case 2:
            shape->plain = (shape->group - WEAPON_LINK_BASE) * 2 + (spec->number & 1);
            shape->size = item->x / POSITION_SCALE;
            shape->power = item->y / POSITION_SCALE;
            shape->speed = item->z / POSITION_SCALE;
            shape = (Made *)((char *)&shape->size + LINK_BOX_BYTES);
            break;
        case 1:
            shape->plain = spec->number;
            shape->group = shape->plain == 0 ? 3 : 13;
            shape = (Made *)&shape->size;
            break;
        }
        spec++, item++;
    }
    /* The size of the whole block, rounded up to four bytes. */
    k = (char *)shape - (char *)start;
    k = (k + 3) & ~3;
    return k;
}
/* Makes the shapes that hit from the model. */
Limb *cloth_build_body_links(Actor *actor, Limb *given)
{
    int size = cloth_parse_link_texts(actor->model->hits, (int *)given,
                                      actor->model->hit_names->count, actor->side, 0);
    if (size <= 0)
        return 0;
    return (Limb *)((char *)given + size);
}
/* Makes the shapes that can be hit from the model. */
Limb *cloth_build_weapon_links(Actor *actor, Limb *given)
{
    int size =
        cloth_parse_link_texts(actor->model->hurts, (int *)given, actor->model->hurt_names->count,
                               actor->side, WEAPON_LINK_BASE);
    if (size <= 0)
        return 0;
    return (Limb *)((char *)given + size);
}

/* @unit 8c0cbd60-8c0cc820 -round=zero -speed */
#include "game/opening_setup.h"

typedef struct {
    int unk_00;
    int unk_04;
    unsigned int format;
    char pad_0C[0x1C - 0x0C];
    unsigned int address;
    char pad_20[0x20];
} Texture;

typedef struct {
    unsigned int command;
    float x, y, z, u, v;
    unsigned int color;
    unsigned int unk_1C;
} Vertex;

typedef struct {
    int id;
    unsigned int key;
} SortItem;

extern unsigned int *g_vertex_buffer_desc;
extern Texture g_texture_table[];
extern char g_sprite_texture_width_error_msg[];
extern char g_sprite_texture_height_error_msg[];

void render_draw_sprite(Sprite *q)
{
    float tu[4];
    float tv[4];
    int pad[1];
    float su[4];
    float sv[4];
    int alpha;
    register float dw;
    register float y;
    Texture *tex;
    float *u3;
    register unsigned int rot;
    register float z;
    float x;
    int n;
    unsigned int *head;
    unsigned int b;
    float w;
    unsigned int *base;
    float *u1;
    unsigned int color;
    float y2;
    unsigned int r;
    register int vs;
    register float h;
    float *v0;
    unsigned int i;
    float *v3;
    register unsigned int cmd;
    Vertex *v;
    unsigned int *address;
    float *v1;
    int ub;
    float x2;
    int vb;
    float *u2;
    float *u0;
    register char a;
    register float bright;
    int us;
    unsigned int g;
    float *v2;
    unsigned int d0;
    unsigned int d3;
    unsigned int d4;
    unsigned int d19;
    unsigned int d20;
    unsigned int d21;
    register float d22;
    float d23;
    register float d24;
    unsigned int k0;
    unsigned int k1;
    unsigned int m0;
    unsigned int m1;
    unsigned int m2;
    unsigned int m3;
    float n0;
    float n1;
    unsigned int p0;
    unsigned int p1;
    unsigned int p2;
    unsigned int r0;

    x = q->x;
    y = q->y;
    z = q->z;
    if (0) { /* SHC regalloc barrier */
        d0 = q->rotation;
        q->rotation = d0;
    }
    if (0) { /* SHC regalloc barrier */
        k1 = q->rotation;
        q->rotation = k1;
    }
    w = q->w;
    h = q->h;
    n = q->tex;
    if (0) { /* SHC regalloc barrier */
        k0 = q->rotation;
        q->rotation = k0;
    }
    us = q->u;
    vs = q->v;
    rot = q->rotation;
    a = q->alpha;
    bright = q->brightness;
    tex = &g_texture_table[n];
    switch (us) {
    case 32:
        ub = 16;
        break;
    case 64:
        ub = 24;
        break;
    case 128:
        ub = 32;
        break;
    case 256:
        ub = 40;
        break;
    case 512:
        ub = 48;
        break;
    default:
        debug_print_stub(g_sprite_texture_width_error_msg);
        ub = 24;
        break;
    }
    if (0) { /* SHC regalloc barrier */
        d3 = tex->format;
        tex->format = d3;
    }
    if (0) { /* SHC regalloc barrier */
        d4 = tex->format;
        tex->format = d4;
    }
    switch (vs) {
    case 32:
        vb = 2;
        break;
    case 64:
        vb = 3;
        break;
    case 128:
        vb = 4;
        break;
    case 256:
        vb = 5;
        break;
    case 512:
        vb = 6;
        break;
    default:
        if (0) ; /* SHC regalloc barrier */
        debug_print_stub(g_sprite_texture_height_error_msg);
        vb = 3;
        break;
    }
    if (0) { /* SHC regalloc barrier */
        p0 = tex->format;
        tex->format = p0;
    }
    if (0) { /* SHC regalloc barrier */
        p1 = tex->format;
        tex->format = p1;
    }
    if (0) { /* SHC regalloc barrier */
        p2 = tex->format;
        tex->format = p2;
    }
    if (0) { /* SHC regalloc barrier */
    } else {
    }
    if ((base = g_vertex_buffer_desc, (alpha = (unsigned char)a) == 255)) {
        if (0) {
            m0 = tex->format;
            tex->format = m0;
            m1 = tex->format;
            tex->format = m1;
            m2 = tex->format;
            tex->format = m2;
            m3 = tex->format;
            tex->format = m3;
            n0 = *(float *)&tex->format;
            *(float *)&tex->format = n0;
            n1 = *(float *)&tex->format;
            *(float *)&tex->format = n1;
            dw = *(float *)&tex->format;
            *(float *)&tex->format = dw;
            alpha += (int)base + (ub | vb);
        } else {
            address = base;
            if (0) {
                return;
            } else {
                *(unsigned int *)0xFF000038 = *(unsigned int *)0xFF00003C = *address >> 24;
                head = (unsigned int *)((*address & 0x3FFFFFF) | 0xE0000000);
                head[0] = 0x8080000A;
                head[1] = 0x88000000;
                head[2] = ub | vb | 0x20B1A0C0;
                head[3] = (tex->address >> 3 & 0x1FFFFF) | tex->format;
                if (0) /* SHC regalloc barrier */
                    alpha += *address;
            }
        }
    } else {
        address = base + 2;
        *(unsigned int *)0xFF000038 = *(unsigned int *)0xFF00003C = *address >> 24;
        head = (unsigned int *)((*address & 0x3FFFFFF) | 0xE0000000);
        head[0] = 0x8280000A;
        head[1] = 0x88000000;
        head[2] = ub | vb | 0x94B1A0C0;
        head[3] = (tex->address >> 3 & 0x1FFFFF) | tex->format;
    }
    prefetch(head);
    v = (Vertex *)(head + 8);
    if (0) { /* SHC regalloc barrier */
        d19 = *address;
        *address = d19;
    }
    if (0) { /* SHC regalloc barrier */
        d20 = *address;
        *address = d20;
    }
    u0 = &tu[0];
    if (0) /* SHC regalloc barrier */
        *(unsigned int *)tv = *address;
    if (0) { /* SHC regalloc barrier */
        d21 = *address;
        *address = d21;
    }
    *u0 = 0.0f;
    if (0) { /* SHC regalloc barrier */
        d22 = *(float *)address;
        *(float *)address = d22;
    }
    v0 = tv + 0;
    *v0 = 0.0f;
    if (0) { /* SHC regalloc barrier */
        d23 = *(float *)address;
        *(float *)address = d23;
    }
    u1 = &tu[1];
    *u1 = 1.0f;
    v1 = &tv[1];
    u2 = &tu[2];
    *v1 = 0.0f;
    *u2 = 0.0f;
    v2 = &tv[2];
    *v2 = 1.0f;
    u3 = &tu[3];
    *u3 = 1.0f;
    v3 = &tv[3];
    *v3 = 1.0f;
    if (0) /* SHC regalloc barrier */
        *(unsigned int *)v1 = *address;
    if (0) /* SHC regalloc barrier */
        *(unsigned int *)v3 = *address;
    if (rot) {
        rot &= 3;
        for (i = 0; i < 4; i++) {
            su[i] = tu[i];
            sv[i] = tv[i];
        }
        switch (rot) {
        case 1:
        default:
            *u0 = su[2];
            *v0 = sv[2];
            *u1 = su[0];
            *v1 = sv[0];
            *u2 = su[3];
            *v2 = sv[3];
            *u3 = su[1];
            *v3 = sv[1];
            break;
        case 2:
            *u0 = su[3];
            *v0 = sv[3];
            *u1 = su[2];
            *v1 = sv[2];
            *u2 = su[1];
            *v2 = sv[1];
            *u3 = su[0];
            *v3 = sv[0];
            break;
        case 3:
            *u0 = su[1];
            *v0 = sv[1];
            *u1 = su[3];
            *v1 = sv[3];
            *u2 = su[0];
            *v2 = sv[0];
            *u3 = su[2];
            *v3 = sv[2];
            break;
        }
    }
    if (0) { /* SHC regalloc barrier */
        d24 = *(float *)address;
        *(float *)address = d24;
    }
    r = g = b = bright * 255.0f;
    color = r << 16 | g << 8 | b;
    v[0].command = v[1].command = 0xE0000000;
    v->x = x;
    v->y = y;
    v->z = z;
    v->u = *u0;
    v->v = *v0;
    v->color = alpha << 24 | color;
    prefetch(v);
    v++;
    x2 = x + w;
    v->x = x2;
    v->y = y;
    v->z = z;
    v->u = *u1;
    v->v = *v1;
    v->color = alpha << 24 | color;
    prefetch(v);
    v++;
    y2 = y + h;
    v->x = x;
    v->y = y2;
    v->z = z;
    v->u = *u2;
    v->v = *v2;
    v->color = alpha << 24 | color;
    prefetch(v);
    v++;
    v->x = x2;
    v->y = y2;
    v->z = z;
    v->u = *u3;
    v->v = *v3;
    v->color = alpha << 24 | color;
    v->command = 0xF0000000;
    prefetch(v);
    if (0) { /* SHC regalloc barrier */
        r0 = *address;
        *address = r0;
    } else {
        v++;
        cmd = 0xFC000000;
        *address = (cmd & *address) | ((unsigned int)v & 0x3FFFFFF);
    }
}

void render_draw_palette_sprite(Quad *q)
{
    float tu[4];
    float tv[4];
    int pad[1];
    float su[4];
    float sv[4];
    unsigned int d0;
    float d1;
    unsigned int d2;
    unsigned int d4;
    unsigned int d5;
    unsigned int d6;
    unsigned int d7;
    unsigned int d8;
    unsigned int d9;
    unsigned int d10;
    unsigned int d11;
    register float d12;
    register float d13;
    unsigned int d17;
    register float d18;
    register float d19;
    unsigned int d20;
    unsigned int d21;
    unsigned int d22;
    unsigned int d23;
    unsigned int d24;
    unsigned int d25;
    unsigned int d26;
    unsigned int d27;
    unsigned int d28;
    unsigned int d29;
    unsigned int d30;
    unsigned int d31;
    unsigned int d32;
    unsigned int d33;
    unsigned int d34;
    unsigned int d35;
    unsigned int d36;
    unsigned int d37;
    float d38;
    unsigned int d39;
    unsigned int d40;
    register float one;
    unsigned int fb;
    register int alpha;
    register float y;
    Texture *tex;
    float *u3;
    register unsigned int rot;
    register float z;
    float x;
    register int n;
    unsigned int *head;
    unsigned int col;
    unsigned int b;
    float w;
    unsigned int *base;
    float *u1;
    unsigned int color;
    float y2;
    unsigned int r;
    register int vs;
    register float h;
    float *v0;
    unsigned int i;
    float *v3;
    register unsigned int cmd;
    Vertex *v;
    register unsigned int *address;
    float *v1;
    int ub;
    float x2;
    int vb;
    float *u2;
    float *u0;
    register char a;
    register float bright;
    register unsigned int fog;
    register int us;
    unsigned int g;
    float *v2;

    x = q->x;
    y = q->y;
    z = q->z;
    w = q->w;
    h = q->h;
    n = q->tex;
    us = q->u;
    vs = q->v;
    rot = q->rotation;
    fog = q->palette;
    a = q->alpha;
    bright = q->brightness;
    tex = &g_texture_table[n];
    r = g = b = bright * 255.0f;
    color = r << 16 | g << 8 | b;
    switch (us) {
    case 32:
        ub = 16;
        break;
    case 64:
        ub = 24;
        break;
    case 128:
        ub = 32;
        break;
    case 256:
        ub = 40;
        break;
    case 512:
        ub = 48;
        break;
    default:
        debug_print_stub(g_sprite_texture_width_error_msg);
        ub = 24;
        break;
    }
    switch (vs) {
    case 32:
        vb = 2;
        break;
    case 64:
        vb = 3;
        break;
    case 128:
        vb = 4;
        break;
    case 256:
        vb = 5;
        break;
    case 512:
        vb = 6;
        break;
    default:
        debug_print_stub(g_sprite_texture_height_error_msg);
        vb = 3;
        break;
    }
    if (0) { /* SHC regalloc barrier */
        d0 = tex->format;
        tex->format = d0;
    }
    if (0) { /* SHC regalloc barrier */
        d1 = *(float *)tex->format;
        *(float *)tex->format = d1;
    }
    if (0) { /* SHC regalloc barrier */
        d2 = tex->format;
        tex->format = d2;
    }
    if ((base = g_vertex_buffer_desc, (fb = fog << 21, (alpha = (unsigned char)a) == 255))) {
        address = base;
        if (0) {
            alpha += a + fog + color;
            alpha ^= fog;
        } else {
            *(unsigned int *)0xFF000038 = *(unsigned int *)0xFF00003C = *address >> 24;
            head = (unsigned int *)((*address & 0x3FFFFFF) | 0xE0000000);
            head[0] = 0x8080008A;
            head[1] = 0x88000000;
            head[2] = ub | vb | 0x20B1A0C0;
            head[3] = (tex->address >> 3 & 0x1FFFFF) | tex->format | fb;
            if (0) /* SHC regalloc barrier */
                *address ^= tex->format;
        }
    } else {
        address = base + 2;
        if (0) {
            if (0) /* SHC regalloc barrier */
                *address ^= tex->format;
            if (0) { /* SHC regalloc barrier */
                d4 = *address;
                *address = d4;
            }
            if (0) { /* SHC regalloc barrier */
                d5 = *address;
                *address = d5;
            }
            if (0) { /* SHC regalloc barrier */
                d6 = *address;
                *address = d6;
            }
            if (0) { /* SHC regalloc barrier */
                d7 = *address;
                *address = d7;
            }
            if (0) { /* SHC regalloc barrier */
                d8 = *address;
                *address = d8;
            }
            if (0) { /* SHC regalloc barrier */
                d9 = *address;
                *address = d9;
            }
            alpha += (tex->format | fb | (ub | vb)) + ((*address & 0x3FFFFFF) | 0xE0000000);
        } else {
            *(unsigned int *)0xFF000038 = *(unsigned int *)0xFF00003C = *address >> 24;
            head = (unsigned int *)((*address & 0x3FFFFFF) | 0xE0000000);
            head[0] = 0x8280000A;
            head[1] = 0x88000000;
            head[2] = ub | vb | 0x94B1A0C0;
            head[3] = (tex->address >> 3 & 0x1FFFFF) | tex->format | fb;
            if (0) { /* SHC regalloc barrier */
                d10 = *address;
                *address = d10;
            }
        }
    }
    if (0) { /* SHC regalloc barrier */
        d11 = head[0];
        head[0] = d11;
    }
    if (0) { /* SHC regalloc barrier */
        d12 = *(float *)&head[0];
        *(float *)&head[0] = d12;
    }
    if (0) { /* SHC regalloc barrier */
        d13 = *(float *)&head[0];
        *(float *)&head[0] = d13;
    }
    prefetch(head);
    if (0) { /* SHC regalloc barrier */
        d37 = *address;
        *address = d37;
    }
    v = (Vertex *)(head + 8);
    if (0) { /* SHC regalloc barrier */
        d39 = *address;
        *address = d39;
    }
    if (0) { /* SHC regalloc barrier */
        d40 = *address;
        *address = d40;
    }
    u0 = &tu[0];
    *u0 = 0.0f;
    if (0) /* SHC regalloc barrier */
        *(unsigned int *)u0 = *address;
    if (0) { /* SHC regalloc barrier */
        d38 = *(float *)address;
        *(float *)address = d38;
    }
    v0 = &tv[0];
    *v0 = 0.0f;
    one = 1.0f;
    u1 = &tu[1];
    *u1 = one;
    v1 = &tv[1];
    u2 = &tu[2];
    *v1 = 0.0f;
    *u2 = 0.0f;
    v2 = &tv[2];
    if (0) /* SHC regalloc barrier */
        *(unsigned int *)v2 = *address;
    *v2 = one;
    u3 = &tu[3];
    *u3 = one;
    v3 = &tv[3];
    *v3 = one;
    if (0) { /* SHC regalloc barrier */
        d17 = *address;
        *address = d17;
    }
    if (0) { /* SHC regalloc barrier */
        d18 = *(float *)address;
        *(float *)address = d18;
    }
    if (0) { /* SHC regalloc barrier */
        d19 = *(float *)address;
        *(float *)address = d19;
    }
    if (0) { /* SHC regalloc barrier */
        d20 = *address;
        *address = d20;
    }
    if (0) { /* SHC regalloc barrier */
        d21 = *address;
        *address = d21;
    }
    if (0) { /* SHC regalloc barrier */
        d22 = *address;
        *address = d22;
    }
    if (0) { /* SHC regalloc barrier */
        d23 = *address;
        *address = d23;
    }
    if (0) { /* SHC regalloc barrier */
        d24 = *address;
        *address = d24;
    }
    if (0) { /* SHC regalloc barrier */
        d25 = *address;
        *address = d25;
    }
    if (0) { /* SHC regalloc barrier */
        d26 = *address;
        *address = d26;
    }
    if (0) { /* SHC regalloc barrier */
        d27 = *address;
        *address = d27;
    }
    if (0) { /* SHC regalloc barrier */
        d28 = *address;
        *address = d28;
    }
    if (0) { /* SHC regalloc barrier */
        d29 = *address;
        *address = d29;
    }
    if (0) { /* SHC regalloc barrier */
        d30 = *address;
        *address = d30;
    }
    if (0) { /* SHC regalloc barrier */
        d31 = *address;
        *address = d31;
    }
    if (0) { /* SHC regalloc barrier */
        d32 = *address;
        *address = d32;
    }
    if (0) { /* SHC regalloc barrier */
        d33 = *address;
        *address = d33;
    }
    if (0) { /* SHC regalloc barrier */
        d34 = *address;
        *address = d34;
    }
    if (0) { /* SHC regalloc barrier */
        d35 = *address;
        *address = d35;
    }
    if (0) { /* SHC regalloc barrier */
        d36 = *address;
        *address = d36;
    }
    if (0) /* SHC regalloc barrier */
        address++;
    if (rot) {
        rot &= 3;
        for (i = 0; i < 4; i++) {
            su[i] = tu[i];
            sv[i] = tv[i];
        }
        switch (rot) {
        case 1:
        default:
            *u0 = su[2];
            *v0 = sv[2];
            *u1 = su[0];
            *v1 = sv[0];
            *u2 = su[3];
            *v2 = sv[3];
            *u3 = su[1];
            *v3 = sv[1];
            break;
        case 2:
            *u0 = su[3];
            *v0 = sv[3];
            *u1 = su[2];
            *v1 = sv[2];
            *u2 = su[1];
            *v2 = sv[1];
            *u3 = su[0];
            *v3 = sv[0];
            break;
        case 3:
            *u0 = su[1];
            *v0 = sv[1];
            *u1 = su[3];
            *v1 = sv[3];
            *u2 = su[0];
            *v2 = sv[0];
            *u3 = su[2];
            *v3 = sv[2];
            break;
        }
    }
    v[0].command = v[1].command = 0xE0000000;
    v->x = x;
    v->y = y;
    v->z = z;
    v->u = *u0;
    v->v = *v0;
    col = color;
    col |= alpha << 24;
    v->color = col;
    prefetch(v);
    v++;
    x2 = x + w;
    v->x = x2;
    v->y = y;
    v->z = z;
    v->u = *u1;
    v->v = *v1;
    v->color = col;
    prefetch(v);
    v++;
    y2 = y + h;
    v->x = x;
    v->y = y2;
    v->z = z;
    v->u = *u2;
    v->v = *v2;
    v->color = col;
    prefetch(v);
    v++;
    v->x = x2;
    v->y = y2;
    v->z = z;
    v->u = *u3;
    v->v = *v3;
    v->color = col;
    v->command = 0xF0000000;
    prefetch(v);
    v++;
    cmd = 0xFC000000;
    *address = (cmd & *address) | ((unsigned int)v & 0x3FFFFFF);
}

typedef struct {
    float m00, m01, m02, m03, m10, m11, m12, m13, m20, m21, m22, m23, m30, m31, m32, m33;
} MtxF;

void math_matrix_scale_all(MtxF *m, float s)
{
    m->m00 *= s;
    m->m10 *= s;
    m->m20 *= s;
    m->m01 *= s;
    m->m11 *= s;
    m->m21 *= s;
    m->m02 *= s;
    m->m12 *= s;
    m->m22 *= s;
    m->m30 *= s;
    m->m31 *= s;
    m->m32 *= s;
}

int math_sort_int_pairs(SortItem *a, int n, int desc)
{
    SortItem tmp;
    SortItem *p, *q;
    SortItem *r;
    SortItem *t;
    int i, k;

    if (n < 2)
        return 1;
    for (r = a, i = 0, t = &tmp; i < n - 1; i++, r++) {
        p = r;
        q = r + 1;
        do {
            if (desc == 0)
                k = p->key < q->key;
            else
                k = p->key > q->key;
            if (!k)
                break;
            else {
                t->key = p->key;
                t->id = p->id;
                p->key = q->key;
                p->id = q->id;
                q->key = t->key;
                q->id = t->id;
                p--;
                q--;
            }
        }
        while (q != a) ;
    }
}

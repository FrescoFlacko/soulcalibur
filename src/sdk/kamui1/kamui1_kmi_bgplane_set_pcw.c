/* @unit 8c235c20-8c237b40 @fill 00:00:0900 @poolalign 32 @shc 5.1r08 */
/* Kamui background plane: tag word, packet helpers, the start-up packet and the
   writers for every vertex type. The structure follows the Sonic Adventure
   decompilation's bgplane_kamui_lib.c, checked against this ROM. */
typedef unsigned int U32;
#define ISP_TEXTURE 0x02000000
#define ISP_OFFSET 0x01000000
#define ISP_UV16 0x00400000
#define TAG_SHADOW 0x08000000
#define TAG_BYPASS 0x10000000
/* the part of Kamui's device record this file uses */
typedef struct {
    unsigned char version_to_alpha_threshold[0xa4];
    U32 packet[62];
    U32 packet_size;
    U32 isp;
    U32 tsp;
    U32 texture;
    U32 tag;
    U32 depth;
} KmDevice;
typedef struct {
    float a, r, g, b;
} KmArgb;
/* one vertex; the colours of types 1, 2, 5 to 8, 10, 13 and 14 are floats */
typedef struct {
    U32 control;
    float pos[3];
    union {
        struct {
            U32 pad[2];
            U32 base;
        } packed;
        struct {
            float a, r, g, b;
        } argb;
        struct {
            float pad[2];
            float base;
        } gray;
        struct {
            U32 u, v;
            U32 base;
            U32 offset;
        } uv;
        struct {
            U32 u, v;
            U32 pad[2];
            KmArgb base;
            KmArgb offset;
        } argb2;
        struct {
            U32 u, v;
            float base;
            float offset;
        } gray2;
        union {
            U32 base;
            float gray;
        } volume; /* first of two volumes */
    } u;
} KmVertex;
extern volatile KmDevice kmiDeviceExtension;
#define PACKET kmiDeviceExtension.packet
/* a float member read as its raw word */
#define WORD(f) (*(U32 *)&(f))
#define PACK_COLOR(a, r, g, b) \
    ((U32)(int)((a) * 255.0f) << 24 | (int)((r) * 255.0f) << 16 | \
     (int)((g) * 255.0f) << 8 | (int)((b) * 255.0f))
#define PACK_GRAY(i) PACK_COLOR(i, i, i, i)
#define PACK_ARGB(c) PACK_COLOR((c).a, (c).r, (c).g, (c).b)

void kmiBGPlaneSetPCW(int words, int shadow, int bypass)
{
    kmiDeviceExtension.tag = (words & 7) << 24;
    if (bypass) {
        kmiDeviceExtension.tag |= TAG_BYPASS;
    }
    if (shadow) {
        kmiDeviceExtension.tag |= TAG_SHADOW;
    }
}

int kmiBGPlaneCountWords(U32 isp)
{
    int words = 1;

    if (isp & ISP_TEXTURE) {
        words++;
        if (isp & ISP_OFFSET) {
            words++;
        }
        if (!(isp & ISP_UV16)) {
            words++;
        }
    }
    return words;
}

int kmiBGPlanePutWord(U32 isp, int at, U32 word)
{
    if (isp & ISP_OFFSET) {
        PACKET[at++] = word;
    }
    return at;
}

int kmiBGPlanePutColor(U32 isp, int at, U32 uv)
{
    if (isp & ISP_TEXTURE) {
        if (isp & ISP_UV16) {
            PACKET[at++] = uv;
        } else {
            PACKET[at++] = uv & 0xffff0000;
            PACKET[at++] = (U32)(unsigned short)uv << 16;
        }
    }
    return at;
}

int kmiBGPlanePutColor2(U32 isp, int at, U32 u, U32 v)
{
    if (isp & ISP_TEXTURE) {
        PACKET[at++] = u;
        PACKET[at++] = v;
    }
    return at;
}

int kmiInitializeBackGroundPlane(void)
{
    PACKET[0] = 0x80800000;
    PACKET[1] = 0x20800000;
    PACKET[2] = 0;
    PACKET[3] = 0x40000000;
    PACKET[4] = 0x43820000;
    PACKET[5] = 0x3727c5ac;
    PACKET[6] = 0xff000000;
    PACKET[7] = 0x43160000;
    PACKET[8] = 0x40000000;
    PACKET[9] = 0x3727c5ac;
    PACKET[10] = 0xff000000;
    PACKET[11] = 0x440c0000;
    PACKET[12] = 0x43820000;
    PACKET[13] = 0x3727c5ac;
    PACKET[14] = 0xff000000;
    kmiDeviceExtension.depth = PACKET[5];
    kmiDeviceExtension.tag = 0x01000000;
    return 0;
}

int kmiProcessVertex_00(KmVertex **vertices)
{
    KmVertex *v[3];
    U32 isp;
    U32 tsp;
    U32 texture;
    U32 at = 0;

    v[0] = vertices[0];
    v[1] = vertices[1];
    v[2] = vertices[2];
    isp = kmiDeviceExtension.isp;
    tsp = kmiDeviceExtension.tsp;
    texture = kmiDeviceExtension.texture;
    PACKET[at++] = isp;
    PACKET[at++] = tsp;
    PACKET[at++] = texture;

    PACKET[at++] = WORD(v[0]->pos[0]);
    PACKET[at++] = WORD(v[0]->pos[1]);
    PACKET[at++] = WORD(v[0]->pos[2]);
    PACKET[at++] = v[0]->u.packed.base;

    PACKET[at++] = WORD(v[1]->pos[0]);
    PACKET[at++] = WORD(v[1]->pos[1]);
    PACKET[at++] = WORD(v[1]->pos[2]);
    PACKET[at++] = v[1]->u.packed.base;

    PACKET[at++] = WORD(v[2]->pos[0]);
    PACKET[at++] = WORD(v[2]->pos[1]);
    PACKET[at++] = WORD(v[2]->pos[2]);
    PACKET[at++] = v[2]->u.packed.base;

    kmiDeviceExtension.packet_size = at * 4;
    kmiBGPlaneSetPCW(kmiBGPlaneCountWords(isp), 0, 0);
    kmiDeviceExtension.depth = WORD(v[0]->pos[2]);
    return 0;
}

int kmiProcessVertex_01(KmVertex **vertices)
{
    KmVertex *v[3];
    U32 isp;
    U32 tsp;
    U32 texture;
    U32 at = 0;

    v[0] = vertices[0];
    v[1] = vertices[1];
    v[2] = vertices[2];
    isp = kmiDeviceExtension.isp;
    tsp = kmiDeviceExtension.tsp;
    texture = kmiDeviceExtension.texture;
    PACKET[at++] = isp;
    PACKET[at++] = tsp;
    PACKET[at++] = texture;

    PACKET[at++] = WORD(v[0]->pos[0]);
    PACKET[at++] = WORD(v[0]->pos[1]);
    PACKET[at++] = WORD(v[0]->pos[2]);
    PACKET[at++] = PACK_COLOR(v[0]->u.argb.a, v[0]->u.argb.r, v[0]->u.argb.g, v[0]->u.argb.b);

    PACKET[at++] = WORD(v[1]->pos[0]);
    PACKET[at++] = WORD(v[1]->pos[1]);
    PACKET[at++] = WORD(v[1]->pos[2]);
    PACKET[at++] = PACK_COLOR(v[1]->u.argb.a, v[1]->u.argb.r, v[1]->u.argb.g, v[1]->u.argb.b);

    PACKET[at++] = WORD(v[2]->pos[0]);
    PACKET[at++] = WORD(v[2]->pos[1]);
    PACKET[at++] = WORD(v[2]->pos[2]);
    PACKET[at++] = PACK_COLOR(v[2]->u.argb.a, v[2]->u.argb.r, v[2]->u.argb.g, v[2]->u.argb.b);

    kmiDeviceExtension.packet_size = at * 4;
    kmiBGPlaneSetPCW(kmiBGPlaneCountWords(isp), 0, 0);
    kmiDeviceExtension.depth = WORD(v[0]->pos[2]);
    return 0;
}

int kmiProcessVertex_02(KmVertex **vertices)
{
    KmVertex *v[3];
    U32 isp;
    U32 tsp;
    U32 texture;
    U32 at;

    v[0] = vertices[0];
    at = 0;
    v[1] = vertices[1];
    v[2] = vertices[2];
    isp = kmiDeviceExtension.isp;
    tsp = kmiDeviceExtension.tsp;
    texture = kmiDeviceExtension.texture;
    PACKET[at++] = isp;
    PACKET[at++] = tsp;
    PACKET[at++] = texture;

    PACKET[at++] = WORD(v[0]->pos[0]);
    PACKET[at++] = WORD(v[0]->pos[1]);
    PACKET[at++] = WORD(v[0]->pos[2]);
    PACKET[at++] = PACK_COLOR(v[0]->u.gray.base, v[0]->u.gray.base,
                              v[0]->u.gray.base, v[0]->u.gray.base);

    PACKET[at++] = WORD(v[1]->pos[0]);
    PACKET[at++] = WORD(v[1]->pos[1]);
    PACKET[at++] = WORD(v[1]->pos[2]);
    PACKET[at++] = PACK_COLOR(v[1]->u.gray.base, v[1]->u.gray.base,
                              v[1]->u.gray.base, v[1]->u.gray.base);

    PACKET[at++] = WORD(v[2]->pos[0]);
    PACKET[at++] = WORD(v[2]->pos[1]);
    PACKET[at++] = WORD(v[2]->pos[2]);
    PACKET[at++] = PACK_COLOR(v[2]->u.gray.base, v[2]->u.gray.base,
                              v[2]->u.gray.base, v[2]->u.gray.base);

    kmiDeviceExtension.packet_size = at * 4;
    kmiBGPlaneSetPCW(kmiBGPlaneCountWords(isp), 0, 0);
    kmiDeviceExtension.depth = WORD(v[0]->pos[2]);
    return 0;
}

int kmiProcessVertex_03(KmVertex **vertices)
{
    KmVertex *v[3];
    U32 isp;
    U32 tsp;
    U32 texture;
    U32 at;

    v[0] = vertices[0];
    at = 0;
    v[1] = vertices[1];
    v[2] = vertices[2];
    isp = kmiDeviceExtension.isp;
    tsp = kmiDeviceExtension.tsp;
    texture = kmiDeviceExtension.texture;
    PACKET[at++] = isp;
    PACKET[at++] = tsp;
    PACKET[at++] = texture;

    PACKET[at++] = WORD(v[0]->pos[0]);
    PACKET[at++] = WORD(v[0]->pos[1]);
    PACKET[at++] = WORD(v[0]->pos[2]);
    at = kmiBGPlanePutColor2(isp, at, v[0]->u.uv.u, v[0]->u.uv.v);
    PACKET[at++] = v[0]->u.uv.base;
    at = kmiBGPlanePutWord(isp, at, v[0]->u.uv.offset);

    PACKET[at++] = WORD(v[1]->pos[0]);
    PACKET[at++] = WORD(v[1]->pos[1]);
    PACKET[at++] = WORD(v[1]->pos[2]);
    at = kmiBGPlanePutColor2(isp, at, v[1]->u.uv.u, v[1]->u.uv.v);
    PACKET[at++] = v[1]->u.uv.base;
    at = kmiBGPlanePutWord(isp, at, v[1]->u.uv.offset);

    PACKET[at++] = WORD(v[2]->pos[0]);
    PACKET[at++] = WORD(v[2]->pos[1]);
    PACKET[at++] = WORD(v[2]->pos[2]);
    at = kmiBGPlanePutColor2(isp, at, v[2]->u.uv.u, v[2]->u.uv.v);
    PACKET[at++] = v[2]->u.uv.base;
    at = kmiBGPlanePutWord(isp, at, v[2]->u.uv.offset);

    kmiDeviceExtension.packet_size = at * 4;
    kmiBGPlaneSetPCW(kmiBGPlaneCountWords(isp), 0, 0);
    kmiDeviceExtension.depth = WORD(v[0]->pos[2]);
    return 0;
}

int kmiProcessVertex_04(KmVertex **vertices)
{
    KmVertex *v[3];
    U32 isp;
    U32 tsp;
    U32 texture;
    U32 at = 0;

    v[0] = vertices[0];
    v[1] = vertices[1];
    v[2] = vertices[2];
    isp = kmiDeviceExtension.isp;
    tsp = kmiDeviceExtension.tsp;
    texture = kmiDeviceExtension.texture;
    PACKET[at++] = isp;
    PACKET[at++] = tsp;
    PACKET[at++] = texture;

    PACKET[at++] = WORD(v[0]->pos[0]);
    PACKET[at++] = WORD(v[0]->pos[1]);
    PACKET[at++] = WORD(v[0]->pos[2]);
    at = kmiBGPlanePutColor(isp, at, v[0]->u.uv.u);
    PACKET[at++] = v[0]->u.uv.base;
    at = kmiBGPlanePutWord(isp, at, v[0]->u.uv.offset);

    PACKET[at++] = WORD(v[1]->pos[0]);
    PACKET[at++] = WORD(v[1]->pos[1]);
    PACKET[at++] = WORD(v[1]->pos[2]);
    at = kmiBGPlanePutColor(isp, at, v[1]->u.uv.u);
    PACKET[at++] = v[1]->u.uv.base;
    at = kmiBGPlanePutWord(isp, at, v[0]->u.uv.offset);

    PACKET[at++] = WORD(v[2]->pos[0]);
    PACKET[at++] = WORD(v[2]->pos[1]);
    PACKET[at++] = WORD(v[2]->pos[2]);
    at = kmiBGPlanePutColor(isp, at, v[2]->u.uv.u);
    PACKET[at++] = v[2]->u.uv.base;
    at = kmiBGPlanePutWord(isp, at, v[0]->u.uv.offset);

    kmiDeviceExtension.packet_size = at * 4;
    kmiBGPlaneSetPCW(kmiBGPlaneCountWords(isp), 0, 0);
    kmiDeviceExtension.depth = WORD(v[0]->pos[2]);
    return 0;
}

int kmiProcessVertex_05(KmVertex **vertices)
{
    KmVertex *v[3];
    U32 isp;
    U32 tsp;
    U32 texture;
    U32 at;

    v[0] = vertices[0];
    at = 0;
    v[1] = vertices[1];
    v[2] = vertices[2];
    isp = kmiDeviceExtension.isp;
    tsp = kmiDeviceExtension.tsp;
    texture = kmiDeviceExtension.texture;
    PACKET[at++] = isp;
    PACKET[at++] = tsp;
    PACKET[at++] = texture;

    PACKET[at++] = WORD(v[0]->pos[0]);
    PACKET[at++] = WORD(v[0]->pos[1]);
    PACKET[at++] = WORD(v[0]->pos[2]);
    at = kmiBGPlanePutColor2(isp, at, v[0]->u.argb2.u, v[0]->u.argb2.v);
    PACKET[at++] = PACK_ARGB(v[0]->u.argb2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_ARGB(v[0]->u.argb2.offset));

    PACKET[at++] = WORD(v[1]->pos[0]);
    PACKET[at++] = WORD(v[1]->pos[1]);
    PACKET[at++] = WORD(v[1]->pos[2]);
    at = kmiBGPlanePutColor2(isp, at, v[1]->u.argb2.u, v[1]->u.argb2.v);
    PACKET[at++] = PACK_ARGB(v[1]->u.argb2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_ARGB(v[1]->u.argb2.offset));

    PACKET[at++] = WORD(v[2]->pos[0]);
    PACKET[at++] = WORD(v[2]->pos[1]);
    PACKET[at++] = WORD(v[2]->pos[2]);
    at = kmiBGPlanePutColor2(isp, at, v[2]->u.argb2.u, v[2]->u.argb2.v);
    PACKET[at++] = PACK_ARGB(v[2]->u.argb2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_ARGB(v[2]->u.argb2.offset));

    kmiDeviceExtension.packet_size = at * 4;
    kmiBGPlaneSetPCW(kmiBGPlaneCountWords(isp), 0, 0);
    kmiDeviceExtension.depth = WORD(v[0]->pos[2]);
    return 0;
}

int kmiProcessVertex_06(KmVertex **vertices)
{
    KmVertex *v[3];
    U32 isp;
    U32 tsp;
    U32 texture;
    U32 at;

    v[0] = vertices[0];
    at = 0;
    v[1] = vertices[1];
    v[2] = vertices[2];
    isp = kmiDeviceExtension.isp;
    tsp = kmiDeviceExtension.tsp;
    texture = kmiDeviceExtension.texture;
    PACKET[at++] = isp;
    PACKET[at++] = tsp;
    PACKET[at++] = texture;

    PACKET[at++] = WORD(v[0]->pos[0]);
    PACKET[at++] = WORD(v[0]->pos[1]);
    PACKET[at++] = WORD(v[0]->pos[2]);
    at = kmiBGPlanePutColor(isp, at, v[0]->u.argb2.u);
    PACKET[at++] = PACK_ARGB(v[0]->u.argb2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_ARGB(v[0]->u.argb2.offset));

    PACKET[at++] = WORD(v[1]->pos[0]);
    PACKET[at++] = WORD(v[1]->pos[1]);
    PACKET[at++] = WORD(v[1]->pos[2]);
    at = kmiBGPlanePutColor(isp, at, v[0]->u.argb2.u);
    PACKET[at++] = PACK_ARGB(v[1]->u.argb2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_ARGB(v[1]->u.argb2.offset));

    PACKET[at++] = WORD(v[2]->pos[0]);
    PACKET[at++] = WORD(v[2]->pos[1]);
    PACKET[at++] = WORD(v[2]->pos[2]);
    at = kmiBGPlanePutColor(isp, at, v[0]->u.argb2.u);
    PACKET[at++] = PACK_ARGB(v[2]->u.argb2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_ARGB(v[2]->u.argb2.offset));

    kmiDeviceExtension.packet_size = at * 4;
    kmiBGPlaneSetPCW(kmiBGPlaneCountWords(isp), 0, 0);
    kmiDeviceExtension.depth = WORD(v[0]->pos[2]);
    return 0;
}

int kmiProcessVertex_07(KmVertex **vertices)
{
    KmVertex *v[3];
    U32 isp;
    U32 tsp;
    U32 texture;
    U32 at;

    v[0] = vertices[0];
    at = 0;
    v[1] = vertices[1];
    v[2] = vertices[2];
    isp = kmiDeviceExtension.isp;
    tsp = kmiDeviceExtension.tsp;
    texture = kmiDeviceExtension.texture;
    PACKET[at++] = isp;
    PACKET[at++] = tsp;
    PACKET[at++] = texture;

    PACKET[at++] = WORD(v[0]->pos[0]);
    PACKET[at++] = WORD(v[0]->pos[1]);
    PACKET[at++] = WORD(v[0]->pos[2]);
    at = kmiBGPlanePutColor2(isp, at, v[0]->u.gray2.u, v[0]->u.gray2.v);
    PACKET[at++] = PACK_GRAY(v[0]->u.gray2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_GRAY(v[0]->u.gray2.offset));
    PACKET[at++] = PACK_GRAY(v[0]->u.gray2.offset);

    PACKET[at++] = WORD(v[1]->pos[0]);
    PACKET[at++] = WORD(v[1]->pos[1]);
    PACKET[at++] = WORD(v[1]->pos[2]);
    at = kmiBGPlanePutColor2(isp, at, v[1]->u.gray2.u, v[1]->u.gray2.v);
    PACKET[at++] = PACK_GRAY(v[1]->u.gray2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_GRAY(v[1]->u.gray2.offset));

    PACKET[at++] = WORD(v[2]->pos[0]);
    PACKET[at++] = WORD(v[2]->pos[1]);
    PACKET[at++] = WORD(v[2]->pos[2]);
    at = kmiBGPlanePutColor2(isp, at, v[2]->u.gray2.u, v[2]->u.gray2.v);
    PACKET[at++] = PACK_GRAY(v[2]->u.gray2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_GRAY(v[2]->u.gray2.offset));

    kmiDeviceExtension.packet_size = at * 4;
    kmiBGPlaneSetPCW(kmiBGPlaneCountWords(isp), 0, 0);
    kmiDeviceExtension.depth = WORD(v[0]->pos[2]);
    return 0;
}

int kmiProcessVertex_08(KmVertex **vertices)
{
    KmVertex *v[3];
    U32 isp;
    U32 tsp;
    U32 texture;
    U32 at;

    v[0] = vertices[0];
    at = 0;
    v[1] = vertices[1];
    v[2] = vertices[2];
    isp = kmiDeviceExtension.isp;
    tsp = kmiDeviceExtension.tsp;
    texture = kmiDeviceExtension.texture;
    PACKET[at++] = isp;
    PACKET[at++] = tsp;
    PACKET[at++] = texture;

    PACKET[at++] = WORD(v[0]->pos[0]);
    PACKET[at++] = WORD(v[0]->pos[1]);
    PACKET[at++] = WORD(v[0]->pos[2]);
    at = kmiBGPlanePutColor(isp, at, v[0]->u.gray2.u);
    PACKET[at++] = PACK_GRAY(v[0]->u.gray2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_GRAY(v[0]->u.gray2.offset));

    PACKET[at++] = WORD(v[1]->pos[0]);
    PACKET[at++] = WORD(v[1]->pos[1]);
    PACKET[at++] = WORD(v[1]->pos[2]);
    at = kmiBGPlanePutColor(isp, at, v[0]->u.gray2.u);
    PACKET[at++] = PACK_GRAY(v[1]->u.gray2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_GRAY(v[1]->u.gray2.offset));

    PACKET[at++] = WORD(v[2]->pos[0]);
    PACKET[at++] = WORD(v[2]->pos[1]);
    PACKET[at++] = WORD(v[2]->pos[2]);
    at = kmiBGPlanePutColor(isp, at, v[0]->u.gray2.u);
    PACKET[at++] = PACK_GRAY(v[2]->u.gray2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_GRAY(v[2]->u.gray2.offset));

    kmiDeviceExtension.packet_size = at * 4;
    kmiBGPlaneSetPCW(kmiBGPlaneCountWords(isp), 0, 0);
    kmiDeviceExtension.depth = WORD(v[0]->pos[2]);
    return 0;
}

int kmiProcessVertex_09(KmVertex **vertices)
{
    KmVertex *v[3];
    U32 isp;
    U32 tsp;
    U32 texture;
    U32 at = 0;

    v[0] = vertices[0];
    v[1] = vertices[1];
    v[2] = vertices[2];
    isp = kmiDeviceExtension.isp;
    tsp = kmiDeviceExtension.tsp;
    texture = kmiDeviceExtension.texture;
    PACKET[at++] = isp;
    PACKET[at++] = tsp;
    PACKET[at++] = texture;

    PACKET[at++] = WORD(v[0]->pos[0]);
    PACKET[at++] = WORD(v[0]->pos[1]);
    PACKET[at++] = WORD(v[0]->pos[2]);
    PACKET[at++] = v[0]->u.volume.base;

    PACKET[at++] = WORD(v[1]->pos[0]);
    PACKET[at++] = WORD(v[1]->pos[1]);
    PACKET[at++] = WORD(v[1]->pos[2]);
    PACKET[at++] = v[1]->u.volume.base;

    PACKET[at++] = WORD(v[2]->pos[0]);
    PACKET[at++] = WORD(v[2]->pos[1]);
    PACKET[at++] = WORD(v[2]->pos[2]);
    PACKET[at++] = v[2]->u.volume.base;

    kmiDeviceExtension.packet_size = at * 4;
    kmiBGPlaneSetPCW(kmiBGPlaneCountWords(isp), 0, 0);
    kmiDeviceExtension.depth = WORD(v[0]->pos[2]);
    return 0;
}

int kmiProcessVertex_10(KmVertex **vertices)
{
    KmVertex *v[3];
    U32 isp;
    U32 tsp;
    U32 texture;
    U32 at;

    v[0] = vertices[0];
    at = 0;
    v[1] = vertices[1];
    v[2] = vertices[2];
    isp = kmiDeviceExtension.isp;
    tsp = kmiDeviceExtension.tsp;
    texture = kmiDeviceExtension.texture;
    PACKET[at++] = isp;
    PACKET[at++] = tsp;
    PACKET[at++] = texture;

    PACKET[at++] = WORD(v[0]->pos[0]);
    PACKET[at++] = WORD(v[0]->pos[1]);
    PACKET[at++] = WORD(v[0]->pos[2]);
    PACKET[at++] = PACK_GRAY(v[0]->u.volume.gray);

    PACKET[at++] = WORD(v[1]->pos[0]);
    PACKET[at++] = WORD(v[1]->pos[1]);
    PACKET[at++] = WORD(v[1]->pos[2]);
    PACKET[at++] = PACK_GRAY(v[1]->u.volume.gray);

    PACKET[at++] = WORD(v[2]->pos[0]);
    PACKET[at++] = WORD(v[2]->pos[1]);
    PACKET[at++] = WORD(v[2]->pos[2]);
    PACKET[at++] = PACK_GRAY(v[2]->u.volume.gray);

    kmiDeviceExtension.packet_size = at * 4;
    kmiBGPlaneSetPCW(kmiBGPlaneCountWords(isp), 0, 0);
    kmiDeviceExtension.depth = WORD(v[0]->pos[2]);
    return 0;
}

int kmiProcessVertex_11(KmVertex **vertices)
{
    KmVertex *v[3];
    U32 isp;
    U32 tsp;
    U32 texture;
    U32 at;

    v[0] = vertices[0];
    at = 0;
    v[1] = vertices[1];
    v[2] = vertices[2];
    isp = kmiDeviceExtension.isp;
    tsp = kmiDeviceExtension.tsp;
    texture = kmiDeviceExtension.texture;
    PACKET[at++] = isp;
    PACKET[at++] = tsp;
    PACKET[at++] = texture;

    PACKET[at++] = WORD(v[0]->pos[0]);
    PACKET[at++] = WORD(v[0]->pos[1]);
    PACKET[at++] = WORD(v[0]->pos[2]);
    at = kmiBGPlanePutColor2(isp, at, v[0]->u.uv.u, v[0]->u.uv.v);
    PACKET[at++] = v[0]->u.uv.base;
    at = kmiBGPlanePutWord(isp, at, v[0]->u.uv.offset);

    PACKET[at++] = WORD(v[1]->pos[0]);
    PACKET[at++] = WORD(v[1]->pos[1]);
    PACKET[at++] = WORD(v[1]->pos[2]);
    at = kmiBGPlanePutColor2(isp, at, v[1]->u.uv.u, v[1]->u.uv.v);
    PACKET[at++] = v[1]->u.uv.base;
    at = kmiBGPlanePutWord(isp, at, v[1]->u.uv.offset);

    PACKET[at++] = WORD(v[2]->pos[0]);
    PACKET[at++] = WORD(v[2]->pos[1]);
    PACKET[at++] = WORD(v[2]->pos[2]);
    at = kmiBGPlanePutColor2(isp, at, v[2]->u.uv.u, v[2]->u.uv.v);
    PACKET[at++] = v[2]->u.uv.base;
    at = kmiBGPlanePutWord(isp, at, v[2]->u.uv.offset);

    kmiDeviceExtension.packet_size = at * 4;
    kmiBGPlaneSetPCW(kmiBGPlaneCountWords(isp), 0, 0);
    kmiDeviceExtension.depth = WORD(v[0]->pos[2]);
    return 0;
}

int kmiProcessVertex_12(KmVertex **vertices)
{
    KmVertex *v[3];
    U32 isp;
    U32 tsp;
    U32 texture;
    U32 at;

    v[0] = vertices[0];
    at = 0;
    v[1] = vertices[1];
    v[2] = vertices[2];
    isp = kmiDeviceExtension.isp;
    tsp = kmiDeviceExtension.tsp;
    texture = kmiDeviceExtension.texture;
    PACKET[at++] = isp;
    PACKET[at++] = tsp;
    PACKET[at++] = texture;

    PACKET[at++] = WORD(v[0]->pos[0]);
    PACKET[at++] = WORD(v[0]->pos[1]);
    PACKET[at++] = WORD(v[0]->pos[2]);
    at = kmiBGPlanePutColor(isp, at, v[0]->u.uv.u);
    PACKET[at++] = v[0]->u.uv.base;
    at = kmiBGPlanePutWord(isp, at, v[0]->u.uv.offset);

    PACKET[at++] = WORD(v[1]->pos[0]);
    PACKET[at++] = WORD(v[1]->pos[1]);
    PACKET[at++] = WORD(v[1]->pos[2]);
    at = kmiBGPlanePutColor(isp, at, v[0]->u.uv.u);
    PACKET[at++] = v[1]->u.uv.base;
    at = kmiBGPlanePutWord(isp, at, v[1]->u.uv.offset);

    PACKET[at++] = WORD(v[2]->pos[0]);
    PACKET[at++] = WORD(v[2]->pos[1]);
    PACKET[at++] = WORD(v[2]->pos[2]);
    at = kmiBGPlanePutColor(isp, at, v[2]->u.uv.u);
    PACKET[at++] = v[2]->u.uv.base;
    at = kmiBGPlanePutWord(isp, at, v[2]->u.uv.offset);

    kmiDeviceExtension.packet_size = at * 4;
    kmiBGPlaneSetPCW(kmiBGPlaneCountWords(isp), 0, 0);
    kmiDeviceExtension.depth = WORD(v[0]->pos[2]);
    return 0;
}

int kmiProcessVertex_13(KmVertex **vertices)
{
    KmVertex *v[3];
    U32 isp;
    U32 tsp;
    U32 texture;
    U32 at;

    v[0] = vertices[0];
    at = 0;
    v[1] = vertices[1];
    v[2] = vertices[2];
    isp = kmiDeviceExtension.isp;
    tsp = kmiDeviceExtension.tsp;
    texture = kmiDeviceExtension.texture;
    PACKET[at++] = isp;
    PACKET[at++] = tsp;
    PACKET[at++] = texture;

    PACKET[at++] = WORD(v[0]->pos[0]);
    PACKET[at++] = WORD(v[0]->pos[1]);
    PACKET[at++] = WORD(v[0]->pos[2]);
    at = kmiBGPlanePutColor2(isp, at, v[0]->u.gray2.u, v[0]->u.gray2.v);
    PACKET[at++] = PACK_GRAY(v[0]->u.gray2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_GRAY(v[0]->u.gray2.offset));

    PACKET[at++] = WORD(v[1]->pos[0]);
    PACKET[at++] = WORD(v[1]->pos[1]);
    PACKET[at++] = WORD(v[1]->pos[2]);
    at = kmiBGPlanePutColor2(isp, at, v[1]->u.gray2.u, v[1]->u.gray2.v);
    PACKET[at++] = PACK_GRAY(v[1]->u.gray2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_GRAY(v[1]->u.gray2.offset));

    PACKET[at++] = WORD(v[2]->pos[0]);
    PACKET[at++] = WORD(v[2]->pos[1]);
    PACKET[at++] = WORD(v[2]->pos[2]);
    at = kmiBGPlanePutColor2(isp, at, v[2]->u.gray2.u, v[2]->u.gray2.v);
    PACKET[at++] = PACK_GRAY(v[2]->u.gray2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_GRAY(v[2]->u.gray2.offset));

    kmiDeviceExtension.packet_size = at * 4;
    kmiBGPlaneSetPCW(kmiBGPlaneCountWords(isp), 0, 0);
    kmiDeviceExtension.depth = WORD(v[0]->pos[2]);
    return 0;
}

int kmiProcessVertex_14(KmVertex **vertices)
{
    KmVertex *v[3];
    U32 isp;
    U32 tsp;
    U32 texture;
    U32 at;

    v[0] = vertices[0];
    at = 0;
    v[1] = vertices[1];
    v[2] = vertices[2];
    isp = kmiDeviceExtension.isp;
    tsp = kmiDeviceExtension.tsp;
    texture = kmiDeviceExtension.texture;
    PACKET[at++] = isp;
    PACKET[at++] = tsp;
    PACKET[at++] = texture;

    PACKET[at++] = WORD(v[0]->pos[0]);
    PACKET[at++] = WORD(v[0]->pos[1]);
    PACKET[at++] = WORD(v[0]->pos[2]);
    at = kmiBGPlanePutColor(isp, at, v[0]->u.gray2.u);
    PACKET[at++] = PACK_GRAY(v[0]->u.gray2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_GRAY(v[0]->u.gray2.offset));

    PACKET[at++] = WORD(v[1]->pos[0]);
    PACKET[at++] = WORD(v[1]->pos[1]);
    PACKET[at++] = WORD(v[1]->pos[2]);
    at = kmiBGPlanePutColor(isp, at, v[1]->u.gray2.u);
    PACKET[at++] = PACK_GRAY(v[1]->u.gray2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_GRAY(v[1]->u.gray2.offset));

    PACKET[at++] = WORD(v[2]->pos[0]);
    PACKET[at++] = WORD(v[2]->pos[1]);
    PACKET[at++] = WORD(v[2]->pos[2]);
    at = kmiBGPlanePutColor(isp, at, v[2]->u.gray2.u);
    PACKET[at++] = PACK_GRAY(v[2]->u.gray2.base);
    at = kmiBGPlanePutWord(isp, at, PACK_GRAY(v[2]->u.gray2.offset));

    kmiDeviceExtension.packet_size = at * 4;
    kmiBGPlaneSetPCW(kmiBGPlaneCountWords(isp), 0, 0);
    kmiDeviceExtension.depth = WORD(v[0]->pos[2]);
    return 0;
}

/* kmiProcessVertex_15 */
int kmiProcessVertex_15(KmVertex **vertices)
{
    return 10;
}

/* kmiProcessVertex_16 */
int kmiProcessVertex_16(KmVertex **vertices)
{
    return 10;
}

/* kmiProcessVertex_17 */
int kmiProcessVertex_17(KmVertex **vertices)
{
    return 10;
}

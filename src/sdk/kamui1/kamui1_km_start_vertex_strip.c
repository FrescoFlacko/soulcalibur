/* @unit 8c22a000-8c22a220 @fill 00:00:0900 @poolalign 32 @shc 5.1r08 -speed */
/* Kamui vertex list writes: a strip's global parameter, a vertex and a user
   clip, each sent to its list through the store queues. Follows the Sonic
   Adventure decompilation's kmvtxlst_kamui_lib.c, checked against this ROM. */
typedef unsigned int U32;
typedef struct {
    U32 list_type;
    U32 global_size;
} ListState;
typedef struct {
    U32 **write;
    U32 *global_param;
    ListState *state;
} VertexBuffer;
extern U32 kmiLastVertexType;
extern U32 g_km_user_clip_header[8];
extern U32 g_km_user_clip_dummy_strip[16];
extern void kmiMemCopy8(void *to, const void *from, U32 size);
extern U32 kmGetCurrentVertexOffset(int list);
extern void _builtin_prefetch(void *);
#define QACR0 (*(volatile U32 *)0xff000038)
#define QACR1 (*(volatile U32 *)0xff00003c)
#define QUEUE_BASE 0xe0000000
#define QUEUE_MASK 0x03ffffff
#define SEND(desc, list, source, size)                       \
    do {                                                     \
        U32 *sq = (desc)->write[list];                       \
        U32 *from = (U32 *)(source);                         \
        QACR0 = (U32)sq >> 24;                               \
        QACR1 = (U32)sq >> 24;                               \
        sq = (U32 *)(((U32)sq & QUEUE_MASK) | QUEUE_BASE);   \
        kmiMemCopy8(sq, from, size);                        \
        _builtin_prefetch(sq);                               \
        if ((size) == 64) {                                  \
            _builtin_prefetch(sq + 8);                       \
        }                                                    \
        (desc)->write[list] += (size) >> 2;                  \
    } while (0)
#define SEND64(desc, list, source)                           \
    do {                                                     \
        U32 *sq = (desc)->write[list];                       \
        U32 *from = (U32 *)(source);                         \
        QACR0 = (U32)sq >> 24;                               \
        QACR1 = (U32)sq >> 24;                               \
        sq = (U32 *)(((U32)sq & QUEUE_MASK) | QUEUE_BASE);   \
        kmiMemCopy8(sq, from, 64);                          \
        _builtin_prefetch(sq);                               \
        _builtin_prefetch(sq + 8);                           \
        (desc)->write[list] += 64 >> 2;                      \
    } while (0)

int kmStartVertexStrip(VertexBuffer *desc)
{
    U32 list = desc->state->list_type;
    U32 size = desc->state->global_size;

    SEND(desc, list, desc->global_param, size);
    return 0;
}

int kmSetVertex(VertexBuffer *desc, void *vertex, U32 vertex_type, int size)
{
    U32 list;

    kmiLastVertexType = vertex_type;
    list = desc->state->list_type;
    SEND(desc, list, vertex, size);
    return 0;
}

int kmSetUserClipping(VertexBuffer *desc, int list, int x0, int y0, int x1, int y1)
{
    U32 clip[8];
    int i;

    if (kmGetCurrentVertexOffset(list) != 8) {
        U32 global = desc->global_param[0];
        U32 *header = g_km_user_clip_header;
        U32 control = 0x00830000;

        control &= global;
        if (list & 1) {
            header[0] = control | 0x81000040;
        } else {
            header[0] = control | 0xa0000000;
        }
        SEND(desc, list, g_km_user_clip_header, 32);
        for (i = 0; i < 2; i++) {
            SEND64(desc, list, g_km_user_clip_dummy_strip);
        }
    }
    clip[0] = 0x20000000;
    clip[4] = x0;
    clip[5] = y0;
    clip[6] = x1;
    clip[7] = y1;
    SEND(desc, list, clip, 32);
    return 0;
}

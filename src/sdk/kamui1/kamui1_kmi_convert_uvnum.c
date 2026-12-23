/* @unit 8c227120-8c228700 @fill 00:00:0900 @poolalign 32 @shc 5.1r08 -speed */
/* Kamui polygon headers: texture size codes, the global parameter and the
   header words of a vertex context. The structure follows the Sonic Adventure
   decompilation's kmvertex_kamui_lib.c, checked against this ROM. */
typedef unsigned int KMDWORD;
typedef int KMINT32;
typedef int KMBOOLEAN;
typedef float KMFLOAT;
typedef KMDWORD KMSTATUS;
typedef KMDWORD *PKMDWORD;
#define KMSTATUS_SUCCESS 0
#define NULL 0
typedef struct tagKMSURFACEDESC {
    KMDWORD SurfaceType;
    KMDWORD BitDepth;
    KMDWORD PixelFormat;
    union {
        KMDWORD USize;
        KMDWORD Width;
    } u0;
    union {
        KMDWORD VSize;
        KMDWORD Height;
    } u1;
    union {
        KMDWORD dwTextureSize;
        KMDWORD dwFrameBufferSize;
    } uSize;
    KMDWORD fSurfaceFlags;
    /* the surface's offset in video memory, not a CPU address. video memory has
     * two views. in the 64-bit view, its two halves alternate a long at a time;
     * in the 32-bit view, each half is contiguous. the texture allocators store
     * the offset in the 64-bit view, and kmiFBalloc and kmiFBallocEx store it
     * in the 32-bit view */
    PKMDWORD pSurface;
    PKMDWORD pVirtual;
    PKMDWORD pPhysical;
} KMSURFACEDESC, *PKMSURFACEDESC;
#define KM_SURFACEFLAGS_MIPMAPED 0x001
#define KM_SURFACEFLAGS_TWIDDLED 0x004
#define KM_SURFACEFLAGS_VQ 0x008
#define KM_SURFACEFLAGS_STRIDE 0x010
typedef struct tagKMVERTEXCONTEXT {
    KMDWORD RenderState;
    KMINT32 ParamType;
    KMINT32 ListType;
    KMINT32 ColorType;
    KMINT32 UVFormat;
    KMINT32 DepthMode;
    KMINT32 CullingMode;
    KMINT32 ScreenCoordination;
    KMINT32 ShadingMode;
    KMINT32 SelectModifier;
    KMBOOLEAN bZWriteDisable;
    KMINT32 SRCBlendingMode;
    KMINT32 DSTBlendingMode;
    KMBOOLEAN bSRCSel;
    KMBOOLEAN bDSTSel;
    KMINT32 FogMode;
    KMBOOLEAN bUseSpecular;
    KMBOOLEAN bUseAlpha;
    KMBOOLEAN bIgnoreTextureAlpha;
    KMINT32 ClampUV;
    KMINT32 FlipUV;
    KMINT32 FilterMode;
    KMBOOLEAN bSuperSample;
    KMDWORD MipMapAdjust;
    KMINT32 TextureShadingMode;
    KMBOOLEAN bColorClamp;
    KMDWORD PaletteBank;
    PKMSURFACEDESC pTextureSurfaceDesc;
    KMFLOAT fFaceColorAlpha;
    KMFLOAT fFaceColorRed;
    KMFLOAT fFaceColorGreen;
    KMFLOAT fFaceColorBlue;
    KMFLOAT fOffsetColorAlpha;
    KMFLOAT fOffsetColorRed;
    KMFLOAT fOffsetColorGreen;
    KMFLOAT fOffsetColorBlue;
    KMDWORD GLOBALPARAMBUFFER;
    KMDWORD ISPPARAMBUFFER;
    KMDWORD TSPPARAMBUFFER;
    KMDWORD TexturePARAMBUFFER;
    KMDWORD ModifierInstruction;
    KMFLOAT fBoundingBoxXmin;
    KMFLOAT fBoundingBoxYmin;
    KMFLOAT fBoundingBoxXmax;
    KMFLOAT fBoundingBoxYmax;
    KMBOOLEAN bDCalcExact;
    KMINT32 StripLength;
    KMINT32 UserClipMode;
} KMVERTEXCONTEXT, *PKMVERTEXCONTEXT, **PPKMVERTEXCONTEXT;
#define KM_DEPTHMODE 0x00000001
#define KM_CULLINGMODE 0x00000002
#define KM_SHADINGMODE 0x00000008
#define KM_MODIFIER 0x00000010
#define KM_ZWRITEDISABLE 0x00000020
#define KM_SRCBLENDINGMODE 0x00000040
#define KM_DSTBLENDINGMODE 0x00000080
#define KM_FOGMODE 0x00000100
#define KM_USESPECULAR 0x00000200
#define KM_USEALPHA 0x00000400
#define KM_IGNORETEXTUREALPHA 0x00000800
#define KM_CLAMPUV 0x00001000
#define KM_FLIPUV 0x00002000
#define KM_FILTERMODE 0x00004000
#define KM_SUPERSAMPLE 0x00008000
#define KM_MIPMAPDADJUST 0x00010000
#define KM_TEXTURESHADINGMODE 0x00020000
#define KM_COLORCLAMP 0x00040000
#define KM_PARAMTYPE 0x00100000
#define KM_LISTTYPE 0x00200000
#define KM_COLORTYPE 0x00400000
#define KM_UVFORMAT 0x00800000
#define KM_SRCSELECT 0x01000000
#define KM_DSTSELECT 0x02000000
#define KM_DCALCEXACT 0x04000000
#define KM_STRIPLENGTH 0x08000000
#define KM_USERCLIPMODE 0x10000000
#define KM_BOTHINVSRCALPHA 0
#define KM_BOTHSRCALPHA 1
#define KM_DESTALPHA 2
#define KM_DESTCOLOR 3
#define KM_INVDESTALPHA 4
#define KM_INVDESTCOLOR 5
#define KM_INVSRCALPHA 6
#define KM_INVSRCCOLOR 7
#define KM_SRCALPHA 8
#define KM_SRCCOLOR 9
#define KM_ONE 10
#define KM_ZERO 11
#define KM_POLYGON 0
#define KM_MODIFIERVOLUME 1
#define KM_SPRITE 2
#define KM_MIPMAP_D_ADJUST_1_00 4
#define KM_MODIFIER_INCLUDE_LAST_POLY (1 << 29)
#define KM_MODIFIER_EXCLUDE_LAST_POLY (2 << 29)
#define TEX_VQ 0x40000000
#define TEX_FORMAT 0x38000000
#define TEX_NOT_TWIDDLED 0x04000000
#define TEX_STRIDE 0x02000000
/* a palettized texture's palette bank, bits 21 to 26, which counts banks of 16
 * colors. the field covers the TEX_NOT_TWIDDLED and TEX_STRIDE bits, which only
 * the other formats use */
#define TEX_PALETTE 0x07e00000
#define TEX_PALETTE_SHIFT 21
/* the texture's offset in video memory, divided by 8 */
#define TEX_ADDRESS 0x001fffff
/* the field of a polygon header's TSP word, bits 0 to 2, that holds the size
 * code of a texture's height. the width's code takes bits 3 to 5 */
#define TSP_V_SIZE 0x00000007
#define KM_PIXELFORMAT_PALETTIZED_4BPP 0x28000000
#define KM_PIXELFORMAT_PALETTIZED_8BPP 0x30000000
/* the bits of a polygon header's four words, as the tile accelerator reads
 * them. PCW_ marks the parameter control word's bits, ISP_ the ISP word's,
 * TSP_ the TSP word's and TEX_ the texture word's. kamui.h holds TSP_V_SIZE
 * and the TEX_ fields that other sources share */
#define PCW_POLYGON 0x80000000
#define PCW_SPRITE 0xa0000000
#define PCW_TYPE 0xe0000000
#define PCW_SPRITE_BIT 0x20000000
#define PCW_LIST 0x07000000
#define PCW_MODIFIER_LIST 0x01000000
#define PCW_GROUP 0x00800000
#define PCW_STRIP 0x000c0000
#define PCW_CLIP 0x00030000
#define PCW_SHADOW 0x00000080
#define PCW_VOLUMES 0x00000040
#define PCW_COLOR 0x00000030
#define PCW_COLOR_HIGH 0x00000020
#define PCW_COLOR_LOW 0x00000010
#define PCW_TEXTURE 0x00000008
#define PCW_OFFSET 0x00000004
#define PCW_GOURAUD 0x00000002
#define PCW_UV16 0x00000001
#define PCW_KEPT 0xe78f00ff
#define ISP_DEPTH 0xe0000000
#define ISP_CULL 0x18000000
#define ISP_NO_WRITE 0x04000000
#define ISP_TEXTURE 0x02000000
#define ISP_OFFSET 0x01000000
#define ISP_GOURAUD 0x00800000
#define ISP_UV16 0x00400000
#define ISP_EXACT_D 0x00100000
#define ISP_KEPT 0xffd00000
#define TSP_SRC 0xe0000000
#define TSP_DST 0x1c000000
#define TSP_SRC_SELECT 0x02000000
#define TSP_DST_SELECT 0x01000000
#define TSP_FOG 0x00c00000
#define TSP_COLOR_CLAMP 0x00200000
#define TSP_ALPHA 0x00100000
#define TSP_IGNORE_ALPHA 0x00080000
#define TSP_FLIP 0x00060000
#define TSP_CLAMP 0x00018000
#define TSP_FILTER 0x00006000
#define TSP_SUPERSAMPLE 0x00001000
#define TSP_MIPMAP_D 0x00000f00
#define TSP_SHADING 0x000000c0
#define TSP_U_SIZE 0x00000038
/* the blend factors of the TSP word's two 3-bit fields. SRC(factor) shifts a
 * factor into the source's field, and DST(factor) into the destination's. in
 * the source's field, BLEND_OTHER_COLOR is the destination color. in the
 * destination's field, it is the source color */
#define BLEND_ZERO 0
#define BLEND_ONE 1
#define BLEND_OTHER_COLOR 2
#define BLEND_INV_OTHER_COLOR 3
#define BLEND_SRC_ALPHA 4
#define BLEND_INV_SRC_ALPHA 5
#define BLEND_DST_ALPHA 6
#define BLEND_INV_DST_ALPHA 7
#define SRC(factor) ((KMDWORD)(factor) << 29)
#define DST(factor) ((KMDWORD)(factor) << 26)
#define TEX_MIPMAP 0x80000000
/* the ListType bit of the two modifier volume lists, KM_OPAQUE_MODIFIER and
 * KM_TRANS_MODIFIER */
#define LIST_MODIFIER 1
#define MODIFIER_LAST                                                          \
    (KM_MODIFIER_INCLUDE_LAST_POLY | KM_MODIFIER_EXCLUDE_LAST_POLY)
/* a polygon header's type, which sets the words it holds after its first
 * four. HEADER_WORD_CASES writes them for each type up to HEADER_SPRITE. a
 * header in a modifier list, HEADER_MODIFIER or HEADER_MODIFIER_SPRITE, takes
 * the modifier volume's layout */
enum header_type {
    HEADER_PLAIN = 0,
    HEADER_INTENSITY = 1,
    HEADER_INTENSITY_OFFSET = 2,
    HEADER_TWO_VOLUMES = 3,
    HEADER_TWO_VOLUMES_INTENSITY = 4,
    HEADER_SPRITE = 16,
    HEADER_MODIFIER = 32,
    HEADER_MODIFIER_SPRITE = 255 /* a sprite in a modifier list */
};
struct header_volume {
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD reserved_0c;
    KMFLOAT face_alpha;
    KMFLOAT face_red;
    KMFLOAT face_green;
    KMFLOAT face_blue;
    KMFLOAT offset_alpha;
    KMFLOAT offset_red;
    KMFLOAT offset_green;
    KMFLOAT offset_blue;
};
/* a polygon header as Kamui keeps it: the control word, three words nothing
 * uses, then two volumes. a header with two volumes takes volume[1]'s TSP and
 * texture words and face color for its second. a modifier list's header takes
 * volume[1].isp as its instruction word */
struct polygon_header {
    KMDWORD control;
    KMDWORD unused_04[3];
    struct header_volume volume[2];
};
typedef struct {
    KMDWORD ListType;
    KMDWORD GlobalParamSize; /* bytes in each polygon's global parameter */
} KMCURRENTLISTSTATE;
extern KMDWORD g_kamui_shadow_mode;                /* 0 while cheap shadows are on */
extern KMDWORD kmiGlobalWork[16];            /* the global parameter */
extern enum header_type k_kmi_header_types[64];   /* header types by control bits */
extern struct polygon_header kmiCurrentHeader;  /* the current header */
extern KMDWORD kmiCurrentHeaderType;                /* the current header's type */
extern KMCURRENTLISTSTATE kmiCurrentListState;
extern KMDWORD kmiCurrentListType;                /* the current list type */
extern volatile KMDWORD kmiStripLength;       /* default strip length */
#define KM_OPAQUE_POLYGON 0
#define SHADOW_ON 0x100
#define SHADOW_SCALE 0x074
/* the first four words of the global parameter */
struct header_words {
    KMDWORD control;
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
};
#define HEADER ((struct header_words *)kmiGlobalWork)
extern KMDWORD kmiGlobalNum;                /* words kmiPutGlobalParam copies */
extern PKMDWORD *kmiCurrentVertexBuff;              /* write pointers of the current bank */
extern PKMDWORD *kmiDstVertexBuffer;              /* where the last parameter went */
extern void kmiMemCopy8(PKMDWORD dst, PKMDWORD src, KMDWORD bytes);
extern void kmiWriteRegister(KMDWORD reg, KMDWORD value);
/* f's bits as a KMDWORD. the tile accelerator takes a color channel as a
 * float */
#define FLOAT_WORD(f) (*(KMDWORD *)&(f))
/* f, a color channel from 0 to 1, as a byte: f times 255, truncated */
#define CHANNEL(f) ((KMDWORD)(KMINT32)((f) * 255.0F))
#define HEADER_TYPE(control)                                                   \
    k_kmi_header_types[((control) & PCW_SPRITE_BIT) >> 24 |                          \
                 ((control) & PCW_MODIFIER_LIST) >> 20 |                       \
                 ((control) & PCW_VOLUMES) >> 3 |                              \
                 ((control) & PCW_COLOR_HIGH) >> 3 |                           \
                 ((control) & PCW_COLOR_LOW) >> 3 |                            \
                 ((control) & PCW_OFFSET) >> 2]
/* write volume's face or offset color at out: alpha, red, green and blue, a
 * word each */
#define PUT_COLOR(out, volume, color)                                          \
    *(out)++ = FLOAT_WORD((volume).color##_alpha);                             \
    *(out)++ = FLOAT_WORD((volume).color##_red);                               \
    *(out)++ = FLOAT_WORD((volume).color##_green);                             \
    *(out)++ = FLOAT_WORD((volume).color##_blue)
/* volume's face or offset color in one word, a byte a channel, alpha
 * highest */
#define PACKED(volume, color)                                                  \
    (CHANNEL((volume).color##_alpha) << 24 |                                   \
     CHANNEL((volume).color##_red) << 16 |                                     \
     CHANNEL((volume).color##_green) << 8 | CHANNEL((volume).color##_blue))
#define HEADER_WORD_CASES(out)                                                 \
    case HEADER_PLAIN:                                                         \
        (out) += 4;                                                            \
        break;                                                                 \
    case HEADER_INTENSITY:                                                     \
        PUT_COLOR(out, kmiCurrentHeader.volume[0], face);                        \
        break;                                                                 \
    case HEADER_INTENSITY_OFFSET:                                              \
        (out) += 4;                                                            \
        PUT_COLOR(out, kmiCurrentHeader.volume[0], face);                        \
        PUT_COLOR(out, kmiCurrentHeader.volume[0], offset);                      \
        break;                                                                 \
    case HEADER_TWO_VOLUMES:                                                   \
        *(out)++ = kmiCurrentHeader.volume[1].tsp;                               \
        *(out)++ = kmiCurrentHeader.volume[1].texture;                           \
        (out) += 2;                                                            \
        break;                                                                 \
    case HEADER_TWO_VOLUMES_INTENSITY:                                         \
        *(out)++ = kmiCurrentHeader.volume[1].tsp;                               \
        *(out)++ = kmiCurrentHeader.volume[1].texture;                           \
        (out) += 2;                                                            \
        PUT_COLOR(out, kmiCurrentHeader.volume[0], face);                        \
        PUT_COLOR(out, kmiCurrentHeader.volume[1], face);                        \
        break;                                                                 \
    case HEADER_SPRITE:                                                        \
        *(out)++ = PACKED(kmiCurrentHeader.volume[0], face);                     \
        *(out)++ = PACKED(kmiCurrentHeader.volume[0], offset);                   \
        (out) += 2;                                                            \
        break
#define CREATE_GLOBAL_PARAMETER(out, start)                                    \
    (out) = (start) = kmiGlobalWork;                                  \
    kmiCurrentHeaderType = HEADER_TYPE(kmiCurrentHeader.control);                 \
    *(out)++ = kmiCurrentHeader.control;                                         \
    kmiCurrentListType = (kmiCurrentHeader.control & PCW_LIST) >> 24;            \
    if (!(kmiCurrentListType & LIST_MODIFIER)) {                               \
        *(out)++ = kmiCurrentHeader.volume[0].isp;                               \
        *(out)++ = kmiCurrentHeader.volume[0].tsp;                               \
        *(out)++ = kmiCurrentHeader.volume[0].texture;                           \
        switch (kmiCurrentHeaderType) {                                         \
            HEADER_WORD_CASES(out);                                            \
        }                                                                      \
    } else {                                                                   \
        *(out)++ = kmiCurrentHeader.volume[1].isp;                               \
        (out) += 6;                                                            \
    }                                                                          \
    kmiCurrentListState.ListType = kmiCurrentListType;                         \
    kmiCurrentListState.GlobalParamSize = (char *)(out) - (char *)(start)

KMDWORD kmiConvertUVnum(KMDWORD size)
{
    if (size == 8) {
        size = 0;
    } else if (size == 16) {
        size = 1;
    } else if (size == 32) {
        size = 2;
    } else if (size == 64) {
        size = 3;
    } else if (size == 128) {
        size = 4;
    } else if (size == 256) {
        size = 5;
    } else if (size == 512) {
        size = 6;
    } else if (size == 1024) {
        size = 7;
    }
    return size;
}

void kmiCreateGlobalParameter(void)
{
    register KMDWORD *out;
    KMDWORD *start;

    CREATE_GLOBAL_PARAMETER(out, start);
}

typedef struct { KMDWORD entry[4]; } FilterCodesTable;
extern const FilterCodesTable k_km_vertex_filter_codes;

KMSTATUS kmProcessVertexRenderState(PKMVERTEXCONTEXT pVertexContext)
{
    KMDWORD value;
    KMDWORD changes;
    KMDWORD isp = pVertexContext->ISPPARAMBUFFER;
    KMDWORD tsp = pVertexContext->TSPPARAMBUFFER;
    KMDWORD texture = pVertexContext->TexturePARAMBUFFER;
    KMDWORD control = pVertexContext->GLOBALPARAMBUFFER;
    /* the TSP word's filter code for each FilterMode */
    KMDWORD filter_codes[4];
    *(FilterCodesTable *)filter_codes = k_km_vertex_filter_codes;

    changes = pVertexContext->RenderState;

    if (changes & KM_DEPTHMODE) {
        isp = (isp & ~ISP_DEPTH) | ((KMDWORD)pVertexContext->DepthMode << 29);
    }
    if (changes & KM_CULLINGMODE) {
        isp = (isp & ~ISP_CULL) | ((KMDWORD)pVertexContext->CullingMode << 27);
    }
    if (changes & KM_ZWRITEDISABLE) {
        if (pVertexContext->bZWriteDisable) {
            isp = isp | ISP_NO_WRITE;
        } else {
            isp = isp & ~ISP_NO_WRITE;
        }
    }
    if (changes & KM_SHADINGMODE) {
        isp = (isp & ~ISP_TEXTURE) |
              (((KMDWORD)pVertexContext->ShadingMode >> 1) << 25);
    }
    if (changes & KM_USESPECULAR) {
        isp = (isp & ~ISP_OFFSET) | (pVertexContext->bUseSpecular << 24);
    }
    if (changes & KM_SHADINGMODE) {
        isp = (isp & ~ISP_GOURAUD) |
              (((KMDWORD)pVertexContext->ShadingMode & 1) << 23);
    }
    if (changes & KM_UVFORMAT) {
        isp = (isp & ~ISP_UV16) | ((KMDWORD)pVertexContext->UVFormat << 22);
    }
    if (changes & KM_DCALCEXACT) {
        if (pVertexContext->bDCalcExact) {
            isp = isp | ISP_EXACT_D;
        } else {
            isp = isp & ~ISP_EXACT_D;
        }
    }

    if (changes & KM_SRCBLENDINGMODE) {
        switch (pVertexContext->SRCBlendingMode) {
        case KM_BOTHINVSRCALPHA:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_INV_SRC_ALPHA);
            tsp = (tsp & ~TSP_DST) | DST(BLEND_SRC_ALPHA);
            break;
        case KM_BOTHSRCALPHA:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_SRC_ALPHA);
            tsp = (tsp & ~TSP_DST) | DST(BLEND_INV_SRC_ALPHA);
            break;
        case KM_DESTALPHA:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_DST_ALPHA);
            break;
        case KM_DESTCOLOR:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_OTHER_COLOR);
            break;
        case KM_INVDESTALPHA:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_INV_DST_ALPHA);
            break;
        case KM_INVDESTCOLOR:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_INV_OTHER_COLOR);
            break;
        case KM_INVSRCALPHA:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_INV_SRC_ALPHA);
            break;
        case KM_SRCALPHA:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_SRC_ALPHA);
            break;
        case KM_ONE:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_ONE);
            break;
        case KM_ZERO:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_ZERO);
            break;
        }
    }
    if (changes & KM_DSTBLENDINGMODE) {
        switch (pVertexContext->DSTBlendingMode) {
        case KM_BOTHINVSRCALPHA:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_INV_SRC_ALPHA);
            tsp = (tsp & ~TSP_DST) | DST(BLEND_SRC_ALPHA);
            break;
        case KM_BOTHSRCALPHA:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_SRC_ALPHA);
            tsp = (tsp & ~TSP_DST) | DST(BLEND_INV_SRC_ALPHA);
            break;
        case KM_DESTALPHA:
            tsp = (tsp & ~TSP_DST) | DST(BLEND_DST_ALPHA);
            break;
        case KM_INVDESTALPHA:
            tsp = (tsp & ~TSP_DST) | DST(BLEND_INV_DST_ALPHA);
            break;
        case KM_INVSRCALPHA:
            tsp = (tsp & ~TSP_DST) | DST(BLEND_INV_SRC_ALPHA);
            break;
        case KM_INVSRCCOLOR:
            tsp = (tsp & ~TSP_DST) | DST(BLEND_INV_OTHER_COLOR);
            break;
        case KM_SRCALPHA:
            tsp = (tsp & ~TSP_DST) | DST(BLEND_SRC_ALPHA);
            break;
        case KM_SRCCOLOR:
            tsp = (tsp & ~TSP_DST) | DST(BLEND_OTHER_COLOR);
            break;
        case KM_ONE:
            tsp = (tsp & ~TSP_DST) | DST(BLEND_ONE);
            break;
        case KM_ZERO:
            tsp = (tsp & ~TSP_DST) | DST(BLEND_ZERO);
            break;
        }
    }
    if (changes & KM_SRCSELECT) {
        if (pVertexContext->bSRCSel) {
            tsp = tsp | TSP_SRC_SELECT;
        } else {
            tsp = tsp & ~TSP_SRC_SELECT;
        }
    }
    if (changes & KM_DSTSELECT) {
        if (pVertexContext->bDSTSel) {
            tsp = tsp | TSP_DST_SELECT;
        } else {
            tsp = tsp & ~TSP_DST_SELECT;
        }
    }
    if (changes & KM_FOGMODE) {
        value = pVertexContext->FogMode;
        value &= 3;
        tsp = (tsp & ~TSP_FOG) | (value << 22);
    }
    if (changes & KM_COLORCLAMP) {
        if (pVertexContext->bColorClamp) {
            tsp = tsp | TSP_COLOR_CLAMP;
        } else {
            tsp = tsp & ~TSP_COLOR_CLAMP;
        }
    }
    if (changes & KM_USEALPHA) {
        if (pVertexContext->bUseAlpha) {
            tsp = tsp | TSP_ALPHA;
        } else {
            tsp = tsp & ~TSP_ALPHA;
        }
    }
    if (changes & KM_IGNORETEXTUREALPHA) {
        if (pVertexContext->bIgnoreTextureAlpha) {
            tsp = tsp | TSP_IGNORE_ALPHA;
        } else {
            tsp = tsp & ~TSP_IGNORE_ALPHA;
        }
    }
    if (changes & KM_CLAMPUV) {
        tsp = (tsp & ~TSP_CLAMP) | ((KMDWORD)pVertexContext->ClampUV << 15);
    }
    if (changes & KM_FLIPUV) {
        tsp = (tsp & ~TSP_FLIP) | (pVertexContext->FlipUV << 17);
    }
    if (changes & KM_FILTERMODE) {
        value = pVertexContext->FilterMode;
        value = filter_codes[value];
        tsp = (tsp & ~TSP_FILTER) | (value << 13);
    }
    if (changes & KM_SUPERSAMPLE) {
        if (pVertexContext->bSuperSample) {
            tsp = tsp | TSP_SUPERSAMPLE;
        } else {
            tsp = tsp & ~TSP_SUPERSAMPLE;
        }
    }
    if (changes & KM_MIPMAPDADJUST) {
        /* a MipMapAdjust whose low four bits are 0 is taken as
         * KM_MIPMAP_D_ADJUST_1_00 */
        value = pVertexContext->MipMapAdjust & 15;
        if (value == 0) {
            value = KM_MIPMAP_D_ADJUST_1_00;
        }
        tsp = (tsp & ~TSP_MIPMAP_D) | (value << 8);
    }
    if (changes & KM_TEXTURESHADINGMODE) {
        value = (pVertexContext->TextureShadingMode & 3) << 6;
        tsp = (tsp & ~TSP_SHADING) | value;
    }
    if ((pVertexContext->ShadingMode >> 1) == 1 &&
        pVertexContext->pTextureSurfaceDesc != NULL) {
        value = (tsp & ~TSP_U_SIZE) |
                (kmiConvertUVnum(pVertexContext->pTextureSurfaceDesc->u0.Width)
                 << 3);
        tsp = (value & ~TSP_V_SIZE) |
              kmiConvertUVnum(pVertexContext->pTextureSurfaceDesc->u1.Height);
    }

    if ((pVertexContext->ShadingMode >> 1) == 1 &&
        pVertexContext->pTextureSurfaceDesc != NULL) {
        texture = (texture & ~TEX_MIPMAP) |
                  ((pVertexContext->pTextureSurfaceDesc->fSurfaceFlags &
                    KM_SURFACEFLAGS_MIPMAPED)
                   << 31);
        texture = (texture & ~TEX_VQ) |
                  ((pVertexContext->pTextureSurfaceDesc->fSurfaceFlags &
                    KM_SURFACEFLAGS_VQ)
                   << 27);
        texture =
            (texture & ~TEX_FORMAT) |
            (pVertexContext->pTextureSurfaceDesc->PixelFormat & TEX_FORMAT);
        if ((texture & TEX_FORMAT) == KM_PIXELFORMAT_PALETTIZED_4BPP ||
            (texture & TEX_FORMAT) == KM_PIXELFORMAT_PALETTIZED_8BPP) {
            texture = (texture & ~TEX_PALETTE) |
                      ((pVertexContext->PaletteBank & 63) << TEX_PALETTE_SHIFT);
        } else {
            texture = (texture & ~TEX_NOT_TWIDDLED) |
                      ((~(pVertexContext->pTextureSurfaceDesc->fSurfaceFlags &
                          KM_SURFACEFLAGS_TWIDDLED) &
                        KM_SURFACEFLAGS_TWIDDLED)
                       << 24);
            texture = (texture & ~TEX_STRIDE) |
                      ((pVertexContext->pTextureSurfaceDesc->fSurfaceFlags &
                        KM_SURFACEFLAGS_STRIDE)
                       << 21);
        }
        texture = (texture & ~TEX_ADDRESS) |
                  ((KMDWORD)pVertexContext->pTextureSurfaceDesc->pSurface >> 3);
    }

    if (changes & KM_PARAMTYPE) {
        value = pVertexContext->ParamType;
        if (value == KM_POLYGON) {
            control = (control & ~PCW_TYPE) | PCW_POLYGON;
        }
        if (value == KM_MODIFIERVOLUME) {
            control = (control & ~PCW_TYPE) | PCW_POLYGON;
        }
        if (value == KM_SPRITE) {
            control = (control & ~PCW_TYPE) | PCW_SPRITE;
        }
    }
    if (changes & KM_LISTTYPE) {
        control = (control & ~PCW_LIST) | (pVertexContext->ListType << 24);
    }
    control = control | PCW_GROUP;
    if (changes & KM_STRIPLENGTH) {
        control = (control & ~PCW_STRIP) | (pVertexContext->StripLength << 18);
    } else {
        control =
            (control & ~PCW_STRIP) | (kmiStripLength << 18);
    }
    if (changes & KM_USERCLIPMODE) {
        control = (control & ~PCW_CLIP) | (pVertexContext->UserClipMode << 16);
    }
    /* every call clears PCW_SHADOW and PCW_VOLUMES. a modifier volume's last
     * polygon, in a modifier list, then sets PCW_VOLUMES */
    if ((pVertexContext->ModifierInstruction & MODIFIER_LAST) &&
        (pVertexContext->ListType & LIST_MODIFIER)) {
        control = (control & ~(PCW_SHADOW | PCW_VOLUMES)) | PCW_VOLUMES;
    } else {
        control = control & ~(PCW_SHADOW | PCW_VOLUMES);
    }
    /* a polygon a modifier volume touches, SelectModifier odd, sets PCW_SHADOW
     * and sets PCW_VOLUMES to two_volumes */
    if (changes & KM_MODIFIER) {
        if (pVertexContext->SelectModifier & 1) {
            control = (control & ~PCW_SHADOW) |
                      ((KMDWORD)pVertexContext->SelectModifier << 7);
            control = (control & ~PCW_VOLUMES) | (g_kamui_shadow_mode << 6);
        }
    }
    if (changes & KM_COLORTYPE) {
        control = (control & ~PCW_COLOR) | (pVertexContext->ColorType << 4);
    }
    if (changes & KM_SHADINGMODE) {
        control = (control & ~PCW_TEXTURE) |
                  (((KMDWORD)pVertexContext->ShadingMode >> 1) << 3);
    }
    if (changes & KM_SHADINGMODE) {
        control = (control & ~PCW_GOURAUD) |
                  (((KMDWORD)pVertexContext->ShadingMode & 1) << 1);
    }
    if (changes & KM_USESPECULAR) {
        if (pVertexContext->bUseSpecular) {
            control |= PCW_OFFSET;
        } else {
            control &= ~PCW_OFFSET;
        }
    }
    if (changes & KM_UVFORMAT) {
        control = (control & ~PCW_UV16) | pVertexContext->UVFormat;
    }

    value = control & PCW_KEPT;
    pVertexContext->ISPPARAMBUFFER = isp & ISP_KEPT;
    pVertexContext->TSPPARAMBUFFER = tsp;
    pVertexContext->TexturePARAMBUFFER = texture;
    pVertexContext->GLOBALPARAMBUFFER = value;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetVertexRenderState(PKMVERTEXCONTEXT pVertexContext)
{

    register KMDWORD *out;
    KMDWORD *start;

    kmiCurrentHeader.control = pVertexContext->GLOBALPARAMBUFFER;
    kmiCurrentHeader.volume[0].isp = pVertexContext->ISPPARAMBUFFER;
    kmiCurrentHeader.volume[0].tsp = pVertexContext->TSPPARAMBUFFER;
    if (((kmiCurrentHeader.control >> 24) & (PCW_LIST >> 24)) ==
        KM_OPAQUE_POLYGON) {
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~(TSP_SRC | TSP_DST)) |
            (SRC(BLEND_ONE) | DST(BLEND_ZERO));
    }
    kmiCurrentHeader.volume[0].texture = pVertexContext->TexturePARAMBUFFER;
    kmiCurrentHeader.volume[0].face_alpha = pVertexContext->fFaceColorAlpha;
    kmiCurrentHeader.volume[0].face_red = pVertexContext->fFaceColorRed;
    kmiCurrentHeader.volume[0].face_green = pVertexContext->fFaceColorGreen;
    kmiCurrentHeader.volume[0].face_blue = pVertexContext->fFaceColorBlue;
    kmiCurrentHeader.volume[0].offset_alpha = pVertexContext->fOffsetColorAlpha;
    kmiCurrentHeader.volume[0].offset_red = pVertexContext->fOffsetColorRed;
    kmiCurrentHeader.volume[0].offset_green = pVertexContext->fOffsetColorGreen;
    kmiCurrentHeader.volume[0].offset_blue = pVertexContext->fOffsetColorBlue;
    kmiCurrentHeader.volume[1].isp = pVertexContext->ModifierInstruction;

    CREATE_GLOBAL_PARAMETER(out, start);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetModifierRenderState(PKMVERTEXCONTEXT pVertexContext)
{
    KMDWORD *out;
    KMDWORD *start;

    kmiCurrentHeader.volume[1].tsp = pVertexContext->TSPPARAMBUFFER;
    kmiCurrentHeader.volume[1].texture = pVertexContext->TexturePARAMBUFFER;
    kmiCurrentHeader.volume[1].face_alpha = pVertexContext->fFaceColorAlpha;
    kmiCurrentHeader.volume[1].face_red = pVertexContext->fFaceColorRed;
    kmiCurrentHeader.volume[1].face_green = pVertexContext->fFaceColorGreen;
    kmiCurrentHeader.volume[1].face_blue = pVertexContext->fFaceColorBlue;

    start = kmiGlobalWork;
    out = start;
    kmiCurrentHeaderType = HEADER_TYPE(kmiCurrentHeader.control);
    *out++ = kmiCurrentHeader.control;
    kmiCurrentListType = (kmiCurrentHeader.control & PCW_LIST) >> 24;
    if (!(kmiCurrentListType & LIST_MODIFIER)) {
        *out++ = kmiCurrentHeader.volume[0].isp;
        *out++ = kmiCurrentHeader.volume[0].tsp;
        *out++ = kmiCurrentHeader.volume[0].texture;
        switch (kmiCurrentHeaderType) {
            HEADER_WORD_CASES(out);

        default:
            break;
        }
    } else {

        *out++ = kmiCurrentHeader.volume[1].isp;
        out += 6;
    }
    kmiCurrentListState.ListType = kmiCurrentListType;
    kmiCurrentListState.GlobalParamSize = (char *)out - (char *)start;
    return KMSTATUS_SUCCESS;
}

/* kmSetStripLength */
KMSTATUS kmSetStripLength(KMINT32 StripLength)
{
    kmiStripLength = StripLength;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetCheapShadowMode(KMINT32 nIntensity)
{
    KMDWORD value;

    if (nIntensity < 0) {
        g_kamui_shadow_mode = 1;
    } else {
        g_kamui_shadow_mode = 0;
    }
    value = ((1 - g_kamui_shadow_mode) * SHADOW_ON) | (unsigned char)nIntensity;
    kmiWriteRegister(SHADOW_SCALE, value);
    return KMSTATUS_SUCCESS;
}

PKMDWORD *kmiPutGlobalParam(void)
{
    kmiDstVertexBuffer = kmiCurrentVertexBuff + kmiCurrentListType;
    kmiMemCopy8(*kmiDstVertexBuffer, kmiGlobalWork,
                kmiGlobalNum * 4);
    *kmiDstVertexBuffer += kmiGlobalNum;
    return kmiDstVertexBuffer;
}

/* kmChangeContextColorType */
KMSTATUS kmChangeContextColorType(KMINT32 Color)
{
    kmiCurrentHeader.control =
        (kmiCurrentHeader.control & ~PCW_COLOR) | (Color << 4);

    HEADER->control = kmiCurrentHeader.control;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextDepthMode(KMINT32 DepthMode)
{
    kmiCurrentHeader.volume[0].isp =
        (kmiCurrentHeader.volume[0].isp & ~ISP_DEPTH) | (DepthMode << 29);

    HEADER->isp = kmiCurrentHeader.volume[0].isp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextCullingMode(KMINT32 CullingMode)
{
    kmiCurrentHeader.volume[0].isp =
        (kmiCurrentHeader.volume[0].isp & ~ISP_CULL) | (CullingMode << 27);

    HEADER->isp = kmiCurrentHeader.volume[0].isp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextZWriteDisable(KMBOOLEAN fZWriteDisable)
{
    if (fZWriteDisable) {
        kmiCurrentHeader.volume[0].isp =
            kmiCurrentHeader.volume[0].isp | ISP_NO_WRITE;
    } else {
        kmiCurrentHeader.volume[0].isp =
            kmiCurrentHeader.volume[0].isp & ~ISP_NO_WRITE;
    }

    HEADER->isp = kmiCurrentHeader.volume[0].isp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextSRCBlendMode(KMINT32 SRCBlend)
{
    switch (SRCBlend) {
    case KM_BOTHINVSRCALPHA:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_SRC) |
            SRC(BLEND_INV_SRC_ALPHA);
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_DST) | DST(BLEND_SRC_ALPHA);
        break;
    case KM_BOTHSRCALPHA:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_SRC) | SRC(BLEND_SRC_ALPHA);
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_DST) |
            DST(BLEND_INV_SRC_ALPHA);
        break;
    case KM_DESTALPHA:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_SRC) | SRC(BLEND_DST_ALPHA);
        break;
    case KM_DESTCOLOR:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_SRC) | SRC(BLEND_OTHER_COLOR);
        break;
    case KM_INVDESTALPHA:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_SRC) |
            SRC(BLEND_INV_DST_ALPHA);
        break;
    case KM_INVDESTCOLOR:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_SRC) |
            SRC(BLEND_INV_OTHER_COLOR);
        break;
    case KM_INVSRCALPHA:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_SRC) |
            SRC(BLEND_INV_SRC_ALPHA);
        break;
    case KM_SRCALPHA:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_SRC) | SRC(BLEND_SRC_ALPHA);
        break;
    case KM_ONE:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_SRC) | SRC(BLEND_ONE);
        break;
    case KM_ZERO:
        kmiCurrentHeader.volume[0].tsp = kmiCurrentHeader.volume[0].tsp & ~TSP_SRC;
        break;
    default:
        break;
    }

    HEADER->tsp = kmiCurrentHeader.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextDSTBlendMode(KMINT32 DSTBlend)
{
    switch (DSTBlend) {
    case KM_BOTHINVSRCALPHA:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_SRC) |
            SRC(BLEND_INV_SRC_ALPHA);
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_DST) | DST(BLEND_SRC_ALPHA);
        break;
    case KM_BOTHSRCALPHA:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_SRC) | SRC(BLEND_SRC_ALPHA);
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_DST) |
            DST(BLEND_INV_SRC_ALPHA);
        break;
    case KM_DESTALPHA:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_DST) | DST(BLEND_DST_ALPHA);
        break;
    case KM_INVDESTALPHA:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_DST) |
            DST(BLEND_INV_DST_ALPHA);
        break;
    case KM_INVSRCALPHA:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_DST) |
            DST(BLEND_INV_SRC_ALPHA);
        break;
    case KM_INVSRCCOLOR:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_DST) |
            DST(BLEND_INV_OTHER_COLOR);
        break;
    case KM_SRCALPHA:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_DST) | DST(BLEND_SRC_ALPHA);
        break;
    case KM_SRCCOLOR:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_DST) | DST(BLEND_OTHER_COLOR);
        break;
    case KM_ONE:
        kmiCurrentHeader.volume[0].tsp =
            (kmiCurrentHeader.volume[0].tsp & ~TSP_DST) | DST(BLEND_ONE);
        break;
    case KM_ZERO:
        kmiCurrentHeader.volume[0].tsp = kmiCurrentHeader.volume[0].tsp & ~TSP_DST;
        break;
    default:
        break;
    }

    HEADER->tsp = kmiCurrentHeader.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextFogMode(KMINT32 FogMode)
{
    kmiCurrentHeader.volume[0].tsp =
        (kmiCurrentHeader.volume[0].tsp & ~TSP_FOG) | ((KMDWORD)FogMode << 22);

    HEADER->tsp = kmiCurrentHeader.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextFlipUV(KMINT32 FlipMode)
{
    kmiCurrentHeader.volume[0].tsp =
        (kmiCurrentHeader.volume[0].tsp & ~TSP_FLIP) | (FlipMode << 17);

    HEADER->tsp = kmiCurrentHeader.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextClampUV(KMINT32 ClampMode)
{
    kmiCurrentHeader.volume[0].tsp =
        (kmiCurrentHeader.volume[0].tsp & ~TSP_CLAMP) | (ClampMode << 15);

    HEADER->tsp = kmiCurrentHeader.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

extern const FilterCodesTable k_km_context_filter_codes;

KMSTATUS kmChangeContextFilterMode(KMINT32 FilterMode)
{

    FilterCodesTable filter_codes_table;
    KMDWORD *filter_codes = (KMDWORD *)&filter_codes_table;
    filter_codes_table = k_km_context_filter_codes;
    FilterMode = filter_codes[FilterMode];
    kmiCurrentHeader.volume[0].tsp =
        (kmiCurrentHeader.volume[0].tsp & ~TSP_FILTER) |
        ((KMDWORD)FilterMode << 13);

    HEADER->tsp = kmiCurrentHeader.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextSuperSample(KMBOOLEAN fEnable)
{
    if (fEnable) {
        kmiCurrentHeader.volume[0].tsp =
            kmiCurrentHeader.volume[0].tsp | TSP_SUPERSAMPLE;
    } else {
        kmiCurrentHeader.volume[0].tsp =
            kmiCurrentHeader.volume[0].tsp & ~TSP_SUPERSAMPLE;
    }

    HEADER->tsp = kmiCurrentHeader.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

/* kmChangeContextTextureShadingMode */
KMSTATUS kmChangeContextTextureShadingMode(KMINT32 TexShadingmode)
{
    kmiCurrentHeader.volume[0].tsp =
        (kmiCurrentHeader.volume[0].tsp & ~TSP_SHADING) | (TexShadingmode << 6);

    HEADER->tsp = kmiCurrentHeader.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextColorClamp(KMBOOLEAN fColorClamp)
{
    if (fColorClamp) {
        kmiCurrentHeader.volume[0].tsp =
            kmiCurrentHeader.volume[0].tsp | TSP_COLOR_CLAMP;
    } else {
        kmiCurrentHeader.volume[0].tsp =
            kmiCurrentHeader.volume[0].tsp & ~TSP_COLOR_CLAMP;
    }

    HEADER->tsp = kmiCurrentHeader.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextPaletteBank(KMDWORD Bank)
{
    if ((kmiCurrentHeader.volume[0].texture & TEX_FORMAT) ==
            KM_PIXELFORMAT_PALETTIZED_4BPP ||
        (kmiCurrentHeader.volume[0].texture & TEX_FORMAT) ==
            KM_PIXELFORMAT_PALETTIZED_8BPP) {
        kmiCurrentHeader.volume[0].texture =
            (kmiCurrentHeader.volume[0].texture & ~TEX_PALETTE) |
            ((Bank & 63) << TEX_PALETTE_SHIFT);

        HEADER->texture = kmiCurrentHeader.volume[0].texture;
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextStripLength(KMINT32 StripLength)
{
    kmiCurrentHeader.control =
        (kmiCurrentHeader.control & ~PCW_STRIP) | (StripLength << 18) | PCW_GROUP;

    HEADER->control = kmiCurrentHeader.control;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextUserClipMode(KMINT32 UserClipMode)
{
    kmiCurrentHeader.control =
        (kmiCurrentHeader.control & ~PCW_CLIP) | (UserClipMode << 16) | PCW_GROUP;

    HEADER->control = kmiCurrentHeader.control;
    return KMSTATUS_SUCCESS;
}

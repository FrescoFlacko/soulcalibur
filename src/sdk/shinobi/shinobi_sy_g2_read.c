/* @unit 8c0ff350-8c0ff498 @fill 00 @shc 5.1r08 -noextra */
/* syG2Read (shinobi): CPU read from the G2 bus with G2 DMA suspended, per data width and address mode. */
typedef unsigned char Uint8;
typedef unsigned short Uint16;
typedef unsigned long Uint32;
typedef signed long Sint32;
typedef enum {
    SYE_G2_DATA_WIDTH_8BIT = 1,
    SYE_G2_DATA_WIDTH_16BIT = 2,
    SYE_G2_DATA_WIDTH_32BIT = 4
} SYE_G2_DATA_WIDTH;
typedef enum {
    SYE_G2_ADR_MODE_FIX,
    SYE_G2_ADR_MODE_ADD,
    SYE_G2_ADR_MODE_SUB
} SYE_G2_ADR_MODE;
typedef struct {
    Uint32 words[13];
} G2Channel;
typedef struct {
    Uint32 registers;
    G2Channel channel[4];
    Sint32 enabled;
} G2Work;
/* g2_work */
extern G2Work *sygG2WrkPtr;
extern int _builtin_get_imask(void);
extern void _builtin_set_imask(int);
extern int syG2DmaSuspendAll(void);
extern int syG2FifoWaitEmpty(void);
extern int syG2DmaResumeAll(void);

int syG2Read(void *g2_adr, void *buf_ptr, int data_width, Sint32 data_num, int src_mode,
             int dst_mode)
{
    Sint32 src_step;
    Sint32 dst_step;
    Sint32 i;
    int mask;

    switch (src_mode) {
    case SYE_G2_ADR_MODE_FIX:
        src_step = 0;
        break;
    case SYE_G2_ADR_MODE_ADD:
        src_step = 1;
        break;
    case SYE_G2_ADR_MODE_SUB:
        src_step = -1;
        break;
    }
    switch (dst_mode) {
    case SYE_G2_ADR_MODE_FIX:
        dst_step = 0;
        break;
    case SYE_G2_ADR_MODE_ADD:
        dst_step = 1;
        break;
    case SYE_G2_ADR_MODE_SUB:
        dst_step = -1;
        break;
    }
    if (sygG2WrkPtr->enabled == 1) {
        mask = _builtin_get_imask();
        _builtin_set_imask(15);
    }
    syG2DmaSuspendAll();
    syG2FifoWaitEmpty();
    switch (data_width) {
    case SYE_G2_DATA_WIDTH_8BIT: {
        Uint8 *dst = (Uint8 *)buf_ptr;
        Uint8 *src = (Uint8 *)g2_adr;
        for (i = 0; i < data_num; i++) {
            *dst = *src;
            src += src_step;
            dst += dst_step;
        }
        break;
    }
    case SYE_G2_DATA_WIDTH_16BIT: {
        Uint16 *dst = (Uint16 *)buf_ptr;
        Uint16 *src = (Uint16 *)g2_adr;
        for (i = 0; i < data_num; i++) {
            *dst = *src;
            src += src_step;
            dst += dst_step;
        }
        break;
    }
    case SYE_G2_DATA_WIDTH_32BIT: {
        Uint32 *dst = (Uint32 *)buf_ptr;
        Uint32 *src = (Uint32 *)g2_adr;
        for (i = 0; i < data_num; i++) {
            *dst = *src;
            src += src_step;
            dst += dst_step;
        }
        break;
    }
    }
    syG2DmaResumeAll();
    if (sygG2WrkPtr->enabled == 1) {
        _builtin_set_imask(mask);
    }
    return 0;
}

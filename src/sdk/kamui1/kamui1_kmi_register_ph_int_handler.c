/* @unit 8c23c5e0-8c23c660 @fill 00:00:0900 @poolalign 32 @shc 5.1r08 -speed */
/* Kamui: install the level 6 interrupt handler (kmimem.c).
   The structure follows the Sonic Adventure decompilation, checked against this ROM. */
extern int _builtin_get_imask(void);
extern void _builtin_set_imask(int);
typedef int KMINT32;
typedef unsigned long KMDWORD;
#define IMASK_ALL 15
#define INT_STATUS (*(volatile KMDWORD *)0xa05f6900)
#define INT_STATUS_ERROR (*(volatile KMDWORD *)0xa05f6908)
#define INT_LEVEL6 (*(volatile KMDWORD *)0xa05f6930)
#define INT_RENDER_END_TSP 0x04
#define INT_VBLANK_IN 0x08
#define INT_HBLANK_IN 0x20
#define INT_YUV_END 0x40
#define INT_OPAQUE_END 0x80
#define INT_OPAQUE_MODIFIER_END 0x100
#define INT_TRANS_END 0x200
#define INT_TRANS_MODIFIER_END 0x400
#define INT_DMA2_END 0x80000
#define INT_PUNCHTHROUGH_END 0x200000
#define INT_LEVEL6_ERROR (*(volatile KMDWORD *)0xa05f6938)
#define INT_STRIP_OVERRUN 0x02
#define INT_ISP_OVERFLOW 0x04
#define INT_OL_OVERFLOW 0x08
#define LEVEL6_HANDLER 0x224
extern void kmiRegisterPhIntHandler(KMINT32 (*handler)(void));
void kmiRegisterPhIntHandler(KMINT32 (*handler)(void));

void kmiRegisterPhIntHandler(KMINT32 (*handler)(void))
{
    int mask = _builtin_get_imask();

    _builtin_set_imask(IMASK_ALL);
    *(KMINT32(**)(void))((char *)_builtin_get_vbr() + LEVEL6_HANDLER) = handler;
    INT_LEVEL6 = 0;
    INT_LEVEL6_ERROR = 0;
    INT_STATUS = 0xffffffff;
    INT_STATUS_ERROR = 0xffffffff;
    INT_LEVEL6 = INT_RENDER_END_TSP | INT_VBLANK_IN | INT_HBLANK_IN |
                 INT_YUV_END | INT_OPAQUE_END | INT_OPAQUE_MODIFIER_END |
                 INT_TRANS_END | INT_TRANS_MODIFIER_END | INT_DMA2_END |
                 INT_PUNCHTHROUGH_END;
    INT_LEVEL6_ERROR = INT_STRIP_OVERRUN | INT_ISP_OVERFLOW | INT_OL_OVERFLOW;
    _builtin_set_imask(mask);
}

/* @unit 8c0c3340-8c0c33c0 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    char pad_0000[0x3B00];
    int anim;
    char face[1];
    char unk_3B05;
} LcdFace;

extern char g_vmu_lcd_buffer[0x600];
extern void lz_decompress(int a, char *p);

void vmu_lcd_clear_buffer(void)
{
    char *p;

    for (p = g_vmu_lcd_buffer; p < g_vmu_lcd_buffer + 0x600;) {
        *p = 0;
        p++;
        *p = 0;
        p++;
        *p = 0;
        p++;
    }
}

void vmu_lcd_load_fighter_face(LcdFace *w, int a)
{
    lz_decompress(a, w->face);
    w->unk_3B05 = 32;
    w->anim = 0;
}

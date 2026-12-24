/* @unit 8c0c3340-8c0c33c0 -round=zero -speed */
/* Memory unit screen: clears the picture, and loads the face of a fighter. */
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
    char *out;

    for (out = g_vmu_lcd_buffer; out < g_vmu_lcd_buffer + 0x600;) {
        *out = 0;
        out++;
        *out = 0;
        out++;
        *out = 0;
        out++;
    }
}

void vmu_lcd_load_fighter_face(LcdFace *lcd_face, int packed)
{
    lz_decompress(packed, lcd_face->face);
    lcd_face->unk_3B05 = 32;
    lcd_face->anim = 0;
}

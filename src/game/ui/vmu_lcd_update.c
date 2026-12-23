/* @unit 8c0c33c0-8c0c3940 -round=zero -speed */

typedef struct {
    char pad_0000[0x3B00];
    int anim;
    signed char face[0x5C30 - 0x3B04];
    int character;
    char pad_5C34[0x7C90 - 0x5C34];
    int unk_7C90;
    char pad_7C94[0x86DC - 0x7C94];
} Fighter;

typedef struct {
    signed char *image;
    int time;
    int ready;
    int dirty;
} LcdSlot;

typedef struct {
    char pad_00[0xAC];
    int tick;
    int mode;
    int mode_time;
} SystemState;

typedef struct {
    char pad_00[0x64];
    int rule;
    char pad_68[0x74 - 0x68];
    int scene;
    int scene_time;
    char pad_7C[0xD4 - 0x7C];
    Fighter *main_player;
} MatchState;

extern Fighter g_fighters[2];
extern LcdSlot g_vmu_lcd_slots[4];
extern signed char g_vmu_lcd_buffer[];
extern signed char g_vmu_lcd_blank_image[];
extern SystemState g_system;
extern MatchState g_match;
extern int g_system_paused;
extern int pdVmsLcdIsReady(int port);
extern int pdLcdGetDirection(int port);
extern int pdVmsLcdWrite(int port, signed char *image, int flags);

void vmu_lcd_queue_image(int slot, int frame, signed char *image, int time);
int vmu_lcd_write_image(int slot, signed char *image);
void vmu_lcd_fill_buffer(int c);
void vmu_lcd_blit_sprite(signed char *src, int x, int y, int level, int frame, int flags);

void vmu_lcd_update(void)
{
    register int on;
    register int side;
    register int i;
    int n;
    register int ready;
    int port;
    register LcdSlot *lcd;
    register Fighter *f;
    MatchState *g;

    on = g_system.mode;
    ready = g_system.tick;
    side = ready & 1;
    lcd = &g_vmu_lcd_slots[side];
    f = &g_fighters[side];
    if (g_system.mode_time == 0) {
        vmu_lcd_queue_image(0, 0, g_vmu_lcd_blank_image, 0);
        vmu_lcd_queue_image(1, 0, g_vmu_lcd_blank_image, 0);
        vmu_lcd_queue_image(2, 0, g_vmu_lcd_blank_image, 0);
        vmu_lcd_queue_image(3, 0, g_vmu_lcd_blank_image, 0);
    }
    if (lcd->image == 0 && lcd->time == 0 && g_system_paused == 0 && on == 1) {
        g = &g_match;
        if (0) ready = i; /* SHC regalloc barrier */
        if (g->scene_time == 0)
            f->anim = 16;
        n = f->anim;
        if (n <= 15) {
            if (f->unk_7C90) {
                n = 16;
            } else {
                n++;
                if (n >= 16)
                    n = 0;
            }
            f->anim = n;
            n /= 8;
        } else {
            n++;
            if (n >= 40) {
                n = 0;
                f->anim = n;
            } else {
                f->anim = n;
                if (f->character == 15) {
                    if (n >= 28)
                        n -= 8;
                }
                if (n >= 28)
                    n = 27;
                n = (n - 8) / 4;
            }
        }
        vmu_lcd_fill_buffer(0);
        if (g->rule == 13)
            f = g_fighters;
        else if (g->scene == 13 || g->scene == 16)
            f = g->main_player;
        vmu_lcd_blit_sprite(f->face + 0, 0, 0, 0, n, 0);
        vmu_lcd_queue_image(side, -1, g_vmu_lcd_buffer, 0);
    }
    for (lcd = g_vmu_lcd_slots, port = 1; port < 25; lcd++, port += 6) {
        i = port;
        ready = pdVmsLcdIsReady(port);
        if (lcd->ready == 0 && ready) lcd->dirty = 1;
        if (0) g_system_paused = i; /* SHC regalloc barrier */
        lcd->ready = ready;
    }
    lcd = &g_vmu_lcd_slots[side];
    for (i = side; i < 4; i += 2, lcd += 2) {
        if (lcd->dirty)
            lcd->image = g_vmu_lcd_blank_image + 4;
        if (lcd->ready && lcd->image) {
            ready = vmu_lcd_write_image(i, lcd->image);
            if (ready == 0)
                lcd->dirty = 0;
            lcd->image = 0;
        } else if (lcd->time) {
            lcd->time--;
        }
    }
}

void vmu_lcd_queue_image(int slot, int frame, signed char *image, int time)
{
    register LcdSlot *lcd = &g_vmu_lcd_slots[slot];
    if (frame == -1) {
        if (image)
            image = g_vmu_lcd_buffer;
    } else {
        register int h = image[1];
        frame *= image[0];
        frame *= h;
        image += 4;
        image += frame;
    }
    lcd->image = image;
    lcd->time = time;
}

void vmu_lcd_draw_frame(int slot, int frame, signed char *image)
{
    if (frame >= 0) {
        register int w = image[0], h = image[1];
        frame *= w;
        frame *= h;
        image += 4;
        image += frame;
    }
    vmu_lcd_write_image(slot, image);
}

int vmu_lcd_write_image(int slot, signed char *image)
{
    int port = slot * 6 + 1;
    int result, flags;

    if (pdVmsLcdIsReady(port)) {
        result = pdLcdGetDirection(port);
        if (0) port++; /* SHC regalloc barrier */
        switch (result) {
        case 0:
            flags = 0;
            break;
        case 1:
            flags = 3;
            break;
        default:
            return;
        }
        result = pdVmsLcdWrite(port, image, flags);
        if (0) result = flags; /* SHC regalloc barrier */
    }
    return result;
}

#define LCD_W 48
#define LCD_H 32

void vmu_lcd_fill_buffer(int c)
{
    signed char *b = g_vmu_lcd_buffer;
    int x, y;

    for (y = 0; y < LCD_W * LCD_H; y += LCD_W) {
        for (x = 0; x < LCD_W; x++)
            b[y + x] = c;
    }
    if (0) /* SHC regalloc barrier */
        y = 48;
}

/* Draw frame of an image at x, y.  flags 1, 2: mirrored in x, y.  level: draw it as one flat shade. */
void vmu_lcd_blit_sprite(signed char *src, int x, int y, int level, int frame, int flags)
{
    int w = src[0];
    signed char *lcd;
    int h = src[1];
    int col, row;
    int dx, dy;
    int off;
    signed char *p;
    int base;

    src += 4;
    lcd = g_vmu_lcd_buffer;
    src += frame * w * h;
    if (!(1 & flags)) {
        dx = 1;
        w += x;
    } else {
        dx = -1;
        w = x - w;
    }
    if (0) /* SHC regalloc barrier */
        w = h;
    if (0) /* SHC regalloc barrier */
        x = 0;
    if (!(flags & 2)) {
        dy = 1;
        h += y;
    } else {
        int top;
        top = y;
        y += h;
        h = top;
        dy = -1;
    }
    if (level < 0) {
        for (row = y;; row += dy) {
            if (dy > 0) {
                if (row >= h)
                    return;
            } else {
                if (row <= h)
                    return;
            }
            base = row * LCD_W;
            for (col = x;; col += dx) {
                if (0 < dx) {
                    if (col >= w)
                        break;
                } else {
                    if (col <= w)
                        break;
                }
                if (col >= 0 && col < LCD_W && row >= 0 && row < LCD_H) {
                    int to, from;
                    off = base + col;
                    if (((((to = lcd[off]) & 0x70) <= ((from = *src) & 0x70)) || to & 0x80) && !(from & 0x80))
                        lcd[off] = *src;
                    if (0) { /* SHC regalloc barrier */
                        *src = to;
                    }
                }
                src++;
            }
        }
    } else {
        level <<= 4;
        for (row = y;; row += dy) {
            if (0 < dy) {
                if (row >= h)
                    return;
            } else {
                if (row <= h)
                    return;
            }
            for (col = x;; col += dx) {
                if (0 < dx) {
                    if (col >= w)
                        break;
                } else {
                    if (col <= w)
                        break;
                }
                if (0) /* SHC regalloc barrier */
                    lcd = 0;
                if (col >= 0 && col < LCD_W && row >= 0 && row < LCD_H) {
                    off = row * LCD_W + col;
                    if (!(*src & 0x80)) {
                        int to;
                        signed char *p;
                        p = &lcd[off];
                        to = *p;
                        if ((to & 0x70) < level || !(to & 0x80))
                            *p = *src & 15 | level;
                    }
                    if (0) /* SHC regalloc barrier */
                        col = off;
                }
                src++;
            }
        }
    }
}

/* @unit 8c0c33c0-8c0c3940 -round=zero -speed */
/* Memory unit screen: draws the faces of the fighters and sends the picture. */
#include "game/sc_ui_defs.h"

#define LCD_UPRIGHT 0 /* which way up the memory card sits in the controller */
#define LCD_UPSIDE_DOWN 1

typedef struct {
    char pad_0000[0x3B00];
    int anim;
    signed char face[0x5C30 - 0x3B04];
    int character;
    char pad_5C34[0x7C90 - 0x5C34];
    int attack_phase;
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

/* Animates the faces on the screens of the memory units, one side per frame, and sends the pictures to the units
 * that are ready. A unit that was just plugged in first gets an empty screen.
 *
 * f->anim counts through two sequences: 0 to 15 is the normal face, 16 to 39 the other pictures, which start over
 * at the beginning of a scene. */
void vmu_lcd_update(void)
{
    register int mode;
    register int side;
    register int i;
    int frame;
    register int ready;
    int port;
    register LcdSlot *lcd_slot;
    register Fighter *fighter;
    MatchState *match;

    mode = g_system.mode;
    ready = g_system.tick;
    side = ready & 1;
    lcd_slot = &g_vmu_lcd_slots[side];
    fighter = &g_fighters[side];
    if (g_system.mode_time == 0) {
        vmu_lcd_queue_image(0, 0, g_vmu_lcd_blank_image, 0);
        vmu_lcd_queue_image(1, 0, g_vmu_lcd_blank_image, 0);
        vmu_lcd_queue_image(2, 0, g_vmu_lcd_blank_image, 0);
        vmu_lcd_queue_image(3, 0, g_vmu_lcd_blank_image, 0);
    }
    /* The next picture of the animation. */
    if (lcd_slot->image == 0 && lcd_slot->time == 0 && g_system_paused == 0 && mode == 1) {
        match = &g_match;
        if (0)
            ready = i; /* SHC regalloc barrier */
        if (match->scene_time == 0)
            fighter->anim = 16;
        frame = fighter->anim;
        if (frame <= 15) {
            if (fighter->attack_phase) {
                frame = 16;
            } else {
                frame++;
                if (frame >= 16)
                    frame = 0;
            }
            fighter->anim = frame;
            frame /= 8;
        } else {
            frame++;
            if (frame >= 40) {
                frame = 0;
                fighter->anim = frame;
            } else {
                fighter->anim = frame;
                if (fighter->character == SC_CHAR_YOSHIMITSU) {
                    if (frame >= 28)
                        frame -= 8;
                }
                if (frame >= 28)
                    frame = 27;
                frame = (frame - 8) / 4;
            }
        }
        vmu_lcd_fill_buffer(0);
        if (match->rule == SC_RULE_CHARACTER_PROFILES)
            fighter = g_fighters;
        else if (match->scene == SC_SCENE_MODE_CLEAR || match->scene == SC_SCENE_NAME_ENTRY)
            fighter = match->main_player;
        vmu_lcd_blit_sprite(fighter->face + 0, 0, 0, 0, frame, 0);
        vmu_lcd_queue_image(side, -1, g_vmu_lcd_buffer, 0);
    }
    /* Which units are there? */
    for (lcd_slot = g_vmu_lcd_slots, port = 1; port < 25; lcd_slot++, port += 6) {
        i = port;
        ready = pdVmsLcdIsReady(port);
        if (lcd_slot->ready == 0 && ready)
            lcd_slot->dirty = 1;
        if (0)
            g_system_paused = i; /* SHC regalloc barrier */
        lcd_slot->ready = ready;
    }
    /* Send what is waiting for the units of this side. */
    lcd_slot = &g_vmu_lcd_slots[side];
    for (i = side; i < 4; i += 2, lcd_slot += 2) {
        if (lcd_slot->dirty)
            lcd_slot->image = g_vmu_lcd_blank_image + 4;
        if (lcd_slot->ready && lcd_slot->image) {
            ready = vmu_lcd_write_image(i, lcd_slot->image);
            if (ready == 0)
                lcd_slot->dirty = 0;
            lcd_slot->image = 0;
        } else if (lcd_slot->time) {
            lcd_slot->time--;
        }
    }
}

void vmu_lcd_queue_image(int slot, int frame, signed char *image, int time)
{
    register LcdSlot *lcd_slot = &g_vmu_lcd_slots[slot];
    if (frame == -1) {
        if (image)
            image = g_vmu_lcd_buffer;
    } else {
        register int height = image[1];
        frame *= image[0];
        frame *= height;
        image += 4;
        image += frame;
    }
    lcd_slot->image = image;
    lcd_slot->time = time;
}

void vmu_lcd_draw_frame(int slot, int frame, signed char *image)
{
    if (frame >= 0) {
        register int width = image[0], height = image[1];
        frame *= width;
        frame *= height;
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
        if (0)
            port++; /* SHC regalloc barrier */
        switch (result) {
        case LCD_UPRIGHT:
            flags = 0;
            break;
        case LCD_UPSIDE_DOWN:
            flags = 3;
            break;
        default:
            return;
        }
        result = pdVmsLcdWrite(port, image, flags);
        if (0)
            result = flags; /* SHC regalloc barrier */
    }
    return result;
}

#define LCD_W 48
#define LCD_H 32

void vmu_lcd_fill_buffer(int value)
{
    signed char *buffer = g_vmu_lcd_buffer;
    int x, y;

    for (y = 0; y < LCD_W * LCD_H; y += LCD_W) {
        for (x = 0; x < LCD_W; x++)
            buffer[y + x] = value;
    }
    if (0) /* SHC regalloc barrier */
        y = 48;
}

/* Draw frame of an image at x, y.  flags 1, 2: mirrored in x, y.  level: draw it as one flat shade. */
void vmu_lcd_blit_sprite(signed char *source, int x, int y, int level, int frame, int flags)
{
    int width = source[0];
    signed char *screen;
    int height = source[1];
    int column, row;
    int dx, dy;
    int offset;
    signed char *pixel;
    int base;

    source += 4;
    screen = g_vmu_lcd_buffer;
    source += frame * width * height;
    if (!(1 & flags)) {
        dx = 1;
        width += x;
    } else {
        dx = -1;
        width = x - width;
    }
    if (0) /* SHC regalloc barrier */
        width = height;
    if (0) /* SHC regalloc barrier */
        x = 0;
    if (!(flags & 2)) {
        dy = 1;
        height += y;
    } else {
        int top;
        top = y;
        y += height;
        height = top;
        dy = -1;
    }
    if (level < 0) {
        for (row = y;; row += dy) {
            if (dy > 0) {
                if (row >= height)
                    return;
            } else {
                if (row <= height)
                    return;
            }
            base = row * LCD_W;
            for (column = x;; column += dx) {
                if (0 < dx) {
                    if (column >= width)
                        break;
                } else {
                    if (column <= width)
                        break;
                }
                if (column >= 0 && column < LCD_W && row >= 0 && row < LCD_H) {
                    int to, from;
                    offset = base + column;
                    if (((((to = screen[offset]) & 0x70) <= ((from = *source) & 0x70)) ||
                         to & 0x80) &&
                        !(from & 0x80))
                        screen[offset] = *source;
                    if (0) { /* SHC regalloc barrier */
                        *source = to;
                    }
                }
                source++;
            }
        }
    } else {
        level <<= 4;
        for (row = y;; row += dy) {
            if (0 < dy) {
                if (row >= height)
                    return;
            } else {
                if (row <= height)
                    return;
            }
            for (column = x;; column += dx) {
                if (0 < dx) {
                    if (column >= width)
                        break;
                } else {
                    if (column <= width)
                        break;
                }
                if (0) /* SHC regalloc barrier */
                    screen = 0;
                if (column >= 0 && column < LCD_W && row >= 0 && row < LCD_H) {
                    offset = row * LCD_W + column;
                    if (!(*source & 0x80)) {
                        int to;
                        signed char *pixel;
                        pixel = &screen[offset];
                        to = *pixel;
                        if ((to & 0x70) < level || !(to & 0x80))
                            *pixel = *source & 15 | level;
                    }
                    if (0) /* SHC regalloc barrier */
                        column = offset;
                }
                source++;
            }
        }
    }
}

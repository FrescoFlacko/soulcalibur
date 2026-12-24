/* @unit 8c0b6900-8c0b6c00 @fill NOP:00 -round=zero -speed */
/* Options: the text, range and effect of every option item. */
#include "game/menu_item.h"

extern int sprintf(char *text, char *format, ...);
extern char g_option_number_fmt[];

/* Text for the current value. */
char *option_item_get_text(MenuItem *item)
{
    register char *text;

    if (item->flags & ITEM_AS_NUMBER) {
        text = item->text;
        sprintf(text, g_option_number_fmt, item->value);
        return text;
    } else
        return item->names[item->value];
}

int option_item_is_default(MenuItem *item)
{
    int initial = item->initial;

    if (item->value == initial)
        return -1;
    return 0;
}

/* Step the value, then store what it stands for in every output. */
int option_item_step(MenuItem *item, int step)
{
    int value = item->value;
    int max, low, number;
    float real;
    void **out;
    int *table;
    float *reals;
    register int (*changed)(int);
    int result;

    if (step) {
        low = 0;
        max = item->max;
        value += step;
        if (item->flags & ITEM_WRAPS) {
            if (value < 0)
                value = max;
            else if (value > max)
                value = low;
        } else {
            if (value < 0)
                value = low;
            else if (value > max)
                value = max;
        }
        item->value = value;
    }

    out = item->outputs;
    table = item->table;
    reals = item->table;
    if (out) {
        if (item->flags & ITEM_IS_FLOAT) {
            if (table) {
                if (item->flags & ITEM_OFFSETS)
                    real = value + *reals;
                else
                    real = reals[value];
            } else
                real = value;
            while (*out)
                *(float *)*out++ = real;
        } else {
            if (table) {
                if (item->flags & ITEM_OFFSETS)
                    number = *table + value;
                else
                    number = table[value];
            } else
                number = value;
            while (*out) {
                *(int *)*out = number;
                out++;
            }
        }
    }

    changed = item->changed;
    if (changed)
        result = changed(value);
    else
        result = 0;
    return result;
}

/* Whether a step would leave the value inside its range. */
int option_item_can_step(MenuItem *item, int step)
{
    int value = item->value;

    int inside, max;

    if (!(item->flags & ITEM_WRAPS)) {
        value += step;
        max = item->max;
        if (value < 0 || value > max)
            inside = 0;
        else
            inside = 1;
    } else
        inside = 1;
    return inside;
}
extern void game_set_default_options(void);

/* Entry 21, counted from the end, keeps its value. */
#define ITEM_KEPT 21

/* Put every option back to its initial value. */
void option_reset_all(void)
{
    MenuItem *item = g_option_items;
    MenuItem *entry;
    int i;

    for (i = MENU_ITEMS; i > 0; i--, item++)
        if (i != ITEM_KEPT) {
            entry = item;
            item->value = entry->initial;
            option_item_step(entry, 0);
        }
    game_set_default_options();
}

void option_reset_item(int id)
{
    register MenuItem *item = &g_option_items[id];
    int *field;

    field = (int *)item;
    field += 3; /* initial */
    item->value = *field;
    option_item_step(item, 0);
}

/* Store every option's outputs again. */
void option_apply_all(void)
{
    MenuItem *item = g_option_items;
    int i;

    for (i = MENU_ITEMS; i > 0; i--, item++)
        if (i != ITEM_KEPT)
            option_item_step(item, 0);
    game_set_default_options();
}

void option_apply_item(int id)
{
    MenuItem *item = &g_option_items[id];

    option_item_step(item, 0);
}

void option_set_item(int id, int value)
{
    MenuItem *item = &g_option_items[id];

    item->value = value;
    option_item_step(item, 0);
}

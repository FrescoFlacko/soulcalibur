#ifndef MENU_ITEM_H
#define MENU_ITEM_H

/* One adjustable entry of the option table at 8C13D858. */
#define ITEM_AS_NUMBER  0x40000000  /* show the value itself instead of a name */
#define ITEM_WRAPS      0x20000000  /* stepping past an end goes to the other one */
#define ITEM_OFFSETS    0x10000000  /* the table holds one base value to add to */
#define ITEM_IS_FLOAT   0x80000000  /* the table and the outputs are floats */

typedef struct MenuItem {
    int pad_00;
    int max;                        /* 0x04 */
    int value;                      /* 0x08 */
    int initial;                    /* 0x0C */
    int pad_10[3];
    char **names;                   /* 0x1C */
    void *table;                    /* 0x20 */
    void **outputs;                 /* 0x24, ends with a null pointer */
    int flags;                      /* 0x28 */
    int pad_2C;
    int (*changed)(int);            /* 0x30 */
    char text[16];                  /* 0x34 */
} MenuItem;

#define MENU_ITEMS 49
extern MenuItem g_option_items[];

char *option_item_get_text(MenuItem *item);
int option_item_is_default(MenuItem *item);
int option_item_step(MenuItem *item, int step);
int option_item_can_step(MenuItem *item, int step);

#endif

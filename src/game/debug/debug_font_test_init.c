/* @unit 8c05e9e0-8c05ea20 -round=zero -speed */
/* Entry of the font test in the debug menu. */
#include "game/sc_ui_defs.h"

extern void mode_change(int);

void debug_font_test_init(void)
{
    mode_change(SC_MODE_FONT_TEST);
}

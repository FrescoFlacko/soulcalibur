/* @unit 8c0ac080-8c0ac0c0 @fill NOP:00 -round=zero -speed */
/* Handlers of a mode table row that nothing enters. */

extern void mode_change(int event);

void mode_unused_init(void)
{
    mode_change(69);
}

void mode_unused_main(void)
{
}

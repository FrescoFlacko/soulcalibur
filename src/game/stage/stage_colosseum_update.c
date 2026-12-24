/* @unit 8c081cc0-8c081d20 @fill NOP:00 -round=zero -speed */
/* Per-frame update of the Colosseum. */

extern void task_run_all(void);
extern int syTmrGenGetCount(void);
extern int rand(void);
extern void rand_lfsr(void);

/* Step the generator a time-dependent number of times. */
void stage_colosseum_update(void)
{
    int i;

    task_run_all();
    for (i = 63 & (syTmrGenGetCount() + rand()); i > 0; i--)
        rand_lfsr();
}

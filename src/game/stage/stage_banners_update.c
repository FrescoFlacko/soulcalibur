/* @unit 8c086140-8c0861a0 -round=zero -speed */
/* Per-frame update of the stage with the banners. */

extern void task_run_all(void);
extern int syTmrGenGetCount(void);
extern int rand(void);
extern void rand_lfsr(void);

/* Step the generator a time-dependent number of times. */
void stage_banners_update(void)
{
    int i;

    task_run_all();
    for (i = 63 & (syTmrGenGetCount() + rand()); i > 0; i--)
        rand_lfsr();
}

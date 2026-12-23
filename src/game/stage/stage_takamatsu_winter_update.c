/* @unit 8c07f2e0-8c07f340 @fill NOP:00 -round=zero -speed */

extern void task_run_all(void);
extern int syTmrGetCount(void);
extern int rand(void);
extern int rand_lfsr(void);

/* Stirs the random number generator with the timer. */
void stage_takamatsu_winter_update(void)
{
    int n;
    task_run_all();
    n = (syTmrGetCount() + rand()) & 127;
    while (n > 0) {
        rand_lfsr();
        n--;
    }
}

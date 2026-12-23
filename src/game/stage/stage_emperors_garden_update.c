/* @unit 8c069d60-8c069da0 @fill NOP:00 -round=zero -speed */

extern void text_reset(void);
extern void task_run_all(void);

void stage_emperors_garden_update(void)
{
    text_reset();
    task_run_all();
}

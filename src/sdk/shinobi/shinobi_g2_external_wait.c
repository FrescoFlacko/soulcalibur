/* @unit 8c10148c-8c1014c8 @fill 00 @shc 5.1r08 -noextra */
typedef struct {
    int reserved[67];
    volatile int external_wait_count;
    volatile int fifo_wait_count;
} G2Work;
extern G2Work *sygG2WrkPtr;
extern int syG2FifoIsEmpty(volatile int *); /* shinobi_g2_fifo_is_empty */

/* The status may change while the shared wait counter is updated. */
int syG2FifoWaitEmpty(void)
{
    volatile int state;
    do {
        do {
            syG2FifoIsEmpty(&state);
        } while (state != 1);
        sygG2WrkPtr->external_wait_count++;
    } while (state != 1);
    return 0;
}

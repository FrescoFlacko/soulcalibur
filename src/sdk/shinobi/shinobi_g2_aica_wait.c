/* @unit 8c101158-8c101194 @fill 00 @shc 5.1r08 -noextra */
typedef struct {
    int reserved[67];
    volatile int external_wait_count;
    volatile int fifo_wait_count;
} G2Work;
extern G2Work *sygG2WrkPtr;
extern int syG2AicaFifoIsEmpty(volatile int *);

/* The status may change while the shared wait counter is updated. */
int syG2AicaFifoWaitEmpty(void)
{
    volatile int state;
    do {
        do {
            syG2AicaFifoIsEmpty(&state);
        } while (state != 1);
        sygG2WrkPtr->fifo_wait_count++;
    } while (state != 1);
    return 0;
}

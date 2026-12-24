/* @unit 8c1022e8-8c1022fc @shc 5.1r08 -noextra */
extern unsigned REG_688C;

int syG2FifoIsEmpty(int *p)
{
    *p = (REG_688C & 32) ? 0 : 1;
    return 0;
}

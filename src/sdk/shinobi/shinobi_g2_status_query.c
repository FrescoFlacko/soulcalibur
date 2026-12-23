/* @unit 8c102148-8c10215c @fill 00 @shc 5.1r08 -noextra */
#define G2_DMA_STATUS (*(volatile unsigned int *)0xa05f688c)

int syG2AicaFifoIsEmpty(int *result)
{
    *result = (G2_DMA_STATUS & 1) ? 0 : 1;
    return 0;
}

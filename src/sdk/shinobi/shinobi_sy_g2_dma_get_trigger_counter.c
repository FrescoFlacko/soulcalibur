/* @unit 8c0ff334-8c0ff350 @shc 5.1r08 -noextra */
typedef struct {
    char pad[0xdc];
    int transfers_started[4];
} G2Work;
extern G2Work *sygG2WrkPtr;

int syG2DmaGetTriggerCounter(int ch, int *num)
{
    *num = sygG2WrkPtr->transfers_started[ch];
    return 0;
}

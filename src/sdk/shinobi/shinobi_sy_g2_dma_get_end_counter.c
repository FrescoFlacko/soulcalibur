/* @unit 8c0ff318-8c0ff334 @shc 5.1r08 -noextra */
typedef struct {
    char pad[0xec];
    int transfers_ended[4];
} G2Work;
extern G2Work *sygG2WrkPtr;

int syG2DmaGetEndCounter(int ch, int *num)
{
    *num = sygG2WrkPtr->transfers_ended[ch];
    return 0;
}

/* @unit 8c0fef7c-8c0fef88 @shc 5.1r08 -noextra */
extern unsigned long _rnext;

void srand(unsigned int seed)
{
    _rnext = seed;
}

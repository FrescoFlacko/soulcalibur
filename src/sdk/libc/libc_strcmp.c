/* @unit 8c0fefc4-8c0fefd8 @fill 00 @shc 5.1r08 -noextra */
extern int runtime_slow_strcmp1(int, int);

/* strcmp */
int strcmp(int first, int second)
{
    int result = runtime_slow_strcmp1(first, second);
    return result;
}

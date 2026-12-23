/* @unit 8c2417ee-8c2417f4 @fill 00 @shc 5.1r08 -noextra */
/* Existing proven C, grouped in original address order. */
void vmsfs_setword_little(int buffer, int offset, int value)
{
    *(unsigned short *)(buffer + offset) = value;
}

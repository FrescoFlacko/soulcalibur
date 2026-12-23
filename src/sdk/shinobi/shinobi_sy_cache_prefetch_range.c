/* @unit 8c2330a8-8c2330bc @shc 5.1r08 -noextra */
extern void _builtin_prefetch(void *);

/* syCachePREF */
void syCachePREF_s(void *address, unsigned long size)
{
    size += 31;
    size >>= 5;
    do {
        _builtin_prefetch(address);
        address = (char *)address + 32;
    } while (--size);
}

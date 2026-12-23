/* @unit 8c22bab8-8c22bacc @shc 5.1r08 -noextra */
typedef int Sint32;

extern void *sdgErrApi;
extern Sint32 sdgErrResult;

void sdSysErrTrap(void *func, Sint32 err)
{
    sdgErrApi = func;
    sdgErrResult = err;
}

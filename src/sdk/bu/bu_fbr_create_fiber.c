/* @unit 8c24435c-8c244764 @fill 00 @shc 5.1r13 -noextra */
extern int _builtin_get_imask(void);
extern void _builtin_set_imask(int);
extern int _builtin_get_fpscr(void);
extern void _builtin_set_fpscr(int);
void *memset(void *, int, unsigned long);
void *mem_copy_aligned(void *, const void *, unsigned long); /* memcpy */
int setjmp(int *);
void longjmp(int *, int);
#define SERVERS 8
#define FIBERS 32
#define FIBER_FREE 0
#define FIBER_READY 1
#define FIBER_KILLING 2
#define FIBER_ENDED 3
#define TICK_NEVER 0x7fffffff
#define CONTEXT_SP 0
#define CONTEXT_PC 2
typedef int CONTEXT[64];
typedef int jmp_buf[38];
typedef struct {
    unsigned long *stack;
    long stack_words;
    long reserved_08;
    long state;
    long level;
    unsigned long wake_tick;
    CONTEXT context;
    void (*on_free)(void);
    void *reserved_11c;
    void *reserved_120;
} FIBER;
typedef struct bu_fbr_server {
    long in_use;
    CONTEXT scheduler;
    CONTEXT creation;
    unsigned long tick;
    long room;
    long live_count;
    FIBER fibers[FIBERS];
    FIBER *running;
} BU_FBR_SERVER;
void buFbrExit(void);
void buFbrDestroyServer(BU_FBR_SERVER *server);
long buFbrKillFiber(BU_FBR_SERVER *server, long index);
void buFbrKillFiberLevel(BU_FBR_SERVER *server, long level);
void buFbrWakeupFiber(BU_FBR_SERVER *server, long index);
void buFbrSleepFiber(long ticks);
void buFbrEndFiber(void);
extern BU_FBR_SERVER bu_fbr_servers[SERVERS];
extern BU_FBR_SERVER *bu_fbr_current_server;
extern BU_FBR_SERVER *bu_fbr_previous_server;
extern long bu_fbr_server_count;

void buFbrInit(void)
{
    register unsigned int zero = 0;

    memset(bu_fbr_servers, zero, sizeof bu_fbr_servers);
    bu_fbr_current_server = (BU_FBR_SERVER *)zero;
    bu_fbr_previous_server = (BU_FBR_SERVER *)zero;
    bu_fbr_server_count = zero;
}

BU_FBR_SERVER *buFbrCreateServer(long fibers)
{
    int i;
    int mask;
    BU_FBR_SERVER *server;

    mask = _builtin_get_imask();
    _builtin_set_imask(15);
    server = bu_fbr_servers;
    for (i = 0; i < SERVERS; i++, server++) {
        if (!server->in_use) {
            break;
        }
    }
    if (i == SERVERS) {
        server = 0;
    } else {
        server->room = fibers;
        server->live_count = 0;
        server->tick = 0;
        memset(server->fibers, 0, sizeof server->fibers);
        memset(server->creation, 0, sizeof server->creation);
        setjmp(server->creation);
        server->in_use = 1;
        bu_fbr_server_count++;
    }
    _builtin_set_imask(mask);
    return server;
}

long buFbrCreateFiber(BU_FBR_SERVER *server, void (*entry)(void),
                        unsigned long *stack, unsigned long size)
{
    int i;
    FIBER *fiber;
    jmp_buf env;

    memset(env, 0, sizeof env);
    if (server->live_count == server->room) {
        return -1;
    }
    for (i = 0, fiber = server->fibers; fiber->state; fiber++, i++) {
    }
    fiber->reserved_08 = 0;
    size /= sizeof(*stack);
    fiber->state = FIBER_READY;
    fiber->wake_tick = server->tick;
    fiber->stack = stack;
    fiber->stack_words = size;
    fiber->on_free = 0;
    fiber->level = 0;
    fiber->reserved_11c = 0;
    mem_copy_aligned(fiber->context, server->creation, sizeof fiber->context);
    setjmp(env);
    mem_copy_aligned(fiber->context, env, sizeof fiber->context);
    fiber->context[CONTEXT_SP] = (int)&stack[size - 1];
    fiber->context[CONTEXT_PC] = (int)entry;
    return i;
}

void bu_fiber_free_slot(BU_FBR_SERVER *server, FIBER *fiber)
{
    server->live_count--;
    fiber->state = FIBER_FREE;
    if (fiber->on_free != 0) {
        fiber->on_free();
    }
}

void buFbrExit(void)
{
    BU_FBR_SERVER *server;
    int i;

    for (server = bu_fbr_servers, i = 0; i < SERVERS; i++, server++) {
        if (server->in_use) {
            buFbrDestroyServer(server);
        }
    }
}

void buFbrDestroyServer(BU_FBR_SERVER *server)
{
    FIBER *fiber;
    int i;

    for (i = 0, fiber = server->fibers; i < server->room; i++, fiber++) {
        if (fiber->state) {
            bu_fiber_free_slot(server, fiber);
        }
    }
    memset(server, 0, sizeof *server);
}

void buFbrEndFiber(void)
{
    bu_fbr_current_server->running->state = FIBER_ENDED;
    buFbrSleepFiber(0);
}

long buFbrKillFiber(BU_FBR_SERVER *server, long index)
{
    FIBER *fiber;

    fiber = &server->fibers[index];
    if (fiber->state == FIBER_READY) {
        buFbrWakeupFiber(server, index);
        fiber->state = FIBER_KILLING;
        return 0;
    }
    return -1;
}

void buFbrKillFiberLevel(BU_FBR_SERVER *server, long level)
{
    int i;
    FIBER *fiber;

    for (i = 0, fiber = server->fibers; i < server->room; i++, fiber++) {
        if (!fiber->state) {
            continue;
        }
        if (fiber->level <= level) {
            buFbrKillFiber(server, i);
        }
    }
}

void buFbrWakeupFiber(BU_FBR_SERVER *server, long index)
{
    FIBER *fiber;

    fiber = &server->fibers[index];
    if (fiber->state) {
        fiber->wake_tick = server->tick;
    }
}

void buFbrSleepFiber(long ticks)
{
    bu_fbr_current_server->running->wake_tick =
        ticks >= 0 ? bu_fbr_current_server->tick + ticks : TICK_NEVER;
    if (setjmp(bu_fbr_current_server->running->context) == 0) {
        longjmp(bu_fbr_current_server->scheduler, 1);
    }
}

void buFbrSleepVFiber(void)
{
    buFbrSleepFiber(1);
}

void buFbrExecFiberServer(BU_FBR_SERVER *server)
{
    int i;
    int fpscr;
    FIBER *fiber;

    bu_fbr_previous_server = bu_fbr_current_server;
    bu_fbr_current_server = server;
    fiber = server->fibers;
    i = 0;
    fpscr = _builtin_get_fpscr();
    _builtin_set_fpscr(0x40001);
    setjmp(server->scheduler);
    for (; i < server->room; i++, fiber++) {
        server->running = fiber;
        switch (fiber->state) {
        case FIBER_FREE:
            break;
        case FIBER_ENDED:
            bu_fiber_free_slot(server, fiber);
            break;
        case FIBER_READY:
            if (fiber->wake_tick > server->tick) {
                break;
            }
            longjmp(fiber->context, 1);
            break;
        case FIBER_KILLING:
            fiber->state = FIBER_ENDED;
            fiber->context[CONTEXT_PC] = (int)buFbrEndFiber;
            break;
        default:
            break;
        }
    }
    server->tick++;
    bu_fbr_current_server = bu_fbr_previous_server;
    _builtin_set_fpscr(fpscr);
}

/* @unit 8c22ef58-8c22f01c @fill 00 @shc 5.1r08 -noextra */
typedef struct {
    int reserved, state, function;
    int reserved0c[2];
    int parameters[6];
    char reserved2c[32];
    char volume[32];
    char reserved6c[8];
    int complete_callback, progress_callback, callback_param;
} VmsWorker;
extern VmsWorker buVmsCmd[8];
#define VM_WORKERS buVmsCmd

void vmsfs_c_setcompletecallback(int callback)
{
    struct {
        VmsWorker *base;
    } first;
    register VmsWorker *worker;
    register unsigned int stride = sizeof(*worker);
    VmsWorker *end;
    worker = first.base = VM_WORKERS;
    end = worker;
    end += 8;

    do {
        worker->complete_callback = callback;
        worker = (VmsWorker *)((char *)worker + stride);
    } while (worker < end);
}

void vmsfs_c_setprogresscallback(int callback)
{
    struct {
        VmsWorker *base;
    } first;
    register VmsWorker *worker;
    register unsigned int stride = sizeof(*worker);
    VmsWorker *end;
    worker = first.base = VM_WORKERS;
    end = worker;
    end += 8;

    do {
        worker->progress_callback = callback;
        worker = (VmsWorker *)((char *)worker + stride);
    } while (worker < end);
}

void vmsfs_c_setcallbackparam(int param)
{
    struct {
        VmsWorker *base;
    } first;
    register VmsWorker *worker;
    register unsigned int stride = sizeof(*worker);
    VmsWorker *end;
    worker = first.base = VM_WORKERS;
    end = worker;
    end += 8;

    do {
        worker->callback_param = param;
        worker = (VmsWorker *)((char *)worker + stride);
    } while (worker < end);
}

int vmsfs_c_getstate(int drive)
{
    VmsWorker *worker = VM_WORKERS + drive;
    return *(int *)((char *)worker + 4);
}

void vmsfs_c_setfunc(int drive, int function)
{
    VmsWorker *worker = VM_WORKERS + drive;
    *(int *)((char *)worker + 8) = function;
}

void vmsfs_c_setparam(int drive, int a, int b, int c, int d, int e, int f)
{
    VmsWorker *worker = &VM_WORKERS[drive];
    worker->parameters[0] = a;
    worker->parameters[1] = b;
    worker->parameters[2] = c;
    worker->parameters[3] = d;
    worker->parameters[4] = e;
    worker->parameters[5] = f;
    worker->state = 1;
}

void vmsfs_c_setvolume(int drive, const char *volume)
{
    VmsWorker *worker = &VM_WORKERS[drive];
    char *out = worker->volume;
    do {
        *out++ = *volume++;
    } while (out < worker->volume + sizeof(worker->volume));
}

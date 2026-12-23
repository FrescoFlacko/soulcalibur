/* @unit 8c2417f4-8c241860 @fill 00 @shc 5.1r08 -noextra */
extern int vmsfb_server; /* vmsfb_server */
extern void buFbrInit(void); /* buFbrInit */
extern int buFbrCreateServer(int); /* buFbrCreateServer */
extern int buFbrCreateFiber(int, int, int, int);
extern int buFbrExecFiberServer(int); /* buFbrExecFiberServer */
extern int buFbrDestroyServer(int); /* buFbrDestroyServer */
extern int buFbrSleepVFiber(void);
extern int buFbrEndFiber(void); /* buFbrEndFiber */

/* manual: Initialize the VMU fiber subsystem and publish its server handle. */
int vmsfb_init(void)
{
    buFbrInit();
    return vmsfb_server = buFbrCreateServer(8);
}

/* manual: Create a fiber on the initialized VMU server. */
int vmsfb_create(int entry, int work, int size)
{
    return buFbrCreateFiber(vmsfb_server, entry, work, size);
}

/* manual: Run the VMU server's pending fibers. */
int vmsfb_exec(void)
{
    return buFbrExecFiberServer(vmsfb_server);
}

/* manual: Destroy the VMU fiber server. */
int vmsfb_exit(void)
{
    return buFbrDestroyServer(vmsfb_server);
}

/* manual: Yield the current VMU fiber. */
int vmsfb_sleep(void)
{
    return buFbrSleepVFiber();
}

/* manual: Finish the current VMU fiber. */
int vmsfb_end(void)
{
    return buFbrEndFiber();
}

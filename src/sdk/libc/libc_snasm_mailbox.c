/* @unit 8c100f0c-8c101158 @shc 5.0r32 -noextra -optimize=0 */
typedef struct {
    int valid;
    int func;
    int flag;
    int arg1;
    int arg2;
    int arg3;
    int ret;
    int err;
} HOSTIO;
extern HOSTIO *snasm_mailbox;
extern int snasm_mailbox_ready;
extern int g_snasm_errno;
extern int snasm_spin_lock();
extern int snasm_find_interface();
extern void snasm_brk();

void snasm_lock_mailbox(void)
{
    snasm_spin_lock(&snasm_mailbox->flag);
}

void snasm_unlock_mailbox(void)
{
    snasm_mailbox->flag = 0;
}

int snasm_init_mailbox(void)
{
    int ret = 0;

    if (snasm_mailbox_ready == 0) {
        if ((ret = snasm_find_interface(1, 4, &snasm_mailbox)) != 0) {
            snasm_lock_mailbox();
            snasm_mailbox->func = 0xdead0000;
            snasm_mailbox->ret = 0;
            snasm_brk();
            if (snasm_mailbox->ret != 0xbed00000)
                ;
            snasm_mailbox->func = -1;
            snasm_mailbox->ret = 0;
            snasm_unlock_mailbox();
        }
        snasm_mailbox_ready = 1;
    }
    return ret;
}

int snasm_host_request(int func, int a, int b, int c)
{
    int ret = 0;
    int mode = 0;

    snasm_init_mailbox();
    if (snasm_mailbox->valid == 0)
        return -1;
    snasm_lock_mailbox();
    switch (func) {
    case 0:
        break;
    case 1:
        mode |= (c & 1) ? 1 : 0;
        mode |= (c & 2) ? 2 : 0;
        mode |= (c & 0x10) ? 0x10 : 0;
        mode |= (c & 0x20) ? 0x20 : 0;
        mode |= (c & 0x40) ? 0x40 : 0;
        mode |= (c & 0x400) ? 0x400 : 0;
        mode |= (c & 0x200) ? 0x200 : 0;
        mode |= (c & 0x100) ? 0x100 : 0;
        if (c & ~0x773)
            ;
        c = mode;
    case 2:
    case 4:
    case 16:
    case 32:
        snasm_mailbox->func = func;
        snasm_mailbox->arg1 = a;
        snasm_mailbox->arg2 = b;
        snasm_mailbox->arg3 = c;
        snasm_mailbox->ret = 0;
        snasm_mailbox->flag |= 0x10000;
        snasm_brk();
        while (snasm_mailbox->flag & 0x10000)
            ;
        ret = snasm_mailbox->ret;
        if (ret == -1)
            g_snasm_errno = snasm_mailbox->err;
        else
            g_snasm_errno = 0;
        break;
    default:
        break;
    }
    snasm_unlock_mailbox();
    return ret;
}

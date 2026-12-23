/* @unit 8c22bf58-8c22c0a4 @fill 00 @shc 5.1r08 -noextra */
extern unsigned char k_gdfs_gd_dcf[]; /* gdrom_driver_table */
extern int gdGdcGetDrvStat(void);
extern int gdGdcCheckDmaTrans(void); /* gdrom_gdc_check_dma_transfer */
extern int gdGdcReqCmd(int command, int *arguments);
extern void gdGdcExecServer(void); /* gdrom_gdc_exec_server */
extern void gdGdcReset(void); /* gdrom_gdc_reset */

int gdrom_check_drive_status(void)
{
    int status;
    status = gdGdcGetDrvStat();
    if (status == 1) {
        status = 0;
        return status;
    }
    return 1;
}

/* gdrom_poll_dma_transfer */
void gdrom_poll_dma_transfer(void)
{
    int status = gdGdcCheckDmaTrans();
    (void)status;
}

void gdrom_request_command_20(int first, int second, int third)
{
    int args[4];
    args[0] = first;
    args[1] = second;
    args[2] = third;
    args[3] = 0;
    gdGdcReqCmd(20, args);
}

void gdrom_request_command_21(int first, int second, int third)
{
    int args[4];
    args[0] = first;
    args[1] = second;
    args[2] = third;
    args[3] = 0;
    gdGdcReqCmd(21, args);
}

/* gdrom_request_command_22 */
void gdrom_request_da_pause(void)
{
    int status = gdGdcReqCmd(22, 0);
    (void)status;
}

void gdrom_request_command_23(int first)
{
    int args[2];
    args[0] = first;
    args[1] = 0;
    gdGdcReqCmd(23, args);
}

void gdrom_request_command_19(int first, int second)
{
    int args[2];
    args[0] = first;
    args[1] = second;
    gdGdcReqCmd(19, args);
}

void gdrom_request_command_34(int first, int second, int third)
{
    int args[4];
    args[0] = first;
    args[1] = second;
    args[2] = third;
    args[3] = 0;
    gdGdcReqCmd(34, args);
}

/* gdrom_run_command_server */
int gdrom_run_command_server(void)
{
    gdGdcExecServer();
    return 1;
}

/* gdrom_reset_drive */
void gdrom_reset_drive(void)
{
    gdGdcReset();
}

void gdrom_request_command_36(int first, int second, int third, int fourth)
{
    int args[4];
    args[0] = first;
    args[1] = second;
    args[2] = third;
    args[3] = fourth;
    gdGdcReqCmd(36, args);
}

void gdrom_request_command_40(int first)
{
    int args[2];
    args[0] = first;
    args[1] = 0;
    gdGdcReqCmd(40, args);
}

unsigned char *gdFsGetGdDcf(void)
{
    return k_gdfs_gd_dcf;
}

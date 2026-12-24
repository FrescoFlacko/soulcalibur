/* @unit 8c21eec0-8c21f360 @fill 00:00:0900 @poolalign 32 @shc 5.0r28 -extra=a=c00 -speed */
typedef struct {
    char *lib;
    int ref;
} OvEntry;
typedef struct {
    int num;
    int reserved_04;
    OvEntry ent[1];
} OvLibTbl;
#define ov_lib_tbl (*(OvLibTbl **)0x8c00fff0)
#define ov_lib_max (*(int *)0x8c00fff4)
extern int _builtin_get_imask(void);
extern void _builtin_set_imask(int);
extern int memcmp(void *a, void *b, int n);
extern unsigned char ovg_mdl_start_uuid[16];
extern unsigned char ovg_mdl_end_uuid[16];
void ovInit(OvLibTbl *tbl, int max);

/* ov_interrupt_lock */
void ovLockCs(int *mask)
{
    *mask = _builtin_get_imask();
    _builtin_set_imask(15);
}

/* ov_interrupt_unlock */
void ovUnlockCs(int *mask)
{
    _builtin_set_imask(*mask);
}

OvLibTbl *ovGetLibTbl(int *max)
{
    OvLibTbl *tbl;
    tbl = ov_lib_tbl;
    if (tbl == 0) {
        ovInit((OvLibTbl *)0x8c00fc00, 120);
    }
    tbl = ov_lib_tbl;
    *max = ov_lib_max;
    return tbl;
}

int ovSearchLib(char *lib)
{
    int max;
    OvLibTbl *tbl;
    int i;
    tbl = ovGetLibTbl(&max);
    for (i = 0; i < tbl->num; i++) {
        if (lib == tbl->ent[i].lib) {
            return i;
        }
    }
    return -3;
}

int ovSearchLibByUuid(void *uuid)
{
    int max;
    OvLibTbl *tbl;
    int i;
    char *lib;
    tbl = ovGetLibTbl(&max);
    for (i = 0; i < tbl->num; i++) {
        lib = tbl->ent[i].lib;
        if (memcmp(uuid, lib + 16, 16) == 0) {
            return i;
        }
    }
    return -2;
}

/* ovInit */
void ovInit(OvLibTbl *tbl, int max)
{
    ov_lib_tbl = tbl;
    ov_lib_max = max;
}

/* ovFinish */
void ovFinish(void)
{
}

/* ovLibOpen */
char *ovLibOpen(void *uuid)
{
    int mask;
    int max;
    OvLibTbl *tbl;
    int i;
    char *lib;
    OvEntry *ent;
    ovLockCs(&mask);
    tbl = ovGetLibTbl(&max);
    i = ovSearchLibByUuid(uuid);
    if (i >= 0) {
        lib = (ent = &tbl->ent[i])->lib;
        ent->ref++;
    } else {
        lib = 0;
    }
    ovUnlockCs(&mask);
    return lib;
}

/* ovLibClose */
void ovLibClose(void *uuid)
{
    int mask;
    int max;
    OvLibTbl *tbl;
    int i;
    int r;
    ovLockCs(&mask);
    tbl = ovGetLibTbl(&max);
    i = ovSearchLibByUuid(uuid);
    if (i >= 0) {
        tbl->ent[i].ref--;
        r = 0;
    } else {
        r = -2;
    }
    ovUnlockCs(&mask);
}

int ovLibEntryTbl(char *lib)
{
    int mask;
    int max;
    OvLibTbl *tbl;
    register int i;
    ovLockCs(&mask);
    tbl = ovGetLibTbl(&max);
    i = ovSearchLibByUuid(lib + 16);
    if (i < 0) {
        i = tbl->num;
        tbl->ent[i].lib = lib;
        tbl->ent[i].ref = 0;
        tbl->num++;
    }
    ovUnlockCs(&mask);
    return 0;
}

int ovLibDeleteTbl(char *lib)
{
    int mask;
    int max;
    OvLibTbl *tbl;
    int i;
    int index;
    int result;
    ovLockCs(&mask);
    tbl = ovGetLibTbl(&max);
    index = ovSearchLib(lib);
    if (index >= 0) {
        tbl->num--;
        for (i = index; i < tbl->num; i++) {
            tbl->ent[i].lib = tbl->ent[(unsigned)(i + 1)].lib;
            tbl->ent[i].ref = tbl->ent[(unsigned)(i + 1)].ref;
        }
        tbl->ent[i].lib = 0;
        tbl->ent[i].ref = 0;
        result = 0;
    } else {
        result = -2;
    }
    ovUnlockCs(&mask);
    return result;
}

/* ov_lib_get_header_word */
int ovLibGetLibIf(int a4)
{
    return *(int *)(a4 + 0x0);
}

typedef struct {
    char pad[4];
    signed char first, second;
} Header;

/* ov_lib_get_version_bytes */
void ovLibGetVersion(Header *p, signed char *first, signed char *second)
{
    *first = p->first;
    *second = p->second;
}

/* ov_lib_get_uuid_ptr */
int ovLibGetUuid(int a4)
{
    return a4 + 0x10;
}

typedef struct {
    char header[16];
    unsigned char uuid[16];
} OvLibInfo;
typedef struct {
    OvLibInfo info;
    OvLibInfo ent[1];
} OvLibList;

int ov_lib_register_list(OvLibList *list)
{
    unsigned char *start = ovg_mdl_start_uuid;
    unsigned char *end = ovg_mdl_end_uuid;
    int i;
    OvLibInfo *ent;
    if (memcmp(list->ent[0].uuid, start, 16) != 0) {
        return -1;
    }
    for (i = 1;; i++) {
        ent = &list->ent[i];
        if (memcmp(ent->uuid, end, 16) == 0) {
            break;
        }
        ovLibEntryTbl((char *)ent);
    }
    return 0;
}

/* ovMdlDeleteTbl */
int ovMdlDeleteTbl(OvLibList *list)
{
    unsigned char *start = ovg_mdl_start_uuid;
    unsigned char *end = ovg_mdl_end_uuid;
    int i;
    OvLibInfo *ent;
    if (memcmp(list->ent[0].uuid, start, 16) != 0) {
        return -1;
    }
    for (i = 1;; i++) {
        ent = &list->ent[i];
        if (memcmp(ent->uuid, end, 16) == 0) {
            break;
        }
        ovLibDeleteTbl((char *)ent);
    }
    return 0;
}

/* ov_jump_p2_uncached */
void ovMdlExec(void (*func)(void))
{
    ((void (*)(void))((unsigned int)func | 0xa0000000))();
}

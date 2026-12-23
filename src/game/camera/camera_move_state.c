/* @unit 8c0c3b80-8c0c3c0c -round=zero -speed */
typedef struct {
    int unk_00;
    unsigned char ids[32];
} ShotTable;

typedef struct {
    char pad_000[0x14];
    int shot_number_1p;
    int shot_number_2p;
    char pad_01C[0x34 - 0x1C];
    int shot_used_mask;
    char pad_038[0xC8 - 0x38];
    int throw_state;
} CameraMove;

extern int g_camera_move_mode;
extern CameraMove g_camera_move;
extern void debug_print_stub(char *fmt, ...);

/* Sign-extend 12 bits. */
int math_sign_extend_12bit(int n)
{
    n &= 0xFFF;
    if (n >= 0x800)
        return n | ~0xFFF;
    return n;
}

void camera_noop_stub(void)
{
}

void camera_reset_move_state(void)
{
    CameraMove *move = &g_camera_move;
    int n;

    move->shot_number_1p = 0;
    move->shot_number_2p = move->shot_number_1p;
    n = move->shot_number_2p;
    move->shot_used_mask = n;
    move->throw_state = n;
    g_camera_move_mode = 3;
}

int camera_find_shot_table_index(int c, ShotTable *list)
{
    int i;

    for (i = 0; i < 32; i++) {
        int v = list->ids[i];

        if (v == c)
            return i;
    }
    /* debug prints, compiled out */
    if (0) debug_print_stub(0, 1, 2, 3, 4, 5, 6);
    if (0) debug_print_stub(0, 1, 2); /* SHC regalloc barrier */
    return -1;
}

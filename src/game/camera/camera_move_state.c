/* @unit 8c0c3b80-8c0c3c0c -round=zero -speed */
/* Resets the state of scripted camera moves and finds shot table entries. */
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

#define TWELVE_BITS 0xFFF
#define SIGN_BIT_12 0x800
#define CAMERA_MOVE_MODE_START 3
#define SHOT_TABLE_SIZE 32

/* Sign-extend 12 bits. */
int math_sign_extend_12bit(int value)
{
    value &= TWELVE_BITS;
    if (value >= SIGN_BIT_12)
        return value | ~TWELVE_BITS;
    return value;
}

void camera_noop_stub(void)
{
}

void camera_reset_move_state(void)
{
    CameraMove *move = &g_camera_move;
    int zero;

    move->shot_number_1p = 0;
    move->shot_number_2p = move->shot_number_1p;
    zero = move->shot_number_2p;
    move->shot_used_mask = zero;
    move->throw_state = zero;
    g_camera_move_mode = CAMERA_MOVE_MODE_START;
}

int camera_find_shot_table_index(int shot_id, ShotTable *list)
{
    int i;

    for (i = 0; i < SHOT_TABLE_SIZE; i++) {
        int listed_id = list->ids[i];

        if (listed_id == shot_id)
            return i;
    }
    /* debug prints, compiled out */
    if (0)
        debug_print_stub(0, 1, 2, 3, 4, 5, 6); /* SHC regalloc barrier */
    if (0)
        debug_print_stub(0, 1, 2); /* SHC regalloc barrier */
    return -1;
}

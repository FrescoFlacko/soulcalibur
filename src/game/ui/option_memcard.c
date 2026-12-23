/* @unit 8c0b7be0-8c0b8fa0 -round=zero -speed */
#include "game/menu_item.h"

typedef struct {
    float m00, m01, m02, m03;
    float m10, m11, m12, m13;
    float m20, m21, m22, m23;
    float m30, m31, m32, m33;
} Mtx;

typedef struct { int unk_00; char *text; char unk_08[28]; } Message;
typedef struct { char unk_00[64]; } Texture;
typedef struct { int unk_00, flags, unk_08[5]; } Task;

typedef struct {
    int menu;                       /* the menu entry this page belongs to */
    int loading;                    /* 0x04, 0 saves and 1 loads */
    char pad_08[12];
    int unit;                       /* 0x14, the memory unit used last */
    int size;                       /* 0x18 */
    int picked_unit;                     /* the memory unit picked */
    int progress;                     /* how far the transfer is */
    int state;                     /* state */
    int frames_left;                     /* frames left */
    float model_angle;                   /* angle of the model */
    int file_kind;                     /* file */
    int unk_34;
    char pad_38[16];
    void *file[3];                  /* 0x48 */
    char *memory;                   /* 0x54 */
    char *font;
    int ready;                      /* 0x5C */
    void *model[8];                 /* 0x60 */
    Message message[2];             /* 0x80 */
    char pad_C8[72];
    int loaded;
} StageState;

typedef struct {
    int mode;
    char pad_04[68];
    float x;
    float y;
    float z;
    char pad_54[4];
    float distance;
    char pad_5C[12];
    float pitch;
    char pad_6C[16];
    float yaw;
    char pad_80[40];
    float unk_A8;
} LightState;

typedef struct {
    short unk_00[8];
    short rx, ry, rz, unk_16;
    short px, py, pz, parent;
} Joint;

typedef struct {
    char pad_00[12];
    Mtx *mtx;
    char pad_10[12];
    short njoint;
    short unk_1E;
} Model;

extern StageState g_option_menu;
extern LightState g_camera_state;
typedef struct { Model *model[8]; } ModelTable;
extern ModelTable g_option_models;
extern char g_option_model_light[];

extern Task g_option_memcard_page_flags[];
extern Texture g_option_model_textures[];
extern void game_exit_if_requested(void);
extern void option_locate_model_files(void);
extern char *model_unpack_shape(void **model, char *memory, void *file, Texture *texture);
extern void menu_message_init(Message *message, int kind, char *unused, int text, float x, float y, unsigned int color, int align);
void option_memcard_set_camera(void);
int option_memcard_reset_state(void);
void option_memcard_draw_model(int id, int unused, float angle);
extern void math_mtx_rot_zyx_bams(Mtx *m, int x, int y, int z);
extern void math_mtx_mul(Mtx *target, Mtx *left, Mtx *right);
extern void model_draw_shape_old_format(Model *model, void *arg);

typedef StageState Stage;

/* One run of the saved data. */
typedef struct {
    int kind;
    int size;
    int count;
    char *data;
} Part;

typedef struct { int unk_00[2]; } Pair;
typedef struct { int list[2]; Pair pair[2]; int unk_18[7]; } Side;

typedef struct { int size; int unk_04[7]; } File;
typedef struct { unsigned short a, b, c, d; } Flags;

extern File g_save_file_sizes[];
extern int g_work_ram;
extern Flags g_system_pad_merged[];
extern int g_system_autosave_on;
extern char g_vmu_save_error_msg[];
extern int g_save_data_size;
extern int g_save_load_buffer[], g_vmu_lcd_blank_image[];
extern Part g_save_layout[];
extern char g_vmu_save_icon[];
extern Side g_pad_config[];
extern short g_player_ports[];
extern unsigned char g_system_port_types[];
extern int vmu_is_ready(int unit);
extern int vmu_extract_backup_data(int file, int buffer);
extern void vmu_lcd_draw_frame(int slot, int frame, int *image, int unused);
extern void vmu_load_backup_file(int kind, int buffer, int unit, int done, int *name);
extern void option_apply_all(void);
extern void option_reset_all(void);
extern void sound_load_console_mode(void);
extern void save_reset_records(void);
extern void mem_copy_aligned(char *to, char *from, int size);
extern void save_encode_block(int file, char *data, int size);
extern int save_decode_block(char *data, int file, int size);
extern void pad_config_store_keys(int side, int mode, Pair *pair);
extern void input_apply_button_layout(int side, int mode, int list);
extern void debug_print_stub(char *format, ...);
extern int ranking_build_upload_page(int file, int buffer);
extern int vmu_save_backup_image(int kind, int size, int file, int buffer, int unit, int *done);
extern int vmu_check_file_exists(int unit, int file);
extern int buGetDiskFree(int unit, int block_size);
extern int vmu_save_file(int unit, int a, int b, int c, int d);
void save_pack_data(int file);
int save_unpack_data(int file);

typedef struct { char unk_00[20]; int icon_count; int unk_18; int size; } FileKind;

extern FileKind g_save_file_kinds[];
extern char *g_memcard_messages[];
#define TAB(n) (g_memcard_messages + lang)[(n) * 4]
extern Task g_option_pages[];
extern char *g_vmu_slot_labels[], *g_save_load_labels[];
typedef struct {
    char unk_000[0xD4];
    int blink;
    char unk_0D8[0xEC - 0xD8];
    int language;                   /* 0x0EC, 1 and up */
    char unk_0F0[0x1EC - 0xF0];
    int unk_1EC;
    char unk_1F0[0x214 - 0x1F0];
    int settings_changed;
} Global;

extern Global g_system;
extern char g_memcard_text_style[], g_memcard_port_fmt[], g_memcard_missing_text[], g_memcard_action_prompt_fmt[], g_memcard_confirm_buttons_text[];
extern int buCalcBackupFileSize(int icon_count, int visual_type, int size);
extern int ranking_get_upload_page_size(void);
extern void sound_play_se(int kind, int number, int arg, int voice);
extern void unlock_notice_init(int kind, int id, void *work, Flags *pad);
extern int unlock_notice_update(void);
extern void menu_draw_pulse_panel(float x, float y, float z, float width, float height, unsigned int value);
extern void menu_draw_arrows(float x, float y, float z, float w, float h, float gap, int buttons, int size, unsigned int color);
extern void menu_message_draw(Message *message, void *unused, float z, float scale);
extern void text_reset(void);
extern void text_printf(char *format, ...);
extern void text_printf_centered(float x, float y, char *format, ...);
extern void option_set_help(int text, unsigned int color);
int save_write_file(int unit, int kind, int *done);
void save_begin_load(int unit, int done);
int save_finish_load(void);

int option_memcard_open(void)
{
    register StageState *s;
    register char *memory;
    register Texture *texture;
    int i;
    register Message *message;

    s = &g_option_menu;
    s->state = 0;
    s->progress = 0;
    s->model_angle = 0.0f;
    s->frames_left = 0;
    s->unk_34 = 0;
    g_option_memcard_page_flags->flags &= ~48;
    while (!s->ready)
        game_exit_if_requested();
    if (!s->file[0]) {
        option_locate_model_files();
        memory = s->memory;
        texture = g_option_model_textures;
        for (i = 0; i < 3; i++) {
            memory = model_unpack_shape(&s->model[i], memory, s->file[i], texture);
            texture++;
        }
        s->memory = memory;
        s->font = memory;
    }
    option_memcard_set_camera();
    message = s->message;
    menu_message_init(message, 4, s->font, 0, 320.0f, 260.0f, 0xFFE0E0E0, 1);
    menu_message_init(message + 1, 5, s->font, 0, 320.0f, 284.0f, 0xFFE0E0E0, 1);
    return 0;
}

int option_memcard_reset_state(void)
{
    StageState *s = &g_option_menu;

    s->state = 0;
    s->progress = 0;
    s->model_angle = 0.0f;
    s->frames_left = 0;
    return 0;
}

void option_memcard_set_camera(void)
{
    g_camera_state.mode = 23;
    g_camera_state.distance = 0.5666f;
    g_camera_state.pitch = 0.075f;
    g_camera_state.unk_A8 = 0.0f;
    g_camera_state.yaw = 0.0f;
    g_camera_state.x = 0.0f;
    g_camera_state.y = 0.94f;
    g_camera_state.z = 0.0f;
}

void option_memcard_draw_model(int id, int unused, float angle)
{
    Model *model = g_option_models.model[id];
    register Mtx *mtx = model->mtx;
    register Joint *j = (Joint *)model + 1;
    register int i;

    for (i = 0; i < model->njoint; i++, j++) {
        if (i == 0) {
            math_mtx_rot_zyx_bams(&mtx[i], j->rx, j->ry + (int)(angle * 65536.0f), j->rz);
            mtx[i].m30 = 0.0f;
            mtx[i].m31 = 0.9f;
            mtx[i].m32 = 0.0f;
            mtx[i].m03 = mtx[i].m13 = mtx[i].m23 = 1.0f;
        } else {
            math_mtx_rot_zyx_bams(&mtx[i], j->rx, j->ry, j->rz);
            mtx[i].m30 = j->px / 16000.0f;
            mtx[i].m31 = j->py / 16000.0f;
            mtx[i].m32 = j->pz / 16000.0f;
            mtx[i].m03 = mtx[i].m13 = mtx[i].m23 = mtx[i].m33 = 1.0f;
            math_mtx_mul(&mtx[i], &mtx[j->parent], &mtx[i]);
        }
    }
    model_draw_shape_old_format(model, g_option_model_light);
}

/* The memory unit page: picks a unit, asks, saves or loads, and draws it all. */
int option_memcard_update(void)
{
    register StageState *s;
    register Task *task;
    Message *message;
    register int unit;
    register int held;
    register int loading;
    register int units;
    int i;
    int lang;
    int others;
    int pressed;
    int sound;
    int file;
    int size;
    int text;
    float width;
    Flags *pad;
    int d1, d2, d3, d4, d5, d6, d7, d8; /* only in code that never runs */
    register float x;
    register float y;
    float z;
    float one;
    int direction;
    int bit;

    lang = g_system.language - 1;
    s = &g_option_menu;
    s->model_angle *= 0.8f;
    task = &g_option_pages[s->menu];
    message = s->message;
    units = 0;
    for (i = 0; i < 8; i++)
        if (vmu_is_ready(i))
            units |= 1 << i;
    loading = s->loading;
    unit = s->picked_unit;
    pad = g_system_pad_merged;
    pad->a;                         /* read, but not used */
    pressed = pad->b;
    held = pad->d;
    if (s->state == 0) {
        if (held & 1024)
            direction = 1;
        else if (held & 2048)
            direction = -1;
        else
            direction = 0;
    } else
        direction = 0;
    others = units;
    if (units) {
        for (;;) {
            unit = (unit + direction) & 7;
            bit = 1 << unit;
            if (others & bit) {
                others &= ~bit;
                break;
            }
            if (direction == 0)
                direction = 1;
        }
    }
    if (s->state == 0 && s->picked_unit != unit) {
        sound_play_se(3, 36, 0, 4);
        s->picked_unit = unit;
        option_memcard_reset_state();
        task->flags &= ~16;
    }
    switch (s->state) {
    case 0:
        if ((pressed & 0x8000) && units) {
            task->flags |= 16;
            if (loading == 0) {
                s->file_kind = 0;
                sound = 38;
                file = s->file_kind;
                if (0) s->size = pressed; /* SHC regalloc barrier */
                if (vmu_check_file_exists(unit, file)) {
                    size = g_save_file_sizes[file].size;
                    if (0) s->size = 1; /* SHC regalloc barrier */
                    if (buGetDiskFree(unit, 0) < size) {
                        s->state = 4;
                        s->frames_left = 100;
                        TAB(2)[37] = size / 10 + '0';
                        TAB(2)[38] = size % 10 + '0';
                        if (TAB(2)[37] == '0')
                            TAB(2)[37] = ' ';
                        message[0].text = TAB(2);
                        message[1].text = TAB(11);
                        sound = 50;
                    } else {
                        s->state = 1;
                        s->frames_left = 0;
                        message[0].text = TAB(1);
                        message[1].text = TAB(10);
                    }
                } else {
                    s->state = 1;
                    s->frames_left = 0;
                    message[0].text = TAB(0);
                    message[1].text = TAB(10);
                }
                sound_play_se(3, sound, 0, 0);
            } else if (loading == 1) {
                if (vmu_check_file_exists(unit, 0)) {
                    s->state = 4;
                    if (0) { d7 = s->size; d8 = s->size; s->size = d7; pad->a = d8; } /* SHC regalloc barrier */
                    s->frames_left = 100;
                    message[0].text = TAB(12);
                    message[1].text = TAB(11);
                    sound_play_se(3, 50, 0, 0);
                } else {
                    s->state = 1;
                    s->frames_left = 0;
                    message[0].text = TAB(13);
                    message[1].text = TAB(10);
                    sound_play_se(3, 38, 0, 0);
                }
            }
        }
        break;
    case 1:
        if (units) {
            if (pressed & 0x8000) {
                s->progress = 2;
                g_system.unk_1EC = 2;
                if (loading == 0) {
                    save_write_file(unit, s->file_kind, &s->progress);
                    message[0].text = TAB(7);
                } else {
                    save_begin_load(unit, (int)&s->progress);
                    message[0].text = TAB(4);
                }
                s->state = 2;
                s->frames_left = 100;
                message[1].text = TAB(3);
                sound_play_se(3, 37, 0, 0);
            } else if (pressed & 32) {
                s->state = 0;
                s->frames_left = 30;
                sound_play_se(3, 49, 0, 0);
            }
        } else {
            s->state = 0;
            s->frames_left = 0;
        }
        break;
    case 2:
        if (g_system.blink)
            s->model_angle += 0.4f;
        if (s->frames_left == 0) {
            if (s->progress < 0) {
                s->state = 4;
                s->progress = 0;
                s->frames_left = 100;
                if (loading == 0)
                    message[0].text = TAB(9);
                else
                    message[0].text = TAB(6);
                message[1].text = TAB(11);
                if (!(unit & 1))
                    vmu_lcd_draw_frame(unit / 2, 0, g_vmu_lcd_blank_image, 0);
            } else if (s->progress == 3) {
                s->state = 3;
                s->frames_left = 100;
                if (loading == 0)
                    message[0].text = TAB(8);
                else
                    message[0].text = TAB(5);
                message[1].text = TAB(11);
                if (loading == 1 && save_finish_load() < 0) {
                    s->state = 4;
                    s->progress = 0;
                    s->frames_left = 100;
                    message[0].text = TAB(6);
                    message[1].text = TAB(11);
                    if (!(unit & 1))
                        vmu_lcd_draw_frame(unit / 2, 0, g_vmu_lcd_blank_image, 0);
                    if (0) ; /* SHC regalloc barrier */
                }
            }
        }
        break;
    case 3:
        if (loading == 1) {
            option_apply_all();
            sound_load_console_mode();
        }
        s->progress = 0;
        s->state = 4;
        s->unit = unit;
        g_system.settings_changed = 0;
        if (!(unit & 1))
            vmu_lcd_draw_frame(unit / 2, 0, g_vmu_lcd_blank_image, 0);
        break;
    case 4:
        g_system.unk_1EC = 0;
        if (pressed & 32) {
            if (s->unk_34) {
                s->state = 5;
                s->frames_left = 0;
                g_system.settings_changed = 1;
            } else {
                s->state = 0;
                s->frames_left = 30;
                sound_play_se(3, 49, 0, 0);
            }
        }
        break;
    case 5:
        if (s->unk_34 & 1) {
            s->state = 6;
            unlock_notice_init(0, 19, s->font, pad);
            s->unk_34 &= ~1;
            task->flags |= 32;
        } else if (s->unk_34 & 2) {
            s->state = 6;
            unlock_notice_init(5, 5, s->font, pad);
            s->unk_34 &= ~2;
            task->flags |= 32;
        } else {
            s->state = 0;
            s->frames_left = 30;
            s->loaded = 0;
        }
        break;
    case 6:
        if (unlock_notice_update()) {
            s->state = 5;
            task->flags &= ~32;
            while (0) ; /* SHC regalloc barrier */
        }
        break;
    }
    if (s->frames_left && (s->frames_left--, s->frames_left == 0) && s->state != 2) {
        if (s->unk_34) {
            s->state = 5;
            g_system.settings_changed = 1;
        } else {
            s->state = 0;
            task->flags &= ~16;
            message[0].unk_00 = 0;
            message[1].unk_00 = 0;
        }
    }
    if (!units) {
        unit = -1;
        s->model_angle = 0.0f;
    }
    if (s->state != 6 && s->state != 5) {
        x = 320.0f;
        y = 276.0f;
        one = 1.0f;
        z = unit >= 0 ? one : 1.0f / 0.0006f;
        menu_draw_pulse_panel(220.0f, 166.0f, z, 200.0f, 220.0f, 0xA0C08040);
        if (s->state)
            held = 0;
        if (others)
            menu_draw_arrows(x, y, 1.0f / 0.00062f, 160.0f, 32.0f, 16.0f, held, 12, 0xE0E00000);
        if (0) { d1 = s->size; s->size = d1; } /* SHC regalloc barrier */
        if (0) { d2 = s->size; s->size = d2; }
        if (0) { d3 = s->size; s->size = d3; }
        if (0) { d4 = s->size; s->size = d4; }
        if (0) { d5 = s->size; s->size = d5; }
        if (0) { d6 = s->size; s->size = d6; }
        while (0) ;
        text_reset();
        text_printf(g_memcard_text_style, one, 7);
        if (unit != -1)
            text_printf_centered(x, 176.0f, g_memcard_port_fmt, 0xFFE0E0E0, g_vmu_slot_labels[unit]);
        else if (g_system.blink)
            text_printf_centered(x, 260.0f, g_memcard_missing_text, 0xFFE07010);
        if (!s->state)
            text_printf_centered(x, 366.0f, g_memcard_action_prompt_fmt, 0xFFE0E0E0, g_save_load_labels[loading]);
        else {
            if (message[1].text == TAB(10))
                text_printf_centered(320.0f, 284.0f, g_memcard_confirm_buttons_text);
            menu_message_draw(&message[0], s->font, 1.0f / 0.0005f, one);
            menu_message_draw(&message[1], s->font, 1.0f / 0.0005f, one);
            menu_draw_pulse_panel(10.0f, 252.0f, 1.0f / 0.00058f, 620.0f, 64.0f, 0xA0C08080);
        }
        option_memcard_draw_model(2, held, s->model_angle);
        if (!loading) {
            if (s->state) ;
            option_set_help(37, 0xFFE8E8E8);
        }
    }
    return 0;
}

/* Work out how many blocks each kind of file takes. */
void save_calc_file_blocks(void)
{
    register FileKind *file;

    file = g_save_file_kinds;
    file->size = buCalcBackupFileSize(file->icon_count, 0, g_save_data_size);
    file++;
    file->size = buCalcBackupFileSize(file->icon_count, 0, ranking_get_upload_page_size());
    file++;
    file->size = buCalcBackupFileSize(file->icon_count, 0, 4);
}

/* The blocks a kind of file takes. */
int save_get_file_blocks(int file)
{
    return g_save_file_sizes[file].size;
}

/* Save a file (kind 1 is packed another way) to a memory unit. */
int save_write_file(int unit, int kind, int *done)
{
    Flags *flags;
    int file;
    int buffer;
    int size;
    int result;

    file = g_work_ram;
    file += 0x78c000;
    if (!(unit & 1))
        vmu_lcd_draw_frame(unit / 2, 2, g_vmu_lcd_blank_image, 0);
    flags = g_system_pad_merged;
    flags->b;                       /* read, but not used */
    switch (kind) {
    case 1:
        buffer = 2048;
        buffer += file;
        buffer += 31;
        buffer &= ~31;
        size = ranking_build_upload_page(file, buffer);
        break;
    default:
        save_pack_data(file);
        size = g_save_data_size;
        buffer = size;
        buffer += file;
        buffer += 31;
        buffer &= ~31;
        break;
    }
    result = vmu_save_backup_image(kind, size, file, buffer, unit, done);
    if (result < 0)
        debug_print_stub(g_vmu_save_error_msg);
    return result;
}

void save_begin_load(int unit, int done)
{
    int file;
    int size;

    file = g_work_ram;
    file += 0x78c000;
    if (!(unit & 1))
        vmu_lcd_draw_frame(unit / 2, 1, g_vmu_lcd_blank_image, 0);
    size = g_save_data_size;
    size += file;
    size += 31;
    size &= ~31;
    vmu_load_backup_file(0, size, unit, done, g_save_load_buffer);
}

int save_finish_load(void)
{
    int file;
    int result;

    file = g_work_ram;
    file += 0x78c000;
    result = vmu_extract_backup_data(file, (g_save_data_size + file + 31) & ~31);
    if (result >= 0)
        result = save_unpack_data(file);
    return result;
}

int save_autosave_write(int file, int *done)
{
    register int tries;
    register Stage *stage;
    int size;
    int buffer;
    register int unit;
    register int result;

    if (g_system_autosave_on) {
        stage = &g_option_menu;
        unit = stage->unit;
        if (!vmu_is_ready(unit)) {
            for (tries = 1; tries > 0; tries--) {
                for (unit = 0; unit < 8; unit++)
                    if (vmu_is_ready(unit))
                        break;
                if (unit != 8)
                    break;
            }
        }
        if (unit != 8) {
            if (!(unit & 1))
                vmu_lcd_draw_frame(unit / 2, 2, g_vmu_lcd_blank_image, 0);
            save_pack_data(file);
            size = g_save_data_size;
            buffer = size;
            buffer += file;
            buffer += 31;
            buffer &= ~31;
            result = vmu_save_backup_image(0, size, file, buffer, unit, done);
        } else
            result = -1;
        if (!result) {
            result = unit;
            stage->unit = unit;
        } else
            result = -1;
    } else
        result = -1;
    return result;
}

/* The memory unit to save a file on: -1 without one, -2 without enough room. */
int save_find_target_unit(int file)
{
    register int size;
    register int tries;
    register int unit;
    register Stage *stage;

    stage = &g_option_menu;
    unit = stage->unit;
    if (!vmu_is_ready(unit)) {
        for (tries = 1; tries > 0; tries--) {
            for (unit = 0; unit < 8; unit++) {
                if (vmu_is_ready(unit))
                    break;
            }
            if (unit != 8)
                break;
        }
    }
    if (unit == 8)
        unit = -1;
    else {
        if (vmu_check_file_exists(unit, file)) {
            size = buGetDiskFree(unit, 0);
            if (size < save_get_file_blocks(file))
                unit = -2;
        }
    }
    return unit;
}

int save_write_raw_file(int a, int b, int c, int d)
{
    register Stage *stage;
    register int unit;
    register int tries;
    register int result;

    stage = &g_option_menu;
    unit = stage->unit;
    if (!vmu_is_ready(unit)) {
        for (tries = 1; tries > 0; tries--) {
            for (unit = 0; unit < 8; unit++)
                if (vmu_is_ready(unit))
                    break;
            if (unit != 8)
                break;
        }
    }
    if (unit != 8)
        result = vmu_save_file(unit, a, b, c, d);
    else
        result = -1;
    if (!result)
        result = unit;
    else
        result = -1;
    return result;
}

int save_autoload_begin(int file, int done)
{
    register Stage *stage;
    register int unit;
    register int tries;
    register int buffer;
    int size;
    int result;

    stage = &g_option_menu;
    unit = stage->unit;
    if (!vmu_is_ready(unit)) {
        for (tries = 1; tries > 0; tries--) {
            for (unit = 0; unit < 8; unit++)
                if (vmu_is_ready(unit))
                    break;
            if (unit != 8)
                break;
        }
    }
    if (unit != 8) {
        size = g_save_data_size;
        buffer = file;
        buffer += size;
        buffer += 31;
        buffer &= ~31;
        if (!(unit & 1))
            vmu_lcd_draw_frame(unit / 2, 1, g_vmu_lcd_blank_image, 0);
        vmu_load_backup_file(0, buffer, unit, done, g_save_load_buffer);
        result = unit;
        stage->unit = unit;
    } else
        result = -1;
    return result;
}

int save_autoload_finish(int file)
{
    int result;
    Stage *stage;
    int size;

    stage = &g_option_menu;
    size = stage->size;
    size += file;
    size += 31;
    size &= ~31;
    result = vmu_extract_backup_data(file, size);
    if (result >= 0)
        result = save_unpack_data(file);
    if (result >= 0) {
        option_apply_all();
        sound_load_console_mode();
    } else {
        option_reset_all();
        sound_load_console_mode();
        save_reset_records();
    }
    return result;
}

/* Gather everything to be saved and seal it. */
void save_pack_data(int file)
{
    MenuItem *table;
    register char *data;
    register Part *part;
    register int size;
    register int count;
    register int bytes;
    register char *to;
    register MenuItem *option;
    register char *start;

    size = g_save_data_size;
    start = (char *)(file + size);
    data = start;
    for (part = g_save_layout, table = g_option_items; part->data; part++) {
        switch (part->kind) {
        case 0:
            option = table;
            table->value;           /* read, but not used */
            to = data;
            for (count = part->count; count > 0; count--) {
                *to++ = option->value;
                option++;
            }
            data = to;
            break;
        case 1:
            bytes = part->size * part->count;
            mem_copy_aligned(data, part->data, bytes);
            data += bytes;
            break;
        default:
            break;
        }
    }
    save_encode_block(file, start, size - 10);
}

/* Check loaded data and spread it out again. */
int save_unpack_data(int file)
{
    char *data;
    register Part *part;
    int size;
    int count;
    register int bytes;
    register unsigned char *from;
    register MenuItem *option;
    register Side *side;
    register int i;
    register int mode;
    register int flags;
    int result;
    MenuItem *table;

    size = g_save_data_size;
    data = (char *)(file + size);
    result = save_decode_block(data, file, size - 10);
    if (result)
        return result;
    for (part = g_save_layout, table = g_option_items; part->data; part++) {
        switch (part->kind) {
        case 0:
            count = part->count;
            option = table;
            table->value;           /* read, but not used */
            from = (unsigned char *)data;
            while (count > 0) {
                option->value = *from++;
                option++;
                count--;
            }
            data = (char *)from;
            break;
        case 1:
            if (part->data != g_vmu_save_icon) {
                bytes = part->size * part->count;
                mem_copy_aligned(part->data, data, bytes);
                data += bytes;
            }
            break;
        default:
            break;
        }
    }
    side = g_pad_config;
    for (i = 0; i < 2; i++) {
        flags = g_player_ports[i];
        if (flags >= 0) {
            flags = (unsigned char)((char *)g_system_port_types)[flags];
            if (flags == 5)
                mode = 2;
            else if (flags & 0x80)
                mode = 1;
            else
                mode = 0;
            if (mode != 2) {
                pad_config_store_keys(i, mode, &side->pair[mode]);
                input_apply_button_layout(i, mode, side->list[mode]);
            }
        }
        side++;
    }
    return result;
}

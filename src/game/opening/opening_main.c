/* @unit 8c0d5fc0-8c0d6d40 -round=zero -speed */
/* Scene set-up task: per-frame update, buffer layout, and loading of the models, cameras and textures. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

#define LOAD_START_DELAY 10
#define LOAD_ERROR_FRAMES 180
#define HUMAN_BUFFER_SIZE 0x2A000
#define IMAGE_BUFFER_SIZE 0x50000
#define FACE_BUFFER_SIZE 0x5000
#define MOTION_BUFFER_SIZE 0x1A0000
#define HUMAN_AREA_SIZE 0x1C0000
#define TEXTURE_AREA_SIZE 0x1B0000
#define WORK_AREA_SIZE 0xD0000
#define TASK_COUNT 256
#define CHARACTERS_PER_COSTUME 20
#define STATUS_X 524.0f

typedef struct {
    int cur, target, count, on;
} LoadStatus;
typedef struct {
    int unk_0, unk_4;
} Pair;
typedef struct {
    int unk_0, unk_4, unk_8, unk_C, unk_10;
} SlotRow;
typedef struct {
    LoadStatus human, weapon, motion, texture;
    char pad_040[0x290 - 0x40];
    int frame;
    int unk_294[36];
    int cur, next, unk_32C, unk_330, unk_334, unk_338, unk_33C, unk_340;
    Pair unk_344[2];
    Pair unk_354[2];
    char *human_buffers[2], *unk_36C[2], *unk_374[2];
    unsigned int motion_buffer, human_buffer;
    char pad_384[0x38C - 0x384];
    unsigned int texture_buffer, work_buffer, unk_394, unk_398, unk_39C;
    char pad_3A0[0x3AC - 0x3A0];
    unsigned int memory_limit;
    int tex[20];
    int unk_400[36];
    float ground_scroll_speed;
    int unk_494, unk_498;
    SlotRow slot[34];
    int bgm_43_started, bgm_44_started, bgm_45_started, unk_750, unk_754, unk_758, skip_motion_load,
        unk_760, unk_764, stop_scene;
    Task *event_driver;
    int unk_770, unk_774, result;
    char pad_77C[0x7BC - 0x77C];
    int unk_7BC;
    int unk_7C0[16];
    int unk_800;
    char pad_804[0x908 - 0x804];
    int unk_908, unk_90C;
    float unk_910, unk_914, unk_918;
    int unk_91C;
    float unk_920;
    int effect_pool, load_error_frames;
    char pad_92C[0x9AC - 0x92C];
    int start_delay, unk_9B0;
} OpeningState;
typedef struct {
    char pad_000[0xB4];
    int mode_time;
    char pad_B8[0xF8 - 0xB8];
    int all_costumes_on;
    char pad_FC[0x100 - 0xFC];
    int unk_100;
    char pad_104[0x118 - 0x104];
    int paused, unk_11C;
    char pad_120[0x150 - 0x120];
    int stage_draw_flags;
    char pad_154[0x16C - 0x154];
    int fighter_alpha[2];
    char pad_174[0x308 - 0x174];
    float light_level;
    char pad_30C[0x324 - 0x30C];
    short unk_324, unk_326, unk_328, unk_32A, unk_32C, unk_32E, unk_330, unk_332, unk_334;
} SystemState;
typedef struct {
    char pad_0000[0x1BC];
    short unk_01BC, unk_01BE, unk_01C0;
    char pad_01C2[0x1CC - 0x1C2];
    short fade;
    char pad_01CE[0x45DC - 0x1CE];
} FighterModelState;

typedef struct {
    unsigned short held;
    unsigned short pressed;
} Pad;

typedef struct {
    char pad_00[56];
} Scratch;

extern SystemState g_system;
extern FighterModelState g_fighter_models[2];
extern int g_effect_pool, g_match_paused;
extern unsigned int g_work_ram;
extern unsigned short g_system_pads;
extern Pad *g_match_pads;
extern int g_system_stage_draw_flags;
extern int g_system_build_type;
extern char g_opening_no_music_mode_fmt[];
extern char g_camera_matrix[];
extern void task_run_all(void), bgm_stop(void), sound_stop_effects(void), midi_stop_songs(void);
extern void sound_stop_all(void), file_queue_abort(void), kmSetAutoSortMode(int on);
extern void render_clear_scene(void), input_stop_all_vibration(void), bgm_play(int n);
extern void camera_apply_smoothed(void), camera_build_view_matrix(void),
    render_set_camera_matrix(char *p);
extern char g_opening_status_title_fmt[], g_opening_status_weapon_fmt[],
    g_opening_status_human_fmt[], g_opening_status_motion_fmt[], g_opening_status_texture_fmt[];
extern void debug_text_print_stub(char *format, ...);

void opening_update_load_status(void)
{
    OpeningState *state = (OpeningState *)&g_opening_state;
    SystemState *system_state = &g_system;

    if (system_state->mode_time == 0) {
        state->weapon.cur = 0;
        state->human.cur = 0;
        state->texture.cur = 0;
    }
    if (state->weapon.cur == state->weapon.target && state->weapon.on == 1)
        state->weapon.on = 0;
    if (state->human.cur == state->human.target && state->human.on == 1)
        state->human.on = 0;
    if (state->motion.cur == 1 && state->motion.on == 1)
        state->motion.on = 0;
    if (state->texture.cur == state->texture.target && state->texture.on == 1)
        state->texture.on = 0;
    if (state->human.on)
        state->human.count++;
    if (state->weapon.on)
        state->weapon.count++;
    if (state->motion.on)
        state->motion.count++;
    if (state->texture.on)
        state->texture.count++;
    if (system_state->all_costumes_on >= 1) {
        void (*print)(char *, ...) = debug_text_print_stub;

        print(g_opening_status_title_fmt, STATUS_X, 360.0f);
        print(g_opening_status_weapon_fmt, STATUS_X, 372.0f, state->weapon.count);
        print(g_opening_status_human_fmt, STATUS_X, 384.0f, state->human.count);
        print(g_opening_status_motion_fmt, STATUS_X, 396.0f, state->motion.count);
        print(g_opening_status_texture_fmt, STATUS_X, 408.0f, state->texture.count);
    }
}

void opening_read_debug_buttons(void)
{
    OpeningState *state = (OpeningState *)&g_opening_state;
    unsigned short *pads = &g_system_pads;
    unsigned int on;

    on = *pads;
    on = on & 12 ? 1 : 0;
    if (0) /* SHC regalloc barrier */
        on++;
    state->unk_758 = on;
    state->skip_motion_load = on;
}

/* Runs one frame of the opening movie. Returns 0 while it goes on, -1 when a player presses Start, and 1 at the
 * end or 180 frames after a load error. */
int opening_update(void)
{
    OpeningState *state = (OpeningState *)&g_opening_state;
    Fighter *fighter_1p, *fighter_2p, *error_fighter_1p, *error_fighter_2p;
    Pad **pads;
    Pad *pad;
    unsigned int buttons;
    Scratch work;

    if (state->start_delay < LOAD_START_DELAY) {
        state->start_delay++;
        return 0;
    }
    opening_update_load_status();
    pads = &g_match_pads;
    pad = *pads;
    buttons = pad->pressed;
    /* Start leaves the movie. */
    if (buttons & SC_PAD_START)
        state->result = -1;
    /* Run the tasks of the scenes; once there is a result, clean up instead. */
    if (state->result == 0) {
        if (state->load_error_frames == 0)
            task_run_all();
    } else {
        fighter_1p = &g_fighters[0];
        fighter_2p = &g_fighters[1];
        fighter_1p->active = fighter_2p->active = 0;
        fighter_1p->character = SC_CHAR_MITSURUGI;
        fighter_2p->character = SC_CHAR_MITSURUGI;
        fighter_1p->costume = 0;
        fighter_2p->costume = 0;
        g_effect_pool = state->effect_pool;
        bgm_stop();
        sound_stop_effects();
        midi_stop_songs();
        sound_stop_all();
        file_queue_abort();
        kmSetAutoSortMode(1);
        g_system_stage_draw_flags = 0;
        g_fighter_models[0].unk_01BC = 0;
        g_fighter_models[0].unk_01C0 = 0;
        g_fighter_models[1].unk_01BC = 0;
        g_fighter_models[1].unk_01C0 = 0;
        g_camera_state.mode = SC_CAM_OFF;
        render_clear_scene();
        input_stop_all_vibration();
        return state->result;
    }
    /* After a load error the screen stays for three seconds. */
    if (state->load_error_frames) {
        if (state->load_error_frames == 1)
            bgm_stop();
        state->load_error_frames++;
        if (state->load_error_frames >= LOAD_ERROR_FRAMES) {
            error_fighter_2p = &g_fighters[1];
            error_fighter_1p = &g_fighters[0];
            error_fighter_1p->active = error_fighter_2p->active = 0;
            error_fighter_1p->character = SC_CHAR_MITSURUGI;
            error_fighter_2p->character = SC_CHAR_MITSURUGI;
            error_fighter_1p->costume = 0;
            error_fighter_2p->costume = 0;
            g_effect_pool = state->effect_pool;
            bgm_stop();
            sound_stop_effects();
            midi_stop_songs();
            sound_stop_all();
            file_queue_abort();
            return 1;
        }
    }
    /* The music has three parts, which start with certain scenes. */
    if (g_system_build_type == 5) {
        debug_text_print_stub(g_opening_no_music_mode_fmt, 500.0f, 16.0f);
    } else {
        if (state->cur == 2 && state->bgm_43_started != 1) {
            state->bgm_43_started = 1;
            bgm_play(SC_BGM_OPENING_1);
        }
        if (state->cur == 6 && state->bgm_44_started != 1) {
            state->bgm_44_started = 1;
            bgm_play(SC_BGM_OPENING_2);
        }
        if (state->cur == 12 && state->bgm_45_started != 1 && state->frame == 316) {
            state->bgm_45_started = 1;
            bgm_stop();
            bgm_play(SC_BGM_OPENING_3);
        }
    }
    /* The camera. */
    camera_apply_smoothed();
    camera_build_view_matrix();
    render_set_camera_matrix(g_camera_matrix);
    return 0;
}

char *opening_alloc_human_buffers(char *buffer)
{
    OpeningState *state = (OpeningState *)&g_opening_state;
    char *next = buffer;

    state->human_buffers[0] = buffer;
    next += HUMAN_BUFFER_SIZE;
    if (0) /* SHC regalloc barrier */
        debug_text_print_stub(0, state);
    state->human_buffers[1] = next;
    next += HUMAN_BUFFER_SIZE;
    return next;
}

char *opening_alloc_image_buffers(char *buffer)
{
    SceneState *scene = &g_opening_state;
    char *next = buffer;

    scene->image_buffers[0] = buffer;
    next += IMAGE_BUFFER_SIZE;
    if (0)
        debug_print_stub(0, scene); /* SHC regalloc barrier */
    scene->image_buffers[1] = next;
    next += IMAGE_BUFFER_SIZE;
    return next;
}

char *opening_alloc_face_buffers(char *buffer)
{
    SceneState *scene = &g_opening_state;
    char *next = buffer;

    scene->face_buffers[0] = buffer;
    next += FACE_BUFFER_SIZE;
    if (0)
        debug_print_stub(0, scene); /* SHC regalloc barrier */
    scene->face_buffers[1] = next;
    next += FACE_BUFFER_SIZE;
    return next;
}

extern char g_opening_max_address_debug_fmt[], g_opening_motion_size_debug_fmt[],
    g_opening_event_driver_task_name[];
extern void file_queue_clear(void), game_exit_if_requested(void),
    opening_init_character_scene_map(void), opening_prepare_cast(void),
    opening_run_event_driver(void);
extern void sound_read_midi_pack(unsigned int p, int n, int *done),
    sound_download_midi_pack(unsigned int p);
extern unsigned int task_pool_init(unsigned int p, int n);
extern unsigned int archive_read_file(int a, int b, int c, unsigned int d, int e, void *f);
extern void opening_request_textures(void);

/* same layout as Fighter; only the field at 79EC is needed */
typedef struct {
    char pad_0000[0x79EC];
    float unk_79EC;
    char pad_79F0[0x86DC - 0x79F0];
} FighterPos;

#define ALIGN(x) x = (x + 31) & ~31

typedef struct {
    char data[0x78F800];
    char tail;
} Arena;

/* Sets up the opening movie: loads the sounds, clears the state, divides the memory between motions, characters,
 * textures and work areas, and starts the task that creates all the others. */
void opening_init(void)
{
    OpeningState *state = (OpeningState *)&g_opening_state;
    SystemState *sys;
    unsigned int current;
    int done;
    int start;
    int mode;
    int log_enabled = 0;
    unsigned int work;
    int max, size, i;
    Task *driver;
    current = g_work_ram;
    file_queue_clear();
    sys = &g_system;
    sys->paused = 0;
    g_match_paused = 0;
    sys->unk_11C = 0;
    sys->unk_324 = 0;
    sys->unk_326 = 0;
    sys->unk_328 = 255;
    sys->unk_330 = 0;
    sys->unk_332 = 0;
    sys->unk_334 = 0;
    sys->fighter_alpha[0] = sys->fighter_alpha[1] = 255;
    g_fighter_models[0].fade = 0;
    g_fighter_models[1].fade = 0;
    state->effect_pool = g_effect_pool;
    sys->light_level = 1.0f;
    /* The sounds. */
    work = g_work_ram;
    done = 0;
    sound_read_midi_pack(work, 1, &done);
    while (done == 0)
        game_exit_if_requested();
    if (sys->unk_100 == 1)
        return;
    sound_download_midi_pack(work);
    /* Who plays in which scene. */
    opening_init_character_scene_map();
    opening_prepare_cast();
    state->human.cur = state->human.target = state->human.count = state->human.on = 0;
    state->weapon.cur = state->weapon.target = state->weapon.count = state->weapon.on = 0;
    state->motion.cur = state->motion.target = state->motion.count = state->motion.on = 0;
    state->texture.cur = state->texture.count = state->texture.target = state->texture.on = 0;
    state->frame = 0;
    for (i = 0; i < 36; i++)
        state->unk_294[i] = 0;
    state->cur = 0;
    state->next = state->cur + 1;
    state->unk_32C = 0;
    state->unk_330 = 0;
    state->unk_334 = 0;
    state->unk_338 = 0;
    state->unk_33C = 0;
    state->unk_340 = 0;
    state->unk_344[0].unk_0 = 0;
    state->unk_344[1].unk_0 = 0;
    state->unk_354[0].unk_0 = 0;
    state->unk_354[1].unk_0 = 0;
    for (i = 0; i < 20; i++)
        state->tex[i] = 0;
    for (i = 0; i < 36; i++)
        state->unk_400[i] = 0;
    state->ground_scroll_speed = 4.0f;
    state->unk_494 = state->unk_498 = 0;
    for (i = 0; i < 34; i++) {
        state->slot[i].unk_0 = state->slot[i].unk_4 = 0;
        state->slot[i].unk_8 = state->slot[i].unk_C = 0;
        state->slot[i].unk_10 = 0;
    }
    state->bgm_43_started = 0;
    state->bgm_44_started = 0;
    state->bgm_45_started = 0;
    state->unk_750 = 0;
    state->unk_754 = 0;
    state->unk_758 = state->skip_motion_load = 0;
    state->unk_760 = 0;
    state->unk_764 = 0;
    state->stop_scene = 0;
    state->unk_770 = 0;
    state->unk_774 = 0;
    state->result = 0;
    for (i = 0; i < 16; i++)
        state->unk_7C0[i] = 0;
    state->unk_7BC = 0;
    state->unk_800 = 0;
    state->unk_908 = state->unk_90C = 0;
    state->unk_918 = 1.0f;
    state->unk_910 = state->unk_914 = 0.0f;
    state->unk_91C = 0;
    state->unk_920 = 1.0f;
    state->start_delay = state->unk_9B0 = 0;
    state->load_error_frames = 0;
    state->memory_limit = (unsigned int)&((Arena *)g_work_ram)->tail;
    /* The memory. */
    current = task_pool_init(current, TASK_COUNT);
    start = current;
    current = (unsigned int)opening_alloc_human_buffers((char *)current);
    current = (unsigned int)opening_alloc_image_buffers((char *)current);
    current = (unsigned int)opening_alloc_face_buffers((char *)current);
    if (log_enabled)
        debug_print_stub(g_opening_max_address_debug_fmt, state->memory_limit);
    max = state->memory_limit - start;
    if (0) /* SHC regalloc barrier */
        debug_log_stub(0, max);
    if (0) /* SHC regalloc barrier */
        goto skip;
    max = MOTION_BUFFER_SIZE;
skip:
    if (0)
        debug_log_stub(0, g_work_ram); /* SHC regalloc barrier */
    state->motion_buffer = current;
    ALIGN(state->motion_buffer);
    if (0)
        state->human.target = done; /* SHC regalloc barrier */
    state->human_buffer = state->motion_buffer + max;
    ALIGN(state->human_buffer);
    state->texture_buffer = state->human_buffer + HUMAN_AREA_SIZE;
    ALIGN(state->texture_buffer);
    state->work_buffer = state->texture_buffer + TEXTURE_AREA_SIZE;
    ALIGN(state->work_buffer);
    state->unk_398 = state->work_buffer;
    state->unk_39C = state->work_buffer + WORK_AREA_SIZE;
    state->unk_394 = state->work_buffer;
    if (0)
        sys->unk_324 = 5; /* SHC regalloc barrier */
    state->unk_758 = 0;
    state->skip_motion_load = 0;
    ((FighterPos *)g_fighters)[0].unk_79EC = 0.0f;
    ((FighterPos *)g_fighters)[1].unk_79EC = 0.0f;
    if (state->skip_motion_load == 0) {
        current = state->motion_buffer;
        start = *(int *)&current;
        /* The motions. */
        current = archive_read_file(5, 61, 0, current, 0, &state->motion);
        size = *(int *)&current - start;
        if (log_enabled)
            debug_log_stub(g_opening_motion_size_debug_fmt, size, max);
        if (0)
            debug_log_stub(0); /* SHC regalloc barrier */
        if (size > max) {
        }
        if (0)
            debug_log_stub(0, size); /* SHC regalloc barrier */
        state->motion.on = 1;
        if (0)
            debug_log_stub(0, start); /* SHC regalloc barrier */
        if (0)
            debug_log_stub(0, current); /* SHC regalloc barrier */
    }
    opening_request_textures();
    if (0)
        debug_print_stub(0); /* SHC regalloc barrier */
    if (0)
        debug_print_stub(0); /* SHC regalloc barrier */
    state->unk_39C = current;
    driver = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_run_event_driver,
                         g_opening_event_driver_task_name);
    *(unsigned int *)&driver->frames = *(unsigned int *)&driver->param = 0;
    state->event_driver = driver;
    sys->stage_draw_flags = 0;
    kmSetAutoSortMode(0);
}
typedef struct {
    int time;
    int power;
    int freq;
} ShakeWork;
extern Fighter *g_menu_player;
extern int g_system_mode;
extern char g_opening_vibration_task_name[];
extern void input_start_vibration(int n, int a, int b);
extern void input_stop_vibration(int n);

void opening_update_vibration_task(void)
{
    Task *task = g_task_current;
    ShakeWork *w = (ShakeWork *)g_task_current_work;
    int port = g_menu_player->side;

    if (task->frames == 0)
        input_start_vibration(port, w->power, w->freq);
    task->frames++;
    w->time--;
    if (w->time == 0) {
        input_stop_vibration(port);
        task_destroy(task, SC_TASK_END);
    }
}

void opening_start_vibration(int time, int power, int freq)
{
    Task *task;
    ShakeWork *w;

    if (g_system_mode == SC_MODE_OPENING_THEATER) {
        task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_vibration_task,
                           g_opening_vibration_task_name);
        w = (ShakeWork *)(task + 1);
        w->time = time;
        w->power = power;
        w->freq = freq;
        task->frames = 0;
    }
}

extern void *archive_get_entry(int a, int b);
extern void camera_set_opening_tracks(int a, int b);

typedef struct {
    unsigned char pad_00[0x37c];
    int motion_buffer;
    unsigned char pad_380[0x20];
    int motions;
    int camera_tracks;
    unsigned char pad_3a8[0x75c - 0x3a8];
    int skip_motion_load;
    int unk_760;
} MotionPackState;

void opening_bind_motion_pack(void)
{
    MotionPackState *pack_state = (MotionPackState *)&g_opening_state;
    int x = pack_state->motion_buffer;
    if (pack_state->skip_motion_load != 1) {
        pack_state->motions = (int)archive_get_entry(x, 0);
        pack_state->camera_tracks = (int)archive_get_entry(x, 1);
        pack_state->unk_760 = 0x10000;
        camera_set_opening_tracks(pack_state->camera_tracks, pack_state->unk_760);
    }
}

typedef struct {
    int unk_00, character, costume, unk_0C;
    unsigned int buffer;
} HumanRequest;
typedef struct {
    int load_cur, load_target, load_count, load_on;
    unsigned char pad_10[0x30];
    HumanRequest sub;
    unsigned char pad_54[0x328 - 0x54];
    int next, unk_32c, unk_330;
    unsigned char pad_334[0x380 - 0x334];
    unsigned int human_buffer;
} HumanRequestState;
typedef struct {
    int unk_00, unk_04, human_count, character;
    unsigned char pad_10[0x330 - 0x10];
} SceneHumanDef;
extern int g_opening_scene_costumes[];
extern char g_opening_human_memory_over_msg[];

void opening_request_human(void)
{
    HumanRequestState *request_state;
    SceneHumanDef *human_def;
    HumanRequest *sub;
    unsigned int current;
    int start;

    request_state = (HumanRequestState *)&g_opening_state;
    human_def = &((SceneHumanDef *)g_opening_scene_table)
                    [g_opening_scene_def_ids[g_opening_scene_order[request_state->next]]];
    if (0)
        debug_print_stub(0, sub->character); /* SHC regalloc barrier */
    sub = &request_state->sub;
    current = request_state->human_buffer;
    start = *(int *)&current;
    request_state->load_cur = 0;
    request_state->unk_330 = 0;
    request_state->load_target = human_def->human_count;
    if (human_def->human_count > 0) {
        int id;
        int used;
        current = (current + SC_ALIGN_32) & ~SC_ALIGN_32;
        sub->buffer = current;
        sub->character = human_def->character;
        sub->costume = g_opening_scene_costumes[request_state->next];
        if (sub->character == SC_CHAR_INFERNO) {
            sub->costume = SC_COSTUME_EXTRA;
        }
        id = sub->costume * CHARACTERS_PER_COSTUME + sub->character - 1;
        if (sub->character >= 0) {
            current = archive_read_file(5, id, 0, current, 0, request_state);
        }
        used = *(int *)&current - start;
        if (used > HUMAN_AREA_SIZE) {
            debug_print_stub(g_opening_human_memory_over_msg);
        }
        request_state->load_count = 0;
        if (human_def->human_count > 0) {
            request_state->load_on = 1;
        }
    }
}

typedef struct {
    int unk_00, width, height, format, unk_10;
} TextureInfo;
typedef struct {
    int cur, target, count, on;
} TextureLoadStatus;
typedef struct {
    char pad_000[0x30];
    TextureLoadStatus load;
    char pad_040[0x100 - 0x40];
    TextureInfo cam[5];
    char pad_164[0x328 - 0x164];
    int next;
    char pad_32C[0x38C - 0x32C];
    unsigned int texture_buffer;
    char pad_390[0x39C - 0x390];
    int unk_39C;
    char pad_3A0[0x754 - 0x3A0];
    int texture_count;
} TextureRequestState;
typedef struct {
    char pad_000[0x30];
    int texture_file;
    int texture_count;
    struct {
        int unk_00, width, height, format;
    } textures[4];
    char pad_078[0x330 - 0x78];
} SceneTextureDef;

extern char g_opening_texture_load_request_msg[], g_opening_texture_size_debug_fmt[],
    g_opening_texture_memory_over_msg[], g_opening_texture_end_debug_fmt[];

void opening_request_textures(void)
{
    TextureRequestState *request_state = (TextureRequestState *)&g_opening_state;
    TextureInfo *texture_info = request_state->cam;
    SceneTextureDef *texture_def =
        &((SceneTextureDef *)g_opening_scene_table)
            [g_opening_scene_def_ids[g_opening_scene_order[request_state->next]]];
    unsigned int current = request_state->texture_buffer;
    int start = *(int *)&current;
    int log_enabled = 0;
    int i;
    int size;
    int max;

    if (log_enabled)
        debug_log_stub(0);
    request_state->load.cur = 0;
    request_state->texture_count = texture_def->texture_count;
    if (texture_def->texture_file != 0) {
        request_state->load.target = 1;
        if (0) /* SHC regalloc barrier */
            debug_log_stub(0, start);
        for (i = 0; i < texture_def->texture_count; i++, texture_info++) {
            texture_info->unk_00 = texture_def->textures[i].unk_00;
            texture_info->width = texture_def->textures[i].width;
            texture_info->height = texture_def->textures[i].height;
            texture_info->format = texture_def->textures[i].format;
        }
        current =
            archive_read_file(5, texture_def->texture_file, 0, current, 0, &request_state->load);
        if (log_enabled)
            debug_log_stub(g_opening_texture_load_request_msg);
        size = *(int *)&current - start;
        max = TEXTURE_AREA_SIZE;
        if (0) /* SHC regalloc barrier */
            debug_log_stub(0, size);
        if (size > max) {
            debug_print_stub(g_opening_texture_memory_over_msg);
            debug_print_stub(g_opening_texture_size_debug_fmt, size, max);
        }
        request_state->load.count = 0;
        if (log_enabled)
            debug_log_stub(g_opening_texture_end_debug_fmt, request_state->unk_39C);
        if (texture_def->texture_count > 0)
            request_state->load.on = 1;
    }
}

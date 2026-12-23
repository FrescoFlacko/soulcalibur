/* @unit 8c0d5fc0-8c0d6d40 -round=zero -speed */
/* Scene set-up task: per-frame update, buffer layout, and loading of the models, cameras and textures. */
#include "game/opening_setup.h"

typedef struct { int cur, target, count, on; } LoadStatus;
typedef struct { int unk_0, unk_4; } Pair;
typedef struct { int unk_0, unk_4, unk_8, unk_C, unk_10; } SlotRow;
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
    int bgm_43_started, bgm_44_started, bgm_45_started, unk_750, unk_754, unk_758, skip_motion_load, unk_760, unk_764, stop_scene;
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

typedef struct { char pad_00[56]; } Scratch;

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
extern void camera_apply_smoothed(void), camera_build_view_matrix(void), render_set_camera_matrix(char *p);
extern char g_opening_status_title_fmt[], g_opening_status_weapon_fmt[], g_opening_status_human_fmt[], g_opening_status_motion_fmt[], g_opening_status_texture_fmt[];
extern void debug_text_print_stub(char *format, ...);

void opening_update_load_status(void)
{
    OpeningState *s = (OpeningState *)&g_opening_state;
    SystemState *g = &g_system;

    if (g->mode_time == 0) {
        s->weapon.cur = 0;
        s->human.cur = 0;
        s->texture.cur = 0;
    }
    if (s->weapon.cur == s->weapon.target && s->weapon.on == 1)
        s->weapon.on = 0;
    if (s->human.cur == s->human.target && s->human.on == 1)
        s->human.on = 0;
    if (s->motion.cur == 1 && s->motion.on == 1)
        s->motion.on = 0;
    if (s->texture.cur == s->texture.target && s->texture.on == 1)
        s->texture.on = 0;
    if (s->human.on)
        s->human.count++;
    if (s->weapon.on)
        s->weapon.count++;
    if (s->motion.on)
        s->motion.count++;
    if (s->texture.on)
        s->texture.count++;
    if (g->all_costumes_on >= 1) {
        void (*print)(char *, ...) = debug_text_print_stub;

        print(g_opening_status_title_fmt, 524.0f, 360.0f);
        print(g_opening_status_weapon_fmt, 524.0f, 372.0f, s->weapon.count);
        print(g_opening_status_human_fmt, 524.0f, 384.0f, s->human.count);
        print(g_opening_status_motion_fmt, 524.0f, 396.0f, s->motion.count);
        print(g_opening_status_texture_fmt, 524.0f, 408.0f, s->texture.count);
    }
}

void opening_read_debug_buttons(void)
{
    OpeningState *s = (OpeningState *)&g_opening_state;
    unsigned short *q = &g_system_pads;
    unsigned int on;

    on = *q;
    on = on & 12 ? 1 : 0;
    if (0) /* SHC regalloc barrier */
        on++;
    s->unk_758 = on;
    s->skip_motion_load = on;
}

int opening_update(void)
{
    OpeningState *s = (OpeningState *)&g_opening_state;
    Fighter *p, *q, *p2, *q2;
    Pad **pp;
    Pad *pad;
    unsigned int buttons;
    Scratch work;

    if (s->start_delay < 10) {
        s->start_delay++;
        return 0;
    }
    opening_update_load_status();
    pp = &g_match_pads;
    pad = *pp;
    buttons = pad->pressed;
    if (buttons & 0x8000)
        s->result = -1;
    if (s->result == 0) {
        if (s->load_error_frames == 0)
            task_run_all();
    } else {
        p = &g_fighters[0];
        q = &g_fighters[1];
        p->active = q->active = 0;
        p->character = 1;
        q->character = 1;
        p->costume = 0;
        q->costume = 0;
        g_effect_pool = s->effect_pool;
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
        g_camera_state.mode = 24;
        render_clear_scene();
        input_stop_all_vibration();
        return s->result;
    }
    if (s->load_error_frames) {
        if (s->load_error_frames == 1)
            bgm_stop();
        s->load_error_frames++;
        if (s->load_error_frames >= 180) {
            q2 = &g_fighters[1];
            p2 = &g_fighters[0];
            p2->active = q2->active = 0;
            p2->character = 1;
            q2->character = 1;
            p2->costume = 0;
            q2->costume = 0;
            g_effect_pool = s->effect_pool;
            bgm_stop();
            sound_stop_effects();
            midi_stop_songs();
            sound_stop_all();
            file_queue_abort();
            return 1;
        }
    }
    if (g_system_build_type == 5) {
        debug_text_print_stub(g_opening_no_music_mode_fmt, 500.0f, 16.0f);
    } else {
        if (s->cur == 2 && s->bgm_43_started != 1) {
            s->bgm_43_started = 1;
            bgm_play(43);
        }
        if (s->cur == 6 && s->bgm_44_started != 1) {
            s->bgm_44_started = 1;
            bgm_play(44);
        }
        if (s->cur == 12 && s->bgm_45_started != 1 && s->frame == 316) {
            s->bgm_45_started = 1;
            bgm_stop();
            bgm_play(45);
        }
    }
    camera_apply_smoothed();
    camera_build_view_matrix();
    render_set_camera_matrix(g_camera_matrix);
    return 0;
}

char *opening_alloc_human_buffers(char *p)
{
    OpeningState *s = (OpeningState *)&g_opening_state;
    char *q = p;

    s->human_buffers[0] = p;
    q += 0x2A000;
    if (0) /* SHC regalloc barrier */
        debug_text_print_stub(0, s);
    s->human_buffers[1] = q;
    q += 0x2A000;
    return q;
}

char *opening_alloc_image_buffers(char *p)
{
    SceneState *s = &g_opening_state;
    char *q = p;

    s->image_buffers[0] = p;
    q += 0x50000;
    if (0) debug_print_stub(0, s); /* SHC regalloc barrier */
    s->image_buffers[1] = q;
    q += 0x50000;
    return q;
}

char *opening_alloc_face_buffers(char *p)
{
    SceneState *s = &g_opening_state;
    char *q = p;

    s->face_buffers[0] = p;
    q += 0x5000;
    if (0) debug_print_stub(0, s); /* SHC regalloc barrier */
    s->face_buffers[1] = q;
    q += 0x5000;
    return q;
}

extern char g_opening_max_address_debug_fmt[], g_opening_motion_size_debug_fmt[], g_opening_event_driver_task_name[];
extern void file_queue_clear(void), game_exit_if_requested(void), opening_init_character_scene_map(void), opening_prepare_cast(void), opening_run_event_driver(void);
extern void sound_read_midi_pack(unsigned int p, int n, int *done), sound_download_midi_pack(unsigned int p);
extern unsigned int task_pool_init(unsigned int p, int n);
extern unsigned int archive_read_file(int a, int b, int c, unsigned int d, int e, void *f);
extern void opening_request_textures(void);

/* same layout as Fighter; only the field at 79EC is needed */
typedef struct { char pad_0000[0x79EC]; float unk_79EC; char pad_79F0[0x86DC - 0x79F0]; } FighterPos;

#define ALIGN(x) x = (x + 31) & ~31

typedef struct { char data[0x78F800]; char tail; } Arena;

void opening_init(void)
{
    OpeningState *s = (OpeningState *)&g_opening_state;
    SystemState *g;
    unsigned int cur;
    int done;
    int start;
    int mode;
    int dbg = 0;
    unsigned int work;
    int max, size, i;
    Task *t;
    cur = g_work_ram;
    file_queue_clear();
    g = &g_system;
    g->paused = 0;
    g_match_paused = 0;
    g->unk_11C = 0;
    g->unk_324 = 0;
    g->unk_326 = 0;
    g->unk_328 = 255;
    g->unk_330 = 0;
    g->unk_332 = 0;
    g->unk_334 = 0;
    g->fighter_alpha[0] = g->fighter_alpha[1] = 255;
    g_fighter_models[0].fade = 0;
    g_fighter_models[1].fade = 0;
    s->effect_pool = g_effect_pool;
    g->light_level = 1.0f;
    work = g_work_ram;
    done = 0;
    sound_read_midi_pack(work, 1, &done);
    while (done == 0)
        game_exit_if_requested();
    if (g->unk_100 == 1)
        return;
    sound_download_midi_pack(work);
    opening_init_character_scene_map();
    opening_prepare_cast();
    s->human.cur = s->human.target = s->human.count = s->human.on = 0;
    s->weapon.cur = s->weapon.target = s->weapon.count = s->weapon.on = 0;
    s->motion.cur = s->motion.target = s->motion.count = s->motion.on = 0;
    s->texture.cur = s->texture.count = s->texture.target = s->texture.on = 0;
    s->frame = 0;
    for (i = 0; i < 36; i++)
        s->unk_294[i] = 0;
    s->cur = 0;
    s->next = s->cur + 1;
    s->unk_32C = 0;
    s->unk_330 = 0;
    s->unk_334 = 0;
    s->unk_338 = 0;
    s->unk_33C = 0;
    s->unk_340 = 0;
    s->unk_344[0].unk_0 = 0;
    s->unk_344[1].unk_0 = 0;
    s->unk_354[0].unk_0 = 0;
    s->unk_354[1].unk_0 = 0;
    for (i = 0; i < 20; i++)
        s->tex[i] = 0;
    for (i = 0; i < 36; i++)
        s->unk_400[i] = 0;
    s->ground_scroll_speed = 4.0f;
    s->unk_494 = s->unk_498 = 0;
    for (i = 0; i < 34; i++) {
        s->slot[i].unk_0 = s->slot[i].unk_4 = 0;
        s->slot[i].unk_8 = s->slot[i].unk_C = 0;
        s->slot[i].unk_10 = 0;
    }
    s->bgm_43_started = 0;
    s->bgm_44_started = 0;
    s->bgm_45_started = 0;
    s->unk_750 = 0;
    s->unk_754 = 0;
    s->unk_758 = s->skip_motion_load = 0;
    s->unk_760 = 0;
    s->unk_764 = 0;
    s->stop_scene = 0;
    s->unk_770 = 0;
    s->unk_774 = 0;
    s->result = 0;
    for (i = 0; i < 16; i++)
        s->unk_7C0[i] = 0;
    s->unk_7BC = 0;
    s->unk_800 = 0;
    s->unk_908 = s->unk_90C = 0;
    s->unk_918 = 1.0f;
    s->unk_910 = s->unk_914 = 0.0f;
    s->unk_91C = 0;
    s->unk_920 = 1.0f;
    s->start_delay = s->unk_9B0 = 0;
    s->load_error_frames = 0;
    s->memory_limit = (unsigned int)&((Arena *)g_work_ram)->tail;
    cur = task_pool_init(cur, 256);
    start = cur;
    cur = (unsigned int)opening_alloc_human_buffers((char *)cur);
    cur = (unsigned int)opening_alloc_image_buffers((char *)cur);
    cur = (unsigned int)opening_alloc_face_buffers((char *)cur);
    if (dbg)
        debug_print_stub(g_opening_max_address_debug_fmt, s->memory_limit);
    max = s->memory_limit - start;
    if (0) /* SHC regalloc barrier */
        debug_log_stub(0, max);
    if (0) /* SHC regalloc barrier */
        goto skip;
    max = 0x1A0000;
skip:
    if (0) debug_log_stub(0, g_work_ram); /* SHC regalloc barrier */
    s->motion_buffer = cur;
    ALIGN(s->motion_buffer);
    if (0) s->human.target = done; /* SHC regalloc barrier */
    s->human_buffer = s->motion_buffer + max;
    ALIGN(s->human_buffer);
    s->texture_buffer = s->human_buffer + 0x1C0000;
    ALIGN(s->texture_buffer);
    s->work_buffer = s->texture_buffer + 0x1B0000;
    ALIGN(s->work_buffer);
    s->unk_398 = s->work_buffer;
    s->unk_39C = s->work_buffer + 0xD0000;
    s->unk_394 = s->work_buffer;
    if (0) g->unk_324 = 5; /* SHC regalloc barrier */
    s->unk_758 = 0;
    s->skip_motion_load = 0;
    ((FighterPos *)g_fighters)[0].unk_79EC = 0.0f;
    ((FighterPos *)g_fighters)[1].unk_79EC = 0.0f;
    if (s->skip_motion_load == 0) {
        cur = s->motion_buffer;
        start = *(int *)&cur;
        cur = archive_read_file(5, 61, 0, cur, 0, &s->motion);
        size = *(int *)&cur - start;
        if (dbg)
            debug_log_stub(g_opening_motion_size_debug_fmt, size, max);
        if (0) debug_log_stub(0); /* SHC regalloc barrier */
        if (size > max) {
        }
        if (0) debug_log_stub(0, size); /* SHC regalloc barrier */
        s->motion.on = 1;
        if (0) debug_log_stub(0, start); /* SHC regalloc barrier */
        if (0) debug_log_stub(0, cur); /* SHC regalloc barrier */
    }
    opening_request_textures();
    if (0) debug_print_stub(0); /* SHC regalloc barrier */
    if (0) debug_print_stub(0); /* SHC regalloc barrier */
    s->unk_39C = cur;
    t = task_create(0, 1, opening_run_event_driver, g_opening_event_driver_task_name);
    *(unsigned int *)&t->frames = *(unsigned int *)&t->param = 0;
    s->event_driver = t;
    g->stage_draw_flags = 0;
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
    Task *t = g_task_current;
    ShakeWork *w = (ShakeWork *)g_task_current_work;
    int n = g_menu_player->side;

    if (t->frames == 0)
        input_start_vibration(n, w->power, w->freq);
    t->frames++;
    w->time--;
    if (w->time == 0) {
        input_stop_vibration(n);
        task_destroy(t, 0);
    }
}

void opening_start_vibration(int time, int a, int b)
{
    Task *t;
    ShakeWork *w;

    if (g_system_mode == 47) {
        t = task_create(0, 1, opening_update_vibration_task, g_opening_vibration_task_name);
        w = (ShakeWork *)(t + 1);
        w->time = time;
        w->power = a;
        w->freq = b;
        t->frames = 0;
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
    MotionPackState *p = (MotionPackState *)&g_opening_state;
    int x = p->motion_buffer;
    if (p->skip_motion_load != 1) {
        p->motions = (int)archive_get_entry(x, 0);
        p->camera_tracks = (int)archive_get_entry(x, 1);
        p->unk_760 = 0x10000;
        camera_set_opening_tracks(p->camera_tracks, p->unk_760);
    }
}

typedef struct { int unk_00, character, costume, unk_0C; unsigned int buffer; } HumanRequest;
typedef struct {
    int load_cur, load_target, load_count, load_on;
    unsigned char pad_10[0x30]; HumanRequest sub;
    unsigned char pad_54[0x328 - 0x54]; int next, unk_32c, unk_330;
    unsigned char pad_334[0x380 - 0x334]; unsigned int human_buffer;
} HumanRequestState;
typedef struct { int unk_00, unk_04, human_count, character; unsigned char pad_10[0x330 - 0x10]; } SceneHumanDef;
extern int g_opening_scene_costumes[];
extern char g_opening_human_memory_over_msg[];

void opening_request_human(void)
{
    HumanRequestState *st;
    SceneHumanDef *tbl;
    HumanRequest *sub;
    unsigned int cur;
    int start;

    st = (HumanRequestState *)&g_opening_state;
    tbl = &((SceneHumanDef *)g_opening_scene_table)[g_opening_scene_def_ids[g_opening_scene_order[st->next]]];
    if (0) debug_print_stub(0, sub->character); /* SHC regalloc barrier */
    sub = &st->sub;
    cur = st->human_buffer;
    start = *(int *)&cur;
    st->load_cur = 0;
    st->unk_330 = 0;
    st->load_target = tbl->human_count;
    if (tbl->human_count > 0) {
        int id;
        int sz;
        cur = (cur + 31) & ~31;
        sub->buffer = cur;
        sub->character = tbl->character;
        sub->costume = g_opening_scene_costumes[st->next];
        if (sub->character == 19) {
            sub->costume = 2;
        }
        id = sub->costume * 20 + sub->character - 1;
        if (sub->character >= 0) {
            cur = archive_read_file(5, id, 0, cur, 0, st);
        }
        sz = *(int *)&cur - start;
        if (sz > 0x1c0000) {
            debug_print_stub(g_opening_human_memory_over_msg);
        }
        st->load_count = 0;
        if (tbl->human_count > 0) {
            st->load_on = 1;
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
    struct { int unk_00, width, height, format; } textures[4];
    char pad_078[0x330 - 0x78];
} SceneTextureDef;

extern char g_opening_texture_load_request_msg[], g_opening_texture_size_debug_fmt[], g_opening_texture_memory_over_msg[], g_opening_texture_end_debug_fmt[];

void opening_request_textures(void)
{
    TextureRequestState *s = (TextureRequestState *)&g_opening_state;
    TextureInfo *c = s->cam;
    SceneTextureDef *d = &((SceneTextureDef *)g_opening_scene_table)[g_opening_scene_def_ids[g_opening_scene_order[s->next]]];
    unsigned int cur = s->texture_buffer;
    int start = *(int *)&cur;
    int dbg = 0;
    int i;
    int size;
    int max;

    if (dbg)
        debug_log_stub(0);
    s->load.cur = 0;
    s->texture_count = d->texture_count;
    if (d->texture_file != 0) {
        s->load.target = 1;
        if (0) /* SHC regalloc barrier */
            debug_log_stub(0, start);
        for (i = 0; i < d->texture_count; i++, c++) {
            c->unk_00 = d->textures[i].unk_00;
            c->width = d->textures[i].width;
            c->height = d->textures[i].height;
            c->format = d->textures[i].format;
        }
        cur = archive_read_file(5, d->texture_file, 0, cur, 0, &s->load);
        if (dbg)
            debug_log_stub(g_opening_texture_load_request_msg);
        size = *(int *)&cur - start;
        max = 0x1B0000;
        if (0) /* SHC regalloc barrier */
            debug_log_stub(0, size);
        if (size > max) {
            debug_print_stub(g_opening_texture_memory_over_msg);
            debug_print_stub(g_opening_texture_size_debug_fmt, size, max);
        }
        s->load.count = 0;
        if (dbg)
            debug_log_stub(g_opening_texture_end_debug_fmt, s->unk_39C);
        if (d->texture_count > 0)
            s->load.on = 1;
    }
}

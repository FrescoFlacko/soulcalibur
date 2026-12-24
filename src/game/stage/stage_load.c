/* @unit 8c0393a0-8c039ba0 -round=zero -speed */
/* Loads a stage's file, sets the stage up, updates it, and finds stages by id and variant. */
#include "game/sc_gameplay_defs.h"
typedef struct System System;
typedef struct Entry Entry;
typedef struct Scene Scene;
typedef struct Tex Tex;
typedef struct Work Work;
struct System {
    char pad_0000[0xB0];
    int mode;
    char pad_00B4[0x98];
    int active_stage_draw_flags;
    int stage_draw_flags;
    char pad_0154[0x34];
    int objects_alternate;
    int stage_on;
    int stage_file_size;
    int stage_unpacked_size;
    char pad_0198[0x4];
    int disc_only;
    int stage_file_source;
    char pad_01A4[0x9C];
    int load_done;
    char pad_0244[0x3C];
    char *load_end;
    char pad_0284[0x84];
    float stage_brightness;
};
struct Entry {
    void *data;
    char pad[44];
};
struct Scene {
    char pad_0000[0x10];
    unsigned short ground_depth;
    char pad_0012[0x2];
    unsigned short surface_kind;
    short light_set;
    char pad_0018[0xAE];
    short lens_flare;
    char pad_00C8[0xA];
    short shadow_level;
    char pad_00D4[0x3C];
    char *(*init)(char *, int);
    int update;
};
struct Tex {
    char pad_0000[0x48];
    short draw_mask;
    short object_mode;
};
struct Work {
    char pad_0000[0xF8];
    int inferno_forced;
    char pad_00FC[0xB0];
    int stage_id;
    int stage_base_index;
    int variant;
    char pad_01B8[0x8];
    void *current_stage;
    char pad_01C4[0x118];
    float ground_level;
    float fall_level;
    float unk_02E4;
};
extern System g_system;
extern Work g_match;
extern Scene *g_current_stage;
extern Tex g_render_state;
extern int g_stage_draw_mask, g_stage_data_count, g_system_stage_dir;
extern char *g_stage_file_dirs[];
extern char g_stage_file_name[], k_fmt_stage_file_name[], k_str_stage_gdrom_dir[],
    k_fmt_stage_debug_name[];
extern Entry g_stage_data_table[];
extern signed char g_stage_variant_table[][4];
extern struct {
    signed char pad[40];
    char name[4];
} g_scratch_work;
extern struct {
    signed char a[40];
} g_character_info_home_stage[];
extern void lens_flare_draw(char *p);
extern void sprintf(char *out, char *fmt, ...), strcpy(char *out, char *s),
    file_get_size(char *a, char *b);
extern char *strcat(char *a, char *b);
extern void text_printf(char *fmt, ...);
typedef struct {
    int unk_0000;
    int offset;
} Pack;
extern Scene *g_stage_data;
extern char *g_stage_unpack_ptr, *g_stage_unpack_base, *g_stage_unpack_free,
    *g_stage_unpack_capacity, *g_stage_file_data, *g_stage_file_payload;
extern int g_stage_file_free, g_stage_file_capacity, g_wind_update_func, g_system_stage_on,
    g_file_loaded_size;
extern char *g_work_ram;
extern float g_stage_effect_depth;
extern short g_render_stage_draw_mask;
extern void kmSetCheapShadowMode(int n);
extern void stage_light_set(short *p);
extern void bgm_stop(void);
extern char *archive_read_file(int a, int b, int c, char *d, int e, int *f);
extern char *file_load(char *a, char *b, int c, char *d);
extern int game_poll_load_interrupt(void);
extern int archive_get_entry(char *p, int n);
extern char *stage_unpack(char *p, int n, int m);
extern char *ring_build_edges(char *p);
extern void wind_clear(void);
extern char *lens_flare_init(char *p);
int stage_load_finish(void);
void stage_load_start(int id);
Entry *stage_get_data(int id);
void stage_find_variant_slot(void);
char *stage_file_name(int id);

int stage_load(int id)
{
    stage_load_start(id);
    return stage_load_finish();
}

#define GROUND_LEVEL (-100.0f)
#define FALL_LEVEL (-0.8f)
#define STAGE_EFFECT_DEPTH 0.95f

/* Starts loading a stage: finds the variant and its data, sets the ground, light and shadow, lays out the memory for
 * the file and for its unpacked parts, and has the file read from the disc archive or a loose file. The Water
 * Labyrinth gets more room to unpack. */
void stage_load_start(int id)
{
    Work *w = &g_match;
    System *sys = &g_system;
    int shadow, three;
    register int more;
    int zero_i;
    float zero;
    w->inferno_forced = 0;
    sys->stage_on = 1;
    three = 3;
    if (77)
        ;
    else
        more++; /* SHC regalloc barrier */
    sys->stage_draw_flags = three;
    sys->stage_draw_flags = three;
    w->stage_id = id;
    stage_find_variant_slot();
    w->current_stage = (g_stage_data = (Scene *)stage_get_data(id));
    if (0)
        w->stage_id = id; /* SHC regalloc barrier */
    w->ground_level = -(((float)g_stage_data->ground_depth) / SC_MILLI);
    w->unk_02E4 = -1.0f;
    w->ground_level = GROUND_LEVEL;
    zero = 0.0f;
    switch (g_stage_data->surface_kind) {
    case 7:
    case 8:
        w->fall_level = FALL_LEVEL;
        break;
    case 9:
    default:
        w->fall_level = zero;
        break;
    }
    stage_light_set(&g_stage_data->light_set);
    shadow = g_stage_data->shadow_level >> 4;
    shadow = (shadow > 255) ? (255) : (shadow);
    kmSetCheapShadowMode(shadow);
    kmSetCheapShadowMode(shadow);
    if (77)
        ;
    else
        sys->stage_draw_flags = shadow; /* SHC regalloc barrier */
    if (77)
        ;
    else
        sys->load_done = 0; /* SHC regalloc barrier */
    sys->stage_brightness = 1.0f;
    g_stage_effect_depth = STAGE_EFFECT_DEPTH;
    g_stage_file_free = 0x2c8000;
    g_stage_unpack_free = (char *)0x48000;
    g_stage_unpack_ptr = ((struct {
                             char a[0x280000];
                             char b[1];
                         } *)g_work_ram)
                             ->b;
    if (id == SC_STAGE_WATER_LABYRINTH) {
        more = 0x24000;
        g_stage_unpack_ptr -= more;
        g_stage_unpack_free += more;
    }
    g_stage_unpack_base = g_stage_unpack_ptr;
    g_stage_unpack_capacity = g_stage_unpack_free;
    g_stage_file_capacity = g_stage_file_free;
    g_stage_file_data = g_work_ram;
    if (sys->stage_file_source == 0) {
        sys->load_done = 0;
        bgm_stop();
        sys->load_end = archive_read_file(2, id - 1, 0, g_stage_file_data, 0, &sys->load_done);
    } else {
        char *path;
        if (sys->disc_only)
            path = 0;
        else {
            path = g_stage_file_dirs[sys->stage_file_source];
            while (0)
                ; /* SHC regalloc barrier */
        }
        g_stage_file_payload = file_load(g_stage_file_data, stage_file_name(id), 0, (void *)path);
    }
}
#define ABS(x) ((x) < 0 ? -(x) : (x))

int stage_load_finish(void)
{
    Scene *scene;
    if (g_system.stage_file_source == 0) {
        int offset;
        Pack *p;
        (void)&p;
        while (g_system.load_done == 0) {
            if (game_poll_load_interrupt())
                return 0;
        }
        g_stage_file_payload =
            g_stage_file_data +
            ((offset = (p = (Pack *)g_system.load_end)->offset) < 0 ? -offset : offset);
    }
    g_system.stage_file_size = g_file_loaded_size;
    g_stage_file_free -= g_system.stage_file_size;
    g_stage_unpack_ptr =
        stage_unpack(g_stage_unpack_ptr, archive_get_entry(g_stage_file_data, 1), 0);
    g_stage_unpack_ptr = ring_build_edges(g_stage_unpack_ptr);
    wind_clear();
    g_wind_update_func = 0;
    scene = g_stage_data;
    if (scene->update && g_system_stage_on) {
        g_stage_unpack_ptr =
            scene->init(g_stage_unpack_ptr, archive_get_entry(g_stage_file_data, 0));
    }
    if (g_stage_data->lens_flare)
        g_stage_unpack_ptr = lens_flare_init(g_stage_unpack_ptr);
    g_system.stage_unpacked_size = g_stage_unpack_ptr - g_stage_unpack_base;
    g_stage_unpack_free -= g_system.stage_unpacked_size;
    if (g_system.mode == SC_MODE_STAGE_MONITOR)
        g_stage_draw_mask = 7;
    else
        g_stage_draw_mask = 1;
    g_render_stage_draw_mask = g_stage_draw_mask;
    return 1;
}

void stage_update(void)
{
    System *sys = &g_system;
    Scene *scene;
    sys->active_stage_draw_flags = sys->stage_draw_flags;
    if (sys->stage_on) {
        scene = g_current_stage;
        if (scene->update)
            ((void (*)(void))scene->update)();
        scene = g_current_stage;
        if (scene->lens_flare)
            lens_flare_draw((char *)&scene->lens_flare);
    }
}

void stage_apply_draw_flags(void)
{
    System *sys = &g_system;
    Tex *clear = &g_render_state;
    Tex *tex;
    int flags = sys->active_stage_draw_flags;
    clear->draw_mask = 0;
    clear->object_mode = 0;
    tex = &g_render_state;
    sys->active_stage_draw_flags = 0;
    if (flags) {
        if (flags & 1)
            tex->draw_mask = g_stage_draw_mask;
        if (flags & 2) {
            if (sys->objects_alternate)
                tex->object_mode = 2;
            else if (flags & 4)
                tex->object_mode = 3;
            else
                tex->object_mode = 1;
        }
    }
}

char *stage_file_name(int id)
{
    sprintf(g_stage_file_name, k_fmt_stage_file_name, id);
    return g_stage_file_name;
}

void stage_reset_file_source(void)
{
    g_system_stage_dir = 0;
}

char *stage_file_dir(void)
{
    return g_system.disc_only ? 0 : g_stage_file_dirs[g_system.stage_file_source];
}

char *stage_file_path(int id)
{
    char *path;
    char *q;
    g_scratch_work.name[0] = 0;
    if (g_system.disc_only == 0 && g_system.stage_file_source) {
        if (g_system.disc_only)
            q = 0;
        else
            q = g_stage_file_dirs[g_system.stage_file_source];
        path = q;
    } else {
        path = k_str_stage_gdrom_dir;
    }
    {
        /* Passing the array directly allocates path and q differently. */
        char *name = g_scratch_work.name;
        strcpy(name, path);
    }
    strcat(g_scratch_work.name, stage_file_name(id));
    return g_scratch_work.name;
}

void stage_check_file(int id)
{
    register char *path = g_system.disc_only ? 0 : g_stage_file_dirs[g_system.stage_file_source];
    file_get_size(stage_file_name(id), path);
}
#define MIN(a, b) ((a) < (b) ? (a) : (b))
typedef struct {
    char b[288];
} Stg;

Entry *stage_get_data(int id)
{
    return (Entry *)((Stg *)g_stage_data_table + MIN(id, g_stage_data_count - 1));
}

int stage_count_data(void)
{
    int i;
    for (i = 0; ((Entry *)((Stg *)g_stage_data_table + i))->data; i++)
        ;
    return i;
}

int stage_get_variant_id(int a, int b)
{
    return g_stage_variant_table[a][b];
}
typedef struct {
    signed char c[4];
} Name;

void stage_find_variant_slot(void)
{
    Work *w = &g_match;
    Name *p = (Name *)g_stage_variant_table;
    int i;
    w->stage_base_index = 0;
    while (p->c[0] != 255) {
        for (i = 0; i < 3; i++) {
            if (p->c[i] == w->stage_id) {
                w->variant = i;
                return;
            }
        }
        p++;
        w->stage_base_index = w->stage_base_index + 1;
    }
    w->variant = 0;
    w->stage_base_index = 0;
}

int stage_get_character_home(int id)
{
    return g_character_info_home_stage[id].a[0];
}

void stage_draw_debug_name(void)
{
    text_printf(k_fmt_stage_debug_name, 37.5f, 32.7f, 1.0f, 0xff00f000, *(int *)g_current_stage);
}

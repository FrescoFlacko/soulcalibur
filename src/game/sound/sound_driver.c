/* @unit 8c0a6dc0-8c0a8540 @fill NOP:00 -round=zero -speed */
/* All sound: MIDI songs, streamed music, one-shot effects, and the voices and steps of the
   fighters. */
#include "game/sound.h"
#include "game/stream.h"
#include "game/midi.h"
#include "game/menu_item.h"
#include "game/sc_ui_defs.h"

typedef struct {
    int offset, size;
} SoundFile;
typedef struct {
    int unk_00[2];
} ArchiveFile;
typedef struct {
    int unk_00[2];
} StreamSetup;
typedef struct {
    int *player;
    int length;
} Voice;
typedef struct {
    char unk_0000[0x5C30];
    int character;
    char unk_5C34[0x86DC - 0x5C34];
} Player;
typedef struct {
    int unk_00[2];
    int ready;
} Drive;

extern int g_midi_event_port;
extern int g_match_scene;
extern int g_shot_bank_volume_offsets[];
extern int g_stream_volume[]; /* stream volume */
extern int g_bgm_start_pending;
extern StreamTrack g_bgm_tracks[];
extern StreamSetup g_bgm_stream_setup;
extern Voice g_announcer_winner_voices[];
extern int g_character_name_voice_lengths[];
extern Player g_fighters[];
extern int g_midi_voice_last_note[];
extern Drive g_option_item_se_volume[];

extern void sdMemBlkSetPrm(void *mem, char *src, int size, int a, int b);
extern void stream_update_all(void);
extern Stream *stream_alloc(void);
extern void stream_open(Stream *stream, StreamSetup *setup, char **buffers, int channels);
extern void stream_set_format(Stream *stream, int rate, int kind);
extern void stream_open_files(Stream *stream, StreamTrack *track, int start, int end, int flags);
extern void stream_start(Stream *stream, int start);
extern void stream_pause(Stream *stream);
extern void stream_stop(Stream *stream);
extern void stream_set_base_volume(Stream *stream, int volume, int time);
extern void stream_set_volume(Stream *stream, int volume, int time);
extern void stream_set_fx_send(Stream *stream, int kind, int from, int to);
extern int stream_set_loop(Stream *stream, int value);
extern int stream_get_state(Stream *stream);
extern void file_queue_swap_for_stream(void);

#define ABS(x) ((x) < 0 ? -(x) : (x))

void midi_play_song(int song);
void sound_reset_shot_list(void);
void sound_update_shots(void);
void sound_play_se(int kind, int bank, int number, int player);
extern int g_sound_volume_curves[][16];
extern int g_bgm_volume_option_table[];
extern int g_se_volume_option_table[];
extern void archive_read_file(int kind, int b, int c, int d, int e, int f);
typedef struct {
    int count;
    int unk_04[3];
    SoundFile file[1];
} SoundPack;

extern MenuItem g_option_item_speaker_type;
extern ArchiveFile g_sound_archive_files[];
extern int g_system_gdfs_handle;
extern int archive_add_from_memory(int id, int index, ArchiveFile *files, char *source);
extern SoundPack *archive_get_header(int id);
extern void stream_init_all(void);
extern void sdLibInit(int a, int b, int c);
extern void sdMemBlkCreate(void **block);
extern void sdDrvInit(void *mem);
extern void sdMemBlkSetTransferMode(int mode);
extern void sdMultiUnitDownload(void *mem);
extern void sdMidiOpenPort(void **port);
extern int gdFsGetSysHn(void);
extern void syCfgGetSoundMode(int *mode);
extern void syCfgSetSoundMode(int mode);
extern void sdSndSetSpace(int space);
void sound_set_volume_level(int kind, int vol);
void bgm_open_stream(void);
void sound_open_shot_ports(void);

/* Load the sound driver and the banks that stay in sound memory. */
void sound_init(char *data)
{
    void *mem;
    void *port;
    int heap;
    SoundFile *file;
    int size;
    void **midi;
    int i;

    heap = g_sound_work.heap = archive_add_from_memory(0, 2, g_sound_archive_files, data);
    sdLibInit(0, 0, 0);
    sdMemBlkCreate(&mem);
    g_sound_work.mem = mem;
    file = (SoundFile *)archive_get_header(heap);
    size = ((((SoundPack *)file)->count + 2) * 8 + 31) & ~31;
    data += size;
    file += 2;
    size = ABS(file->size);
    sdMemBlkSetPrm(mem, data, size, -1, 0);
    sdDrvInit(mem);
    data += size;
    sdMemBlkSetTransferMode(1);
    ++file;
    size = ABS(file->size);
    sdMemBlkSetPrm(mem, data, size, -1, 0);
    sdMultiUnitDownload(mem);
    data += size;
    ++file;
    size = ABS(file->size);
    sdMemBlkSetPrm(mem, data, size, -1, 0);
    sdBankDownload(mem, 0x42534f53, 2);
    data += size;
    ++file;
    size = ABS(file->size);
    sdMemBlkSetPrm(mem, data, size, -1, 0);
    sdBankDownload(mem, 0x42534d53, 1);
    data += size;
    ++file;
    size = ABS(file->size);
    sdMemBlkSetPrm(mem, data, size, -1, 0);
    sdBankDownload(mem, 0x42504d53, 1);
    data += size;
    ++file;
    size = ABS(file->size);
    sdMemBlkSetPrm(mem, data, size, -1, 0);
    sdBankDownload(mem, 0x42534f53, 3);
    data += size;
    ++file;
    size = ABS(file->size);
    sdMemBlkSetPrm(mem, data, size, -1, 0);
    sdBankDownload(mem, 0x42504653, 0);
    data += size;
    ++file;
    size = ABS(file->size);
    sdMemBlkSetPrm(mem, data, size, -1, 0);
    sdBankDownload(mem, 0x424f4653, 0);
    stream_init_all();
    midi = g_sound_work.midi;
    for (i = 0; i < 8; i++) {
        sdMidiOpenPort(&port);
        *midi++ = port;
    }
    g_sound_work.song = -1;
    g_sound_work.voice = 0;
    sound_open_shot_ports();
    bgm_open_stream();
    sound_set_volume_level(SC_VOLUME_MASTER, 15);
    g_system_gdfs_handle = gdFsGetSysHn();
}

/* Take the console's stereo setting over into the option menu. */
int sound_load_console_mode(void)
{
    int mode;
    int mono;
    MenuItem *item;

    syCfgGetSoundMode(&mode);
    mono = !mode ? 0 : 1;
    item = &g_option_item_speaker_type;
    item->value = mono;
    option_item_step(item, 0);
    return mono;
}

int sound_save_console_mode(int mono)
{
    syCfgSetSoundMode(!mono ? 0 : 1);
    return mono;
}

int sound_set_output_mode(int mono)
{
    if (!mono)
        sdSndSetSpace(0x4F525453);
    else
        sdSndSetSpace(0x4F4E4F4D);
    return mono;
}

int sound_set_bgm_volume_option(int index)
{
    int vol;
    int *volumes = g_sound_volumes.level;

    stream_set_volume(g_sound_work.stream, g_file_work.volume + volumes[2], 0);
    volumes[1] = vol = g_bgm_volume_option_table[index];
    sdMidiSetVol(g_sound_work.midi[1], vol, 0);
    return 0;
}

int sound_set_se_volume_option(int index)
{
    int vol;

    g_sound_volumes.level[3] = vol = g_se_volume_option_table[index];
    sdMidiSetVol(g_sound_work.midi[0], vol, 0);
    return 0;
}

void sound_set_volume_level(int kind, int vol)
{
    if (kind >= 0)
        vol = g_sound_volume_curves[kind][vol];
    else
        kind = -1 - kind;
    g_sound_volumes.level[kind] = vol;
    switch (kind) {
    case SC_VOLUME_MASTER:
        sdSndSetMasterVol(vol);
        break;
    case SC_VOLUME_MIDI:
        sdMidiSetVol(g_sound_work.midi[1], vol, 0);
        break;
    case SC_VOLUME_STREAM:
        stream_set_volume(g_sound_work.stream, g_file_work.volume + vol, 0);
        break;
    case SC_VOLUME_SHOT:
        break;
    }
}

void sound_read_midi_pack(int buffer, int bank, int callback)
{
    if (bank < 0 || bank > 1)
        bank = 0;
    archive_read_file(6, bank, 0, buffer, 0, callback);
}

void sound_download_midi_pack(char *data)
{
    char *source = data;
    SoundFile *file = (SoundFile *)data;
    long size;
    void *mem;

    source += file[1].offset;
    file += 2;
    mem = g_sound_work.mem;
    size = ABS(file->size);
    sdMemBlkSetPrm(mem, source, size, -1, 0);
    sdBankDownload(mem, 0x42534d53, 0);
    source = source + size;
    ++file;
    size = ABS(file->size);
    sdMemBlkSetPrm(mem, source, size, -1, 0);
    sdBankDownload(mem, 0x42504d53, 0);
    sdSndSetFxPrg(2, 0);
}

void midi_start_song(int song)
{
    sdSndSetFxPrg(2, 0);
    midi_play_song(song);
}

void midi_play_event(int song)
{
    MidiStat stat;
    void *port = g_sound_work.midi[g_midi_event_port];

    g_midi_event_port++;
    if (g_midi_event_port >= 8)
        g_midi_event_port = 2;
    sdMidiSetVol(port, g_sound_volumes.level[3], 0);
    sdMidiPlay(port, 0, song, 0);
}

void midi_play_song(int song)
{
    MidiStat stat;
    void *port = g_sound_work.midi[1];

    sdMidiGetStat(port, &stat);
    if (stat.flags & 1)
        sdMidiStop(port);
    g_sound_work.song = song;
    sdMidiSetVol(port, g_sound_volumes.level[1], 0);
    sdMidiPlay(port, 0, song, 0);
}

void midi_toggle_pause(void)
{
    MidiStat stat;
    int flags, flag;
    void *port = g_sound_work.midi[1];

    sdMidiGetStat(port, &stat);
    flag = flags = stat.flags;
    if (flag & 1) {
        if (flags & 2) {
            sdSndSetFxPrg(2, 0);
            sdMidiContinue(port);
        } else
            sdMidiPause(port);
    }
}

void midi_stop_songs(void)
{
    MidiStat stat;
    int i;
    void **port = g_sound_work.midi + 1;

    for (i = 1; i < 8; i++, port++)
        sdMidiStop(*port);
}

int midi_is_playing(void)
{
    int playing;
    void *port = g_sound_work.midi[1];
    MidiStat stat;

    sdMidiGetStat(port, &stat);
    if (stat.flags & 1)
        playing = 1;
    else
        playing = 0;
    return playing;
}

void midi_play_weapon_note(int note, int pan)
{
    MidiMessage message[8];
    MidiMessage *mes;
    SoundWork *work;
    int voice, vol;
    int *last;
    void *port;

    if (note >= 56)
        vol = g_shot_bank_volume_offsets[3];
    else
        vol = g_shot_bank_volume_offsets[4];
    work = &g_sound_work;
    voice = work->voice;
    port = work->midi[0];
    vol += g_sound_volumes.level[3];
    note += 24;
    if (g_match_scene == SC_SCENE_REPLAY)
        vol -= 8;
    sdMidiSetVol(port, vol, 0);
    mes = message;
    pan *= 8;
    pan += 0x2000;
    pan &= 127;
    last = &g_midi_voice_last_note[voice];
    sdMidiSetMes(port, mes, voice + 128, *last);
    sdMidiSendMes(port, mes, 0);
    sdMidiSetPitch(port, pan, 0);
    sdMidiSetMes(port, mes, voice + 144, note, 127);
    sdMidiSendMes(port, mes, 0);
    *last = note;
    work->voice = (voice + 1) & 15;
}

void midi_init_effect_channels(void)
{
    register int i;
    MidiMessage message;
    MidiMessage *mes;
    void **ports;
    void *port;

    ports = g_sound_work.midi;
    mes = &message;
    port = *ports;
    for (i = 0; i < 16; i++) {
        sdMidiSetMes(port, mes, i + 0xB0, 32, 1);
        sdMidiSendMes(port, mes, 0);
        sdMidiSetMes(port, mes, i + 0xC0, 0);
        sdMidiSendMes(port, mes, 0);
        g_midi_voice_last_note[i] = 0;
    }
    sdMidiSetFxLev(port, -16);
}

void midi_duck_volume(void)
{
    sdMidiSetVol(g_sound_work.midi[1], g_sound_volumes.level[1] - 32, 256);
}

void midi_restore_volume(void)
{
    sdMidiSetVol(g_sound_work.midi[1], g_sound_volumes.level[1], 256);
}

void midi_fade_out(int time)
{
    sdMidiSetVol(g_sound_work.midi[1], -127, time);
}

void midi_fade_in(int time)
{
    sdMidiSetVol(g_sound_work.midi[1], g_sound_volumes.level[1], time);
}

void sound_stop_all(void)
{
    sound_reset_shot_list();
    sdSndStopAll();
}

void sound_update(void)
{
    stream_update_all();
    sound_update_shots();
}

void sound_free_memory_block(void)
{
    sdMemBlkDestroy(g_sound_work.mem);
}

void bgm_open_stream(void)
{
    SoundWork *work = &g_sound_work;
    Stream *stream;
    StreamSetup setup;

    work->stream_buffer[0] = work->buffer[0];
    work->stream_buffer[1] = 0x8000 + (char *)work;
    setup = g_bgm_stream_setup;
    stream = stream_alloc();
    g_sound_work.stream = stream;
    stream_open(stream, &setup, g_sound_work.stream_buffer, 2);
    stream_set_base_volume(stream, 104, 0);
}

int bgm_get_name(int track)
{
    return g_bgm_tracks[track].name;
}

void bgm_apply_fx_program(int number)
{
    StreamTrack *track = &g_bgm_tracks[number];

    if (track->volume != -1)
        sdSndSetFxPrg(track->volume, track->fx_program);
}

void bgm_play(int number)
{
    StreamWork *work = &g_file_work;
    StreamTrack *track;
    int volume;
    Stream *stream = g_sound_work.stream;
    int kind;

    if (stream_get_state(stream) == SC_STREAM_PLAYING)
        stream_stop(stream);
    track = &g_bgm_tracks[number];
    kind = track->sample_bits;
    if (kind == 16)
        work->read_limit = 0x4000;
    else
        work->read_limit = kind == 8 ? 0xC0000 : 0x200000;
    if (number != work->track) {
        stream_set_format(stream, 44100, kind);
        stream_open_files(stream, track, track->loop_start, track->loop_end, 0);
        if (track->volume != -1)
            sdSndSetFxPrg(track->volume, track->fx_program);
        if (number >= 43 && number <= 45) {
            stream_set_fx_send(stream, 14, 0, 39);
        } else {
            stream_set_fx_send(stream, 14, 0, 0);
        }
        volume = track->volume_offset;
        stream_set_volume(stream, g_stream_volume[0] + volume, 0);
        work->volume = volume;
        work->track = number;
        work->track_name = track->name;
    }
    file_queue_swap_for_stream();
    stream_start(stream, 0);
    work->bgm_start_pending = 1;
}

void bgm_set_offset(int offset)
{
    Stream *stream = g_sound_work.stream;

    stream->offset = offset;
}

void bgm_toggle_pause(void)
{
    StreamWork *work = &g_file_work;
    Stream *stream = g_sound_work.stream;

    if (stream_get_state(stream) == SC_STREAM_PLAYING)
        stream_pause(stream);
    else
        bgm_play(work->track);
}

void bgm_duck_volume(void)
{
    Stream *stream = g_sound_work.stream;

    stream_set_volume(stream, g_file_work.volume + g_stream_volume[0] - 8, 256);
}

void bgm_restore_volume(void)
{
    Stream *stream = g_sound_work.stream;

    stream_set_volume(stream, g_file_work.volume + g_stream_volume[0], 256);
}

void bgm_fade_out(int time)
{
    Stream *stream = g_sound_work.stream;

    stream_set_volume(stream, -104, time);
}

void bgm_fade_in(int time)
{
    Stream *stream = g_sound_work.stream;

    stream_set_volume(stream, g_file_work.volume + g_stream_volume[0], time);
}

int bgm_is_playing(void)
{
    int state = stream_get_state(g_sound_work.stream);

    if (state == SC_STREAM_PLAYING || g_bgm_start_pending == 1)
        return 1;
    return 0;
}

void bgm_restart_stream(void)
{
    Stream *stream = g_sound_work.stream;

    stream_start(stream, 0);
}

void bgm_stop(void)
{
    Stream *stream = g_sound_work.stream;

    stream_stop(stream);
    stream_set_fx_send(stream, 14, 0, 0);
}

void bgm_set_loop(int value)
{
    Stream *stream = g_sound_work.stream;
    int state;

    state = stream_set_loop(stream, value);
}

/* Open the eight one-shot ports. */
void sound_open_shot_ports(void)
{
    ShotList *list = &g_sound_work.shot;
    ShotNode *node;
    int i;

    node = list->node;
    i = 8;
    while (i) {
        sdShotOpenPort(&node->port);
        sdShotSetFxLev(node->port, 0);
        node++;
        i--;
    }
    midi_init_effect_channels();
}

void sound_reset_shot_list(void)
{
    ShotList *list = &g_sound_work.shot;
    ShotNode *node, *prev;
    ShotNode **playing;
    int i;

    node = list->node;
    list->free = node;
    list->head = 0;
    prev = 0;
    for (i = 0; i < 7; i++) {
        node->prev = prev;
        node->next = node + 1;
        prev = node;
        node++;
    }
    list->tail = node;
    node->prev = prev;
    node->next = 0;
    playing = list->playing;
    for (i = 0; i < 8; i++) {
        *playing = 0;
        playing++;
    }
    list->delay = 0;
    list->next = 0;
}

/* Return finished shots to the free list. */
void sound_update_shots(void)
{
    ShotStat stat;
    ShotList *list = &g_sound_work.shot;
    ShotNode *node = list->head;
    ShotNode *next, *prev, *free;
    int delay;

    while (node) {
        if (node->age == 0) {
            sdShotGetStat(node->port, &stat);
            if (!(stat.flags & 1)) {
                list->playing[node->id] = 0;
                prev = node->prev;
                next = node->next;
                if (prev) {
                    if (node == list->head)
                        list->head = next;
                    prev->next = next;
                    if (!next)
                        list->tail = prev;
                    else
                        next->prev = prev;
                    free = list->free;
                    list->free = node;
                    node->next = free;
                    node->prev = 0;
                    free->prev = node;
                } else
                    list->head = next;
                node = next;
            } else
                node = node->next;
        } else {
            node->age--;
            node = node->next;
        }
    }
    delay = list->delay;
    if (delay > 0) {
        if (--delay == 0)
            sound_play_se(SC_SE_BANK_ANNOUNCER, list->next, 0, 0);
        list->delay = delay;
    }
}

int sound_is_player_shot_playing(int player)
{
    ShotStat stat;

    ShotList *list = &g_sound_work.shot;
    ShotNode *node = list->playing[player];
    int busy;

    if (node)
        busy = 1;
    else
        busy = 0;
    return busy;
}

void sound_play_announcer(int number)
{
    ShotList *list = &g_sound_work.shot;
    Voice *voice;
    Player *player;

    if (number >= 25 && number <= 27) {
        voice = &g_announcer_winner_voices[number - 25];
        player = &g_fighters[*voice->player];
        if (voice->length == 0) {
            list->next = number;
            number = player->character;
            list->delay = g_character_name_voice_lengths[number];
            number += 31;
        } else {
            list->next = player->character + 31;
            list->delay = voice->length;
        }
    } else
        list->delay = 0;
    sound_play_se(SC_SE_BANK_ANNOUNCER, number, 0, 0);
}

/* Plays a sound effect: number of bank kind. player is 0 or 1 if the sound belongs to a fighter, who has one voice
 * that a new sound cuts off, and negative if any free voice may play it. Bank 4 goes to the MIDI player instead. */
void sound_play_se(int kind, int number, int pitch, int player)
{
    ShotList *list;
    ShotNode *voice, *next, *prev;
    void *port;
    int volume;

    if (g_option_item_se_volume[0].ready != 0) {
        if (kind != 4) {
            list = &g_sound_work.shot;
            /* The voice of the player, or a new one put at the end of the list. */
            if (player >= 0) {
                voice = list->playing[player];
                if (!voice) {
                    voice = list->free;
                    if (voice == list->head)
                        return;
                    next = voice->next;
                    list->free = next;
                    next->prev = 0;
                    next = list->tail;
                    voice->prev = next;
                    voice->next = 0;
                    if (!list->head)
                        list->head = voice;
                    list->tail = voice;
                    next->next = voice;
                    list->playing[player] = voice;
                }
            } else {
                /* Any free voice. */
                voice = list->free;
                if (voice == list->head)
                    return;
                next = voice->next;
                list->free = next;
                next->prev = 0;
                if (!list->head) {
                    next = list->tail;
                    voice->prev = next;
                    voice->next = 0;
                    list->tail = voice;
                    next->next = voice;
                } else {
                    next = list->head;
                    voice->prev = next->prev;
                    voice->next = next;
                    voice->prev->next = next->prev = voice;
                }
            }
            /* Play it; in a replay everything not attributed to player 1 (player != 0, including player 2 and unowned -1) is quieter. */
            port = voice->port;
            voice->id = player;
            voice->age = 2;
            volume = g_sound_volumes.level[4] + g_shot_bank_volume_offsets[kind];
            if (g_match_scene == SC_SCENE_REPLAY && player)
                volume -= 8;
            sdShotSetVol(port, volume, 0);
            sdShotSetPitch(port, pitch, 0);
            sdShotPlay(port, kind, number, 0);
        } else
            midi_play_weapon_note(number, pitch);
    }
}

void sound_stop_effects(void)
{
    sdShotStopAll();
    sdMidiStop(g_sound_work.midi[0]);
    sound_reset_shot_list();
}

typedef struct {
    int unk_0000[5891];
    int bank;
} Holder;

extern void *g_sound_mem_block;

void sound_load_fighter_voice_bank(Holder *player, void *data, int size)
{
    void *block = g_sound_mem_block;

    sdMemBlkSetPrm(block, data, size, -1, 0);
    sdBankDownload(block, 0x42534F53, player->bank);
}

void sound_load_bank(void *data, int size, int type, int number)
{
    void *block = g_sound_mem_block;

    sdMemBlkSetPrm(block, data, size, -1, 0);
    sdBankDownload(block, type, number);
}

typedef struct Fighter {
    char unk_0000[0x5C0C];
    int side; /* 0x5C0C */
    char unk_5C10[0x20];
    int character; /* 0x5C30 */
    char unk_5C34[0xF4];
    int style; /* 0x5D28 */
    char unk_5D2C[12];
    struct Fighter *opponent; /* 0x5D38 */
    char unk_5D3C[0x74];
    struct {
        char unk_00[0x34];
        float height;
    } * body; /* 0x5DB0 */
    char unk_5DB4[0x7844 - 0x5DB4];
    float voice_tone; /* 0x7844 */
    int unk_7848[3];
    int thrown; /* 0x7854 */
    int step_sound_set; /* 0x7858: by character; 1 adds a second sound to every step and fall */
    int unk_785C;
    int attack_sound; /* 0x7860 */
    int attack_sound_variant;
    int attack_sound_count;
    int hit_sound; /* 0x786C */
    int hit_sound_variant;
    int hit_sound_count; /* 0x7874 */
    char unk_7878[0x7C40 - 0x7878];
    int move_bank;
    char unk_7C44[0x7F24 - 0x7C44];
    int attack_power; /* 0x7F24 */
} Fighter;

typedef struct {
    unsigned short unk_00[9];
    unsigned short floor, wall;
} Stage;
typedef struct {
    char unk_000[448];
    Stage *stage;
} Scene;

extern unsigned short g_voice_sound_table[][44], g_voice_sound_table_borrowed[][44];
extern unsigned short g_voice_sound_table_kind4[][16];
extern unsigned short g_voice_sound_table_kind5[][4];
extern int g_weapon_swing_sounds[][9], g_weapon_hit_sounds[][9], g_weapon_guard_sounds[][9];
extern int g_footstep_sounds[][10], g_body_fall_sounds[][10], g_landing_sounds[][10];
extern int g_common_sound_table[];
extern int g_system_demo_kind;
extern Scene g_match;
extern int rand(void);
extern void wind_start_blow_gust(Fighter *fighter, int blow);
extern void face_play_script(Fighter *fighter, int sound, float tone);

#define MIN(a, b) ((a) > (b) ? (b) : (a))

/* Play one of a fighter's sounds. */
void fighter_play_sound(register Fighter *fighter, register int number)
{
    int work;
    register int tune;
    register int two;
    register int level;
    int blow;
    register float shift;
    int kind;
    int sound;
    int side;
    int offset;
    int four;
    int voice;
    register int pitch;
    int rank;
    float scale;
    int one;

    voice = fighter->character;
    scale = 0.0234375f;
    switch (number / 16) {
    case 0:
    case 1:
    case 2:
        if (voice == SC_CHAR_EDGE_MASTER)
            sound = g_voice_sound_table_borrowed[fighter->style][number];
        else
            sound = g_voice_sound_table[voice][number];
        goto play;
    case 3:
    case 4:
        number -= 48;
        sound = g_voice_sound_table_kind4[voice][number];
        goto play;
    case 5:
    case 6:
    case 7:
        number -= 80;
        sound = g_voice_sound_table_kind5[voice][number];
    play:
        if (sound == 0xFFFF)
            return;
        if (voice == SC_CHAR_NIGHTMARE)
            offset = -768;
        else
            offset = 0;
        scale = fighter->voice_tone;
        offset += scale * 512.0f;
        sound_play_se(fighter->side, sound, offset, fighter->side + 1);
        face_play_script(fighter, sound, scale);
        return;
    case 8:
        scale = 0.0078125f;
        if (0)
            fighter->side = blow + number; /* SHC regalloc barrier */
        number -= 128;
        one = 1;
        four = 4;
        two = 2;
        if (number-- == 0) {
            tune = fighter->attack_sound_count * 512 - 512 + (rand() & SC_RAND_MAX) * scale;
            blow = fighter->attack_sound;
            if (g_system_demo_kind < 0)
                wind_start_blow_gust(fighter, blow);
            if (blow == 4 && fighter->attack_sound_variant == 3)
                blow = one;
            rank = MIN(fighter->attack_power / four, two);
            if (!rank)
                tune -= 512;
            else
                rank--;
            if (0)
                side = 0; /* SHC regalloc barrier */
            sound = g_weapon_swing_sounds[rank][blow];
        } else if (number == 0) {
            tune = fighter->hit_sound_count * 512 + (rand() & SC_RAND_MAX) * scale;
            if (0) /* SHC regalloc barrier */
                rand();
            kind = fighter->hit_sound;
            if (kind == 4 && fighter->hit_sound_variant == 3)
                kind = one;
            level = MIN(fighter->opponent->attack_power / four, two);
            sound = g_weapon_hit_sounds[level][kind];
            sound_play_se(SC_SE_BANK_WEAPON, sound, tune, SC_SE_VOICE_ANY);
            kind = fighter->thrown;
            if (kind == 4 && fighter->hit_sound_variant == 3)
                kind = one;
            sound = g_weapon_hit_sounds[level][kind];
        } else {
            tune = fighter->hit_sound_count * 512 - 512 + (rand() & SC_RAND_MAX) * scale;
            if (fighter->move_bank == 1)
                kind = fighter->hit_sound;
            else
                kind = fighter->attack_sound;
            if (kind == 4) {
                level = fighter->hit_sound_variant;
                if (level == 3) {
                    kind = one;
                    level = MIN(fighter->opponent->attack_power / four, two);
                }
            } else {
                level = MIN(fighter->opponent->attack_power / four, two);
            }
            sound = g_weapon_guard_sounds[level][kind];
        }
        if (0)
            fighter->side = level; /* SHC regalloc barrier */
        if (0)
            while (side)
                ; /* SHC regalloc barrier */
        sound_play_se(SC_SE_BANK_WEAPON, sound, tune, SC_SE_VOICE_ANY);
        return;
    case 9:
        if (0)
            if (rank)
                blow = 0; /* SHC regalloc barrier */
        number -= 144;
        if (number-- == 0) {
            pitch = (rand() & SC_RAND_MAX) * scale;
            side = fighter->step_sound_set;
            if (side == 1)
                sound_play_se(SC_SE_BANK_WEAPON, 56, pitch, SC_SE_VOICE_ANY);
            pitch += 256;
            sound = g_footstep_sounds[side][g_match.stage->floor];
        } else if (number-- == 0) {
            pitch = (rand() & SC_RAND_MAX) * scale;
            level = fighter->step_sound_set;
            if (level == 1) {
                if (0) /* SHC regalloc barrier */
                    sound_play_se(SC_SE_BANK_WEAPON, level, pitch, SC_SE_VOICE_ANY);
                else
                    sound_play_se(SC_SE_BANK_WEAPON, level = 56, pitch, SC_SE_VOICE_ANY);
            }
            pitch += -256;
            sound = 57;
        } else if (number-- == 0) {
            pitch = (rand() & SC_RAND_MAX) * scale;
            side = fighter->step_sound_set;
            if (side == 1)
                sound_play_se(SC_SE_BANK_WEAPON, 56, pitch, SC_SE_VOICE_ANY);
            pitch += -256;
            sound = g_body_fall_sounds[side][g_match.stage->floor];
        } else if (number-- == 0) {
            pitch = (rand() & SC_RAND_MAX) * scale;
            side = fighter->step_sound_set;
            if (side == 1)
                sound_play_se(SC_SE_BANK_WEAPON, 56, pitch, SC_SE_VOICE_ANY);
            pitch += 1536;
            sound = g_body_fall_sounds[side][g_match.stage->floor];
        } else {
            if (fighter->body->height < -3.0f)
                return;
            pitch = (rand() & SC_RAND_MAX) * scale;
            if (number)
                kind = g_match.stage->wall;
            else
                kind = g_match.stage->floor;
            if (kind == 9)
                return;
            pitch += -256;
            sound = g_landing_sounds[fighter->step_sound_set][kind];
        }
        sound_play_se(SC_SE_BANK_WEAPON, sound, pitch, SC_SE_VOICE_ANY);
        return;
    default:
        work = (rand() & SC_RAND_MAX) * scale;
        number -= 160;
        if (0)
            sound_play_se(0, 0, 0, 0); /* SHC regalloc barrier */
        sound = g_common_sound_table[number];
        sound_play_se(SC_SE_BANK_MENU, sound, work, SC_SE_VOICE_ANY);
        return;
    }
}

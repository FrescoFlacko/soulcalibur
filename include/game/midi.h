/* Audio64 library calls and types used by the sound code, with the SDK's sg_sd.h parameter types. */
#ifndef GAME_AUDIO64_H
#define GAME_AUDIO64_H

typedef struct {
    int unk[4];
    int pad_10;
    int pad_14;
    int flags;
} MidiStat;
typedef struct {
    int unk[6];
    int flags;
} ShotStat;
typedef struct {
    unsigned char member[4];
} MidiMessage;

extern int sdMidiSetVol(void *port, const signed char vol, const int time);
extern int sdMidiGetStat(void *port, MidiStat *stat);
extern int sdMidiPlay(void *port, const signed char bank, const signed char number,
                      const signed char priority);
extern int sdMidiStop(void *port);
extern int sdMidiContinue(void *port);
extern int sdMidiPause(void *port);
extern int sdMidiSetMes(void *port, MidiMessage *message, const unsigned char status, ...);
extern int sdMidiSendMes(void *port, const MidiMessage *message, const signed char priority);
extern int sdMidiSetPitch(void *port, const short pitch, const int time);
extern int sdMidiSetFxLev(void *port, const signed char level);
extern int sdSndSetFxPrg(const signed char program, const signed char out);
extern int sdSndStopAll(void);
extern int sdBankDownload(void *block, const int type, const signed char bank);
extern int sdMemBlkDestroy(void *block);
extern int sdShotGetStat(void *port, ShotStat *stat);
extern int sdShotSetVol(void *port, const signed char vol, const int time);
extern int sdShotSetPitch(void *port, const short pitch, const int time);
extern int sdShotSetFxLev(void *port, const signed char level);
extern int sdShotPlay(void *port, const signed char bank, const signed char number,
                      const signed char priority);
extern int sdShotOpenPort(void **port);
extern int sdShotStopAll(void);

#endif

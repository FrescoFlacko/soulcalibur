/* @unit 8c0f6da0-8c0f6e40 -round=zero -speed */
typedef struct Fighter {
    char unk_0000[0x5D38];
    struct Fighter *opponent;
    char unk_5D3C[0x786C - 0x5D3C];
    int hit_sound_character;
    int hit_sound_on;
    int hit_sound_variant;
    char unk_7878[0x7C40 - 0x7878];
    int move_set;
    char unk_7C44[0x7F24 - 0x7C44];
    int attack_power;
    char unk_7F28[0x86DC - 0x7F28];
} Fighter;

typedef struct {
    signed char hit_sound;
    char unk_01[0x28 - 0x01];
} CharInfo;

extern Fighter g_fighters[];
extern CharInfo g_character_info_hit_sound[];
extern int rand(void);
extern void fighter_play_sound(Fighter *f, int n);

void results_announce_character(int n)
{

    g_fighters->move_set = 1;
    g_fighters->hit_sound_on = 1;
    g_fighters->opponent->attack_power = 15;
    g_fighters->hit_sound_variant = rand() % 3;
    g_fighters->hit_sound_character = g_character_info_hit_sound[n].hit_sound;
    fighter_play_sound(g_fighters, 130);
}

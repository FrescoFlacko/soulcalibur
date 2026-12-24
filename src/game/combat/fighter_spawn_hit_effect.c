/* @unit 8c0198a0-8c019b00 -round=zero -speed */
/* Shows the spark and plays the sound of a hit or a guard. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

extern float g_camera_yaw;
extern char g_camera_shake_offset[];
extern int move_get_reaction_type(Fighter *f, int v);
extern float math_fixed12_to_float(int n);
extern int effect_spawn_hit(Fighter *f, int *v, int a, int n);
extern int effect_spawn_guard(Fighter *f, int *v, int a, int n);
extern int effect_spawn_guard_impact(Fighter *f, int *v, int a, int n);
extern void hitbox_find_weapon_contact(Fighter *f);
extern void replay_record_event(Fighter *f, int v);
extern void flash_light_start_recorded(Fighter *f, int bits);
extern void math_polar_to_vector(void *p, float a, float b, float c);
extern int mission_is_enemy_wave_rule(void);

/* flash_light_start_recorded: one value for each way the blow ended. */
#define FLASH_LIGHT_HIT 0x88
#define FLASH_LIGHT_GUARD 32
#define FLASH_LIGHT_IMPACT 0x98
#define FLASH_LIGHT_WEAPON_GUARD 34
#define SHAKE_STRENGTH 0.008f
#define IMPACT_TILT (-0.0555555553f) /* 20 degrees, in turns */

void fighter_spawn_hit_effect(Fighter *f)
{
    Fighter *opp = f->opponent;
    int power = opp->attack_power;
    Step *row;
    struct {
        float x, y;
    } angles;
    int hit;

    switch (move_get_reaction_type(f, f->move_id)) {
    case SC_REACTION_HIT:
    case SC_REACTION_LAUNCHED:
        row = &f->step[f->knockback_index];
        angles.x = math_fixed12_to_float(row->turn);
        angles.y = math_fixed12_to_float(row->angle);
        hit = effect_spawn_hit(f, f->contact_point, f->contact_bone, power);
        replay_record_event(f, hit);
        flash_light_start_recorded(f, FLASH_LIGHT_HIT);
        math_polar_to_vector(g_camera_shake_offset, SHAKE_STRENGTH,
                             angles.y + g_camera_yaw + SC_QUARTER_TURN, angles.x);
        break;
    case SC_REACTION_GUARD:
        row = &f->step[3];
        angles.x = math_fixed12_to_float(row->turn);
        angles.y = math_fixed12_to_float(row->angle);
        hit = effect_spawn_guard(f, f->contact_point, f->contact_bone, power);
        replay_record_event(f, hit);
        flash_light_start_recorded(f, FLASH_LIGHT_GUARD);
        math_polar_to_vector(g_camera_shake_offset, SHAKE_STRENGTH,
                             angles.y + g_camera_yaw + SC_QUARTER_TURN, angles.x);
        if (mission_is_enemy_wave_rule() == 0)
            opp->attack_result = -2;
        else
            opp->attack_result = 0;
        if (0) { /* no code: only sets the register order */
            angles.x = math_fixed12_to_float(power);
            angles.x = math_fixed12_to_float(power);
            replay_record_event(f, 32);
        }
        break;
    case SC_REACTION_IMPACT_3:
    case SC_REACTION_IMPACT_4:
        angles.x = IMPACT_TILT;
        angles.y = f->opponent->heading;
        hit = effect_spawn_guard_impact(opp, opp->contact_point, opp->contact_bone, power);
        replay_record_event(f, hit);
        flash_light_start_recorded(f, FLASH_LIGHT_IMPACT);
        break;
    case 5:
        row = &f->step[3];
        angles.x = math_fixed12_to_float(row->turn);
        angles.y = math_fixed12_to_float(row->angle);
        hitbox_find_weapon_contact(f);
        hit = effect_spawn_guard(f, f->contact_point, f->contact_bone, power);
        replay_record_event(f, hit);
        flash_light_start_recorded(f, FLASH_LIGHT_WEAPON_GUARD);
        break;
    }
}

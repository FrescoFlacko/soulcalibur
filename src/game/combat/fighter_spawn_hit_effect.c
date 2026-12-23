/* @unit 8c0198a0-8c019b00 -round=zero -speed */
#include "game/battle.h"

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

void fighter_spawn_hit_effect(Fighter *f)
{
    Fighter *opp = f->opponent;
    int n = opp->attack_power;
    Step *row;
    struct { float x, y; } v;
    int hit;

    switch (move_get_reaction_type(f, f->move_id)) {
    case 1:
    case -1:
        row = &f->step[f->knockback_index];
        v.x = math_fixed12_to_float(row->turn);
        v.y = math_fixed12_to_float(row->angle);
        hit = effect_spawn_hit(f, f->contact_point, f->contact_bone, n);
        replay_record_event(f, hit);
        flash_light_start_recorded(f, 0x88);
        math_polar_to_vector(g_camera_shake_offset, 0.008f, v.y + g_camera_yaw + 0.25f, v.x);
        break;
    case 2:
        row = &f->step[3];
        v.x = math_fixed12_to_float(row->turn);
        v.y = math_fixed12_to_float(row->angle);
        hit = effect_spawn_guard(f, f->contact_point, f->contact_bone, n);
        replay_record_event(f, hit);
        flash_light_start_recorded(f, 32);
        math_polar_to_vector(g_camera_shake_offset, 0.008f, v.y + g_camera_yaw + 0.25f, v.x);
        if (mission_is_enemy_wave_rule() == 0)
            opp->attack_result = -2;
        else
            opp->attack_result = 0;
        if (0) { /* no code: only sets the register order */
            v.x = math_fixed12_to_float(n);
            v.x = math_fixed12_to_float(n);
            replay_record_event(f, 32);
        }
        break;
    case 3:
    case 4:
        v.x = -0.0555555553f;
        v.y = f->opponent->heading;
        hit = effect_spawn_guard_impact(opp, opp->contact_point, opp->contact_bone, n);
        replay_record_event(f, hit);
        flash_light_start_recorded(f, 0x98);
        break;
    case 5:
        row = &f->step[3];
        v.x = math_fixed12_to_float(row->turn);
        v.y = math_fixed12_to_float(row->angle);
        hitbox_find_weapon_contact(f);
        hit = effect_spawn_guard(f, f->contact_point, f->contact_bone, n);
        replay_record_event(f, hit);
        flash_light_start_recorded(f, 34);
        break;
    }
}

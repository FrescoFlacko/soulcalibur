/* @unit 8c011be0-8c012020 -round=zero -speed */
#include "game/battle.h"

extern GameState g_match;
extern Damage g_battle_mode_work;
extern float mission_get_hit_limit_damage(void);
extern void mission_steal_life(Fighter *f, float v);
extern void fighter_start_ko_fall(Fighter *f);
extern int mission_is_enemy_wave_rule(void);
extern void mission_count_enemy_defeat(Fighter *f);

void fighter_apply_damage(Fighter *f)
{
    float v = f->pending_damage;
    Fighter *opp = f->opponent;
    float g = f->pending_down_time;
    float w = f->life_recovery;
    int flag;
    float k;

    if (v == 0.0f && g == 0.0f && w == 0.0f)
        return;
    if (g_match.scene == 2)
        return;
    if (g_match.rule == 8) {
        if (!(2.0f > v)) {
            if (g_match.mission_target_side != -1)
                g_match.mission_target_side = f->side;
            if (g_match.unk_03A0 != -1)
                g_match.unk_03A0 = f->side;
        }
        if (v > 0.0f) {
            switch (g_match.mission_condition) {
            case 10:
                v = mission_get_hit_limit_damage();
                g_battle_mode_work.count[f->side]++;
                f->mission_hit_count++;
                break;
            }
        }
    }
    k = 4.0f;
    if (g_match.sudden_death)
        v *= k;
    if (g_match.rule == 5 && v > 0.0f)
        v = 300.0f;
    f->down_time += g;
    f->pending_damage = f->pending_down_time = 0.0f;
    v *= f->damage_scale;
    v *= f->handicap_scale;
    if (g_match.round_result == 0)
        flag = 1;
    else
        flag = 0;
    switch (g_match.rule) {
    case 7:
        g_battle_mode_work.total[f->side] += v;
        if (f->life_recovery > 0.0f)
            flag = 1;
        break;
    case 4:
        if (f->life_recovery > 0.0f && f->control_type == 0)
            flag = 1;
        break;
    case 8:
        if (f->life_recovery > 0.0f)
            flag = 1;
        break;
    }
    if (flag) {
        int n;
        float d;

        f->life -= v;
        n = (int)v;
        f->damage_taken = n;
        opp->damage_dealt = n;
        if (opp->life_steal_on && f->defeat_kind == 0)
            mission_steal_life(opp, v);
        if (w > 0.0f) {
            switch (g_match.scene) {
            case 1:
                d = g_match.rule == 8 ? k : 1.0f;
                d = f->life_recovery > d ? d : f->life_recovery;
                f->life_recovery -= d;
                f->life += d;
                break;
            case 0:
            case 24:
                d = 2.4f;
                d = f->life_recovery > d ? d : f->life_recovery;
                f->life_recovery -= d;
                f->life += d;
                break;
            }
            if (f->life >= f->max_life) {
                f->life = f->max_life;
                f->life_recovery = 0.0f;
            }
        }
    } else
        f->life_recovery = 0.0f;
    if (g_match.rule == 6) {
        if (f->control_type == 1) {
            g_battle_mode_work.sum += v;
            g_battle_mode_work.last = v;
            g_battle_mode_work.combo_count = f->combo_count;
            g_battle_mode_work.last_multiplier = f->damage_multiplier;
            g_battle_mode_work.multiplier_show_time = 60;
            g_battle_mode_work.combo_show_time = 240;
        }
        f->life = 960.0f;
    }
    if (f->life > 0.0f)
        return;
    switch (g_match.scene) {
    default:
        return;
    case 1:
    case 22:
    case 17:
    case 18:
        break;
    }
    f->life = 0.0f;
    f->life_recovery = 0.0f;
    if (g_match.round_result == 0)
        f->defeat_kind = 1;
    switch (f->defeat_kind) {
    default:
        fighter_start_ko_fall(f);
        break;
    case 3:
    case 8:
        break;
    }
    if (mission_is_enemy_wave_rule())
        mission_count_enemy_defeat(f);
}

void fighter_commit_life_recovery(Fighter *f)
{
    f->life += f->life_recovery;
    f->life_recovery = 0.0f;
    f->life = f->life > 240.0f ? 240.0f : f->life;
}

void fighter_reset_run_buildup(Fighter *f)
{
    f->run_buildup = 0.0f;
    f->run_buildup_step = 0.0f;
    f->unk_7ED0 = 0.0f;
    f->unk_7EDC = 0.0f;
}

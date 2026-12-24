/* @unit 8c011be0-8c012020 -round=zero -speed */
/* Takes damage off a fighter's life, unless the scene, the rule or a mission forbids it. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

extern GameState g_match;
extern Damage g_battle_mode_work;
extern float mission_get_hit_limit_damage(void);
extern void mission_steal_life(Fighter *f, float v);
extern void fighter_start_ko_fall(Fighter *f);
extern int mission_is_enemy_wave_rule(void);
extern void mission_count_enemy_defeat(Fighter *f);

#define RECOVERY_STEP 4.0f
#define KILLING_DAMAGE 300.0f
#define FULL_GAIN 2.4f /* one percent of a full life bar */
#define MULTIPLIER_SHOW_FRAMES 60
#define COMBO_SHOW_FRAMES 240
#define PRACTICE_DUMMY_LIFE 960.0f

/* Applies the damage and down time that hits left waiting, and gives back life that is recovering. The scales for
 * sudden death, handicap and the rule are applied here. Missions and practice add their own counts, and practice
 * refills the life afterwards. A fighter whose life reaches zero is knocked out, unless the scene does not allow it. */
void fighter_apply_damage(Fighter *f)
{
    float damage = f->pending_damage;
    Fighter *opp = f->opponent;
    float down_time = f->pending_down_time;
    float recovery = f->life_recovery;
    int can_lose_life;
    float recovery_step;

    if (damage == 0.0f && down_time == 0.0f && recovery == 0.0f)
        return;
    if (g_match.scene == SC_SCENE_CONTINUE)
        return;
    if (g_match.rule == SC_RULE_MISSION) {
        if (!(2.0f > damage)) {
            if (g_match.mission_target_side != -1)
                g_match.mission_target_side = f->side;
            if (g_match.unk_03A0 != -1)
                g_match.unk_03A0 = f->side;
        }
        if (damage > 0.0f) {
            switch (g_match.mission_condition) {
            case SC_MISSION_HIT_LIMIT:
                damage = mission_get_hit_limit_damage();
                g_battle_mode_work.count[f->side]++;
                f->mission_hit_count++;
                break;
            }
        }
    }
    /* Scale the damage. */
    recovery_step = RECOVERY_STEP;
    if (g_match.sudden_death)
        damage *= recovery_step;
    if (g_match.rule == SC_RULE_EXTRA_SURVIVAL && damage > 0.0f)
        damage = KILLING_DAMAGE;
    f->down_time += down_time;
    f->pending_damage = f->pending_down_time = 0.0f;
    damage *= f->damage_scale;
    damage *= f->handicap_scale;
    if (g_match.round_result == SC_RESULT_NONE)
        can_lose_life = 1;
    else
        can_lose_life = 0;
    switch (g_match.rule) {
    case SC_RULE_TEAM_BATTLE:
        g_battle_mode_work.total[f->side] += damage;
        if (f->life_recovery > 0.0f)
            can_lose_life = 1;
        break;
    case SC_RULE_SURVIVAL:
        if (f->life_recovery > 0.0f && f->control_type == SC_CONTROL_HUMAN)
            can_lose_life = 1;
        break;
    case SC_RULE_MISSION:
        if (f->life_recovery > 0.0f)
            can_lose_life = 1;
        break;
    }
    /* Take the life away, then let recovering life come back a little each frame. */
    if (can_lose_life) {
        int whole_damage;
        float gain;

        f->life -= damage;
        whole_damage = (int)damage;
        f->damage_taken = whole_damage;
        opp->damage_dealt = whole_damage;
        if (opp->life_steal_on && f->defeat_kind == SC_DEFEAT_NONE)
            mission_steal_life(opp, damage);
        if (recovery > 0.0f) {
            switch (g_match.scene) {
            case SC_SCENE_FIGHT:
                gain = g_match.rule == SC_RULE_MISSION ? recovery_step : 1.0f;
                gain = f->life_recovery > gain ? gain : f->life_recovery;
                f->life_recovery -= gain;
                f->life += gain;
                break;
            case SC_SCENE_READY:
            case SC_SCENE_RESULT:
                gain = FULL_GAIN;
                gain = f->life_recovery > gain ? gain : f->life_recovery;
                f->life_recovery -= gain;
                f->life += gain;
                break;
            }
            if (f->life >= f->max_life) {
                f->life = f->max_life;
                f->life_recovery = 0.0f;
            }
        }
    } else
        f->life_recovery = 0.0f;
    if (g_match.rule == SC_RULE_PRACTICE) {
        if (f->control_type == SC_CONTROL_CPU) {
            g_battle_mode_work.sum += damage;
            g_battle_mode_work.last = damage;
            g_battle_mode_work.combo_count = f->combo_count;
            g_battle_mode_work.last_multiplier = f->damage_multiplier;
            g_battle_mode_work.multiplier_show_time = MULTIPLIER_SHOW_FRAMES;
            g_battle_mode_work.combo_show_time = COMBO_SHOW_FRAMES;
        }
        f->life = PRACTICE_DUMMY_LIFE;
    }
    /* Out of life: a knockout, but only while fighting. */
    if (f->life > 0.0f)
        return;
    switch (g_match.scene) {
    default:
        return;
    case SC_SCENE_FIGHT:
    case SC_SCENE_KO:
    case SC_SCENE_DEMO_FIGHT:
    case SC_SCENE_DEMO_SHOWCASE:
        break;
    }
    f->life = 0.0f;
    f->life_recovery = 0.0f;
    if (g_match.round_result == SC_RESULT_NONE)
        f->defeat_kind = SC_DEFEAT_KO;
    switch (f->defeat_kind) {
    default:
        fighter_start_ko_fall(f);
        break;
    case SC_DEFEAT_RING_OUT:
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
    f->life = f->life > SC_MAX_LIFE ? SC_MAX_LIFE : f->life;
}

void fighter_reset_run_buildup(Fighter *f)
{
    f->run_buildup = 0.0f;
    f->run_buildup_step = 0.0f;
    f->unk_7ED0 = 0.0f;
    f->unk_7EDC = 0.0f;
}

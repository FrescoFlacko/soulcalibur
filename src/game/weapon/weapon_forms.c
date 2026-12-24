/* @unit 8c02d2e0-8c02d880 -round=zero -speed */
/* Weapons that change shape: katars, nunchaku and whip sword, and which weapon parts show. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

extern float g_katar_angle_table[];
extern int g_system_game_frame;
extern float math_wrap_half_turn(float x);
extern void pose_roll_weapon_bones(Fighter *f);
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define ABS_F(x) ((x) < 0.0f ? -(x) : (x))
extern void weapon_chain_update(Fighter *f);
extern void model_set_weapon_part_mask(int, int);
extern void weapon_reset_katars(Fighter *f);
extern void weapon_update_katars(Fighter *f);
extern void weapon_update_nunchaku(Fighter *f);
extern void weapon_update_whip_sword(Fighter *f);

void noop_stub_fighter_reset(void)
{
}

void noop_stub_move_queue_reset(void)
{
}

void noop_stub_weapon_loaded(void)
{
}

void noop_stub_move_started(void)
{
}

void weapon_reset_form(Fighter *f)
{
    switch (f->style) {
    case SC_CHAR_VOLDO:
        weapon_reset_katars(f);
        break;
    case SC_CHAR_MAXI:
        f->weapon_morph = 0.0f;
        f->whip_extended = 0;
        break;
    case SC_CHAR_IVY:
        f->weapon_morph = 0.0f;
        f->whip_extended = 0;
        break;
    }
}

void weapon_update_form(Fighter *f)
{
    switch (f->style) {
    case SC_CHAR_VOLDO:
        weapon_update_katars(f);
        break;
    case SC_CHAR_MAXI:
        weapon_update_nunchaku(f);
        break;
    case SC_CHAR_IVY:
        weapon_update_whip_sword(f);
        break;
    }
    model_set_weapon_part_mask(f->side, f->visible_parts);
}

/* g_weapon_visible masks: one bit for each part. */
#define PART_FIRST_ONLY 1
#define PARTS_ALL 255
#define PARTS_FIRST_TWO 3
#define KATAR_REST_ANGLE 0.0972222165f /* 35 degrees */
#define KATAR_ANGLE_PULSE 0.0416666679f /* at rest the blades sway by 15 degrees */
#define KATAR_SPIN_AT_FULL_CHARGE 0.0833333358f
#define KATAR_FULL_CHARGE 15.0f
#define KATAR_SPIN_SPEED 0.0555555553f
#define KATAR_SPIN_RETURN 0.0055555553f
#define KATAR_LEAST_SPIN_CHANGE 0.000244140625f
#define KATAR_MAX_STEP 0.0138888885f /* 5 degrees */
#define KATAR_ANGLE_RATE 0.25f
#define KATAR_SPIN_UP_RATE 0.0625f
#define KATAR_SPIN_DOWN_RATE 0.03125f
#define NUNCHAKU_FOLD_STEP (-0.125f)
#define WHIP_FOLD_STEP 0.125f
#define WHIP_EXTEND_STEP 0.875f /* seven steps of folding */

void weapon_set_visible_parts(Fighter *f, int parts)
{
    int mask;

    if (parts == -1) {
        switch (f->style) {
        case SC_CHAR_TAKI:
            mask = PART_FIRST_ONLY;
            break;
        case SC_CHAR_IVY:
            mask = PARTS_ALL;
            break;
        default:
            mask = PARTS_FIRST_TWO;
            break;
        }
    } else {
        mask = parts;
    }
    f->visible_parts = mask;
    model_set_weapon_part_mask(f->side, f->visible_parts);
}

void weapon_reset_katars(register Fighter *f)
{
    Blur *p;
    int i;

    p = f->blur;
    for (i = 0; i < 2; i++, p++) {
        p->a = p->b = KATAR_REST_ANGLE;
        p->n = 0;
        p->d = 0.0f;
        p->c = 0.0f;
    }
}

void weapon_set_katar_angles(Fighter *f, int packed)
{
    Blur *p = f->blur;
    int i;

    for (i = 0; i < 2; i++, p++) {
        p->a = g_katar_angle_table[(unsigned char)packed];
        packed >>= 8;
    }
}

void weapon_set_katar_spin(Fighter *f, int packed)
{
    Blur *p = f->blur;
    int i;

    for (i = 0; i < 2; i++, p++) {
        p->n = (unsigned char)packed;
        packed >>= 8;
    }
}

/* Moves Voldo's two katars. Each blade eases towards the angle that the move asks for, and spins while the move's
 * flag says so (with Soul Charge raising its top speed), then slows down. The second bone of a pair gets the mirrored angle. */
void weapon_update_katars(Fighter *f)
{
    float sine;
    float cosine;
    float pulse;
    register float top_spin;
    register Blur *blade = f->blur;
    register float *angle_out = f->unk_02DC;
    float *spin_out = f->unk_02D4;
    register float fade;
    register float slow;
    register float min_step;
    register float max_step;
    int i;
    int j;

    fsca(g_system_game_frame << 10, &sine, &cosine);
    pulse = sine * KATAR_ANGLE_PULSE;
    switch (f->charge_state) {
    case SC_CHARGE_WINDUP:
    case SC_CHARGE_CHARGING:
        top_spin = f->charge_level * KATAR_SPIN_AT_FULL_CHARGE / KATAR_FULL_CHARGE;
        break;
    default:
        top_spin = KATAR_SPIN_SPEED;
        break;
    }
    fade = KATAR_SPIN_RETURN;
    slow = KATAR_LEAST_SPIN_CHANGE;
    min_step = -KATAR_MAX_STEP;
    max_step = KATAR_MAX_STEP;
    for (i = 0; i < 2; i++, blade++, spin_out++) {
        float goal = blade->a;
        float gap;
        float step;
        register float rate;

        if (goal == KATAR_REST_ANGLE)
            goal += pulse;
        for (j = 0; j < 2; j++) {
            gap = (goal - blade->b) * KATAR_ANGLE_RATE;
            if (gap > 0.0f)
                step = MIN(gap, max_step);
            else
                step = MAX(min_step, gap);
            blade->b += step;
            if (j == 0)
                *angle_out = blade->b;
            else
                *angle_out = -blade->b;
            angle_out++;
        }
        if (blade->n) {
            goal = top_spin;
            rate = KATAR_SPIN_UP_RATE;
        } else {
            goal = 0.0f;
            rate = KATAR_SPIN_DOWN_RATE;
        }
        gap = (goal - blade->d) * rate;
        if (gap > 0.0f)
            step = MAX(slow, gap);
        else
            step = MIN(gap, -KATAR_LEAST_SPIN_CHANGE);
        blade->d += step;
        blade->d = MAX(blade->d, 0.0f);
        if (blade->d > 0.0f)
            blade->c += blade->d;
        else if (blade->c != 0.0f) {
            if (blade->c > 0.0f)
                blade->c -= fade;
            else
                blade->c += fade;
            if (ABS_F(blade->c) < max_step)
                blade->c = 0.0f;
        }
        blade->c = math_wrap_half_turn(blade->c);
        if (i == 0)
            *spin_out = blade->c;
        else
            *spin_out = -blade->c;
    }
    pose_roll_weapon_bones(f);
}

void weapon_update_nunchaku(register Fighter *f)
{
    register float morph = f->weapon_morph;
    register float step;

    if (f->whip_extended)
        step = 1.0f;
    else if (f->attack_phase && f->swing_kind == 0)
        step = NUNCHAKU_FOLD_STEP;
    else if (f->throw_role >= 1)
        step = NUNCHAKU_FOLD_STEP;
    else if (f->guard)
        step = NUNCHAKU_FOLD_STEP;
    else if (f->reaction)
        step = 1.0f;
    else
        step = NUNCHAKU_FOLD_STEP;
    morph += step;
    step = 1.0f > morph ? morph : 1.0f;
    if (!(step > 0.0f))
        step = 0.0f;
    f->weapon_morph = step;
    weapon_chain_update(f);
}

void weapon_update_whip_sword(Fighter *f)
{
    if ((f->attack_phase && f->swing_kind == 0) || f->whip_extended == 0) {
        f->weapon_morph -= WHIP_FOLD_STEP;
        f->weapon_morph = MAX(0.0f, f->weapon_morph);
    } else {
        f->weapon_morph += WHIP_EXTEND_STEP;
        f->weapon_morph = MIN(f->weapon_morph, 1.0f);
    }
    weapon_chain_update(f);
}

/* @unit 8c02d2e0-8c02d880 -round=zero -speed */
#include "game/battle.h"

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
    case 5:
        weapon_reset_katars(f);
        break;
    case 4:
        f->weapon_morph = 0.0f;
        f->whip_extended = 0;
        break;
    case 11:
        f->weapon_morph = 0.0f;
        f->whip_extended = 0;
        break;
    }
}

void weapon_update_form(Fighter *f)
{
    switch (f->style) {
    case 5:
        weapon_update_katars(f);
        break;
    case 4:
        weapon_update_nunchaku(f);
        break;
    case 11:
        weapon_update_whip_sword(f);
        break;
    }
    model_set_weapon_part_mask(f->side, f->visible_parts);
}

void weapon_set_visible_parts(Fighter *f, int n)
{
    int v;

    if (n == -1) {
        switch (f->style) {
        case 3:
            v = 1;
            break;
        case 11:
            v = 255;
            break;
        default:
            v = 3;
            break;
        }
    } else {
        v = n;
    }
    f->visible_parts = v;
    model_set_weapon_part_mask(f->side, f->visible_parts);
}

void weapon_reset_katars(register Fighter *f)
{
    Blur *p;
    int i;

    p = f->blur;
    for (i = 0; i < 2; i++, p++) {
        p->a = p->b = 0.0972222165f;
        p->n = 0;
        p->d = 0.0f;
        p->c = 0.0f;
    }
}

void weapon_set_katar_angles(Fighter *f, int n)
{
    Blur *p = f->blur;
    int i;

    for (i = 0; i < 2; i++, p++) {
        p->a = g_katar_angle_table[(unsigned char)n];
        n >>= 8;
    }
}

void weapon_set_katar_spin(Fighter *f, int n)
{
    Blur *p = f->blur;
    int i;

    for (i = 0; i < 2; i++, p++) {
        p->n = (unsigned char)n;
        n >>= 8;
    }
}

void weapon_update_katars(Fighter *f)
{
    float s;
    float c;
    float pulse;
    register float lim;
    register Blur *p = f->blur;
    register float *q = f->unk_02DC;
    float *r = f->unk_02D4;
    register float fade;
    register float slow;
    register float lo;
    register float hi;
    int i;
    int j;

    fsca(g_system_game_frame << 10, &s, &c);
    pulse = s * 0.0416666679f;
    switch (f->charge_state) {
    case 1:
    case 2:
        lim = f->charge_level * 0.0833333358f / 15.0f;
        break;
    default:
        lim = 0.0555555553f;
        break;
    }
    fade = 0.0055555553f;
    slow = 0.000244140625f;
    lo = -0.0138888885f;
    hi = 0.0138888885f;
    for (i = 0; i < 2; i++, p++, r++) {
        float t = p->a;
        float d;
        float k;
        register float rate;

        if (t == 0.0972222165f)
            t += pulse;
        for (j = 0; j < 2; j++) {
            d = (t - p->b) * 0.25f;
            if (d > 0.0f)
                k = MIN(d, hi);
            else
                k = MAX(lo, d);
            p->b += k;
            if (j == 0)
                *q = p->b;
            else
                *q = -p->b;
            q++;
        }
        if (p->n) {
            t = lim;
            rate = 0.0625f;
        } else {
            t = 0.0f;
            rate = 0.03125f;
        }
        d = (t - p->d) * rate;
        if (d > 0.0f)
            k = MAX(slow, d);
        else
            k = MIN(d, -0.000244140625f);
        p->d += k;
        p->d = MAX(p->d, 0.0f);
        if (p->d > 0.0f)
            p->c += p->d;
        else if (p->c != 0.0f) {
            if (p->c > 0.0f)
                p->c -= fade;
            else
                p->c += fade;
            if (ABS_F(p->c) < hi)
                p->c = 0.0f;
        }
        p->c = math_wrap_half_turn(p->c);
        if (i == 0)
            *r = p->c;
        else
            *r = -p->c;
    }
    pose_roll_weapon_bones(f);
}

void weapon_update_nunchaku(register Fighter *f)
{
    register float a = f->weapon_morph;
    register float v;

    if (f->whip_extended)
        v = 1.0f;
    else if (f->attack_phase && f->swing_kind == 0)
        v = -0.125f;
    else if (f->throw_role >= 1)
        v = -0.125f;
    else if (f->guard)
        v = -0.125f;
    else if (f->reaction)
        v = 1.0f;
    else
        v = -0.125f;
    a += v;
    v = 1.0f > a ? a : 1.0f;
    if (!(v > 0.0f))
        v = 0.0f;
    f->weapon_morph = v;
    weapon_chain_update(f);
}

void weapon_update_whip_sword(Fighter *f)
{
    if ((f->attack_phase && f->swing_kind == 0) || f->whip_extended == 0) {
        f->weapon_morph -= 0.125f;
        f->weapon_morph = MAX(0.0f, f->weapon_morph);
    } else {
        f->weapon_morph += 0.875f;
        f->weapon_morph = MIN(f->weapon_morph, 1.0f);
    }
    weapon_chain_update(f);
}

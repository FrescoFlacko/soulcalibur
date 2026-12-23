/* @unit 8c04ce20-8c04cf60 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { Vec4 x, y, z, t; } Bone;
typedef struct { char unk_0000[724]; float roll[2]; char unk_02DC[23248]; Bone *bones; } Actor;
extern float math_floor(float x);

/* Rolls the last two bones about their own axis. */
void pose_roll_weapon_bones(Actor *a)
{
    Bone *m = &a->bones[96];
    float *roll = a->roll;
    int i;
    float s, c, t;
    Vec4 v;

    for (i = 1; i >= 0; i--, m++) {
        t = *roll++;
        t -= math_floor(t);
        if (t != 0.0f) {
            ld_ext((float (*)[4])m);
            fsca((int)(t * 65536.0f), &s, &c);
            v.x = 0.0f;
            v.y = c;
            v.z = s;
            v.w = 0.0f;
            ftrv((float *)&v, (float *)&v);
            m->y.x = v.x;
            m->y.y = v.y;
            m->y.z = v.z;
            v.x = 0.0f;
            v.y = -s;
            v.z = c;
            v.w = 0.0f;
            ftrv((float *)&v, (float *)&v);
            m->z.x = v.x;
            m->z.y = v.y;
            m->z.z = v.z;
        }
    }
}

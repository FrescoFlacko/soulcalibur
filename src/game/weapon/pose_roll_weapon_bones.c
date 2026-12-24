/* @unit 8c04ce20-8c04cf60 -round=zero -speed */
/* Rolls the last two weapon bones about their own axis. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    Vec4 x, y, z, t;
} Bone;
typedef struct {
    char unk_0000[724];
    float roll[2];
    char unk_02DC[23248];
    Bone *pose_matrices;
} Actor;
extern float math_floor(float x);

#define FIRST_WEAPON_BONE 96

/* Rolls the last two bones about their own axis. */
void pose_roll_weapon_bones(Actor *actor)
{
    Bone *bone = &actor->pose_matrices[FIRST_WEAPON_BONE];
    float *roll = actor->roll;
    int i;
    float sine, cosine, turn;
    Vec4 axis;

    for (i = 1; i >= 0; i--, bone++) {
        turn = *roll++;
        turn -= math_floor(turn);
        if (turn != 0.0f) {
            ld_ext((float(*)[4])bone);
            fsca((int)(turn * SC_ANGLE_UNITS), &sine, &cosine);
            axis.x = 0.0f;
            axis.y = cosine;
            axis.z = sine;
            axis.w = 0.0f;
            ftrv((float *)&axis, (float *)&axis);
            bone->y.x = axis.x;
            bone->y.y = axis.y;
            bone->y.z = axis.z;
            axis.x = 0.0f;
            axis.y = -sine;
            axis.z = cosine;
            axis.w = 0.0f;
            ftrv((float *)&axis, (float *)&axis);
            bone->z.x = axis.x;
            bone->z.y = axis.y;
            bone->z.z = axis.z;
        }
    }
}

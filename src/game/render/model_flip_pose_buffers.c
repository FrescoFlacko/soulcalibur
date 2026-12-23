/* @unit 8c03eca0-8c03ed00 -round=zero -speed */
#include "game/fighter.h"

void model_pose_unused_stub_first(void)
{
}

void model_pose_unused_stub_second(void)
{
}

extern Model g_fighter_models[];

void model_flip_pose_buffers(int id, int side)
{
    Model *m = &g_fighter_models[id];

    side &= 1;
    m->cur = &m->pose[side];
    m->prev = &m->pose[1 - side];
}

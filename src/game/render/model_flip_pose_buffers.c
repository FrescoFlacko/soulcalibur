/* @unit 8c03eca0-8c03ed00 -round=zero -speed */
/* Swaps the current and the previous pose of a model. */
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
    Model *model = &g_fighter_models[id];

    side &= 1;
    model->cur = &model->pose[side];
    model->prev = &model->pose[1 - side];
}

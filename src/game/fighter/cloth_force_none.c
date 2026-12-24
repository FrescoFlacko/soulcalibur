/* @unit 8c049340-8c049350 -round=zero -speed */
/* Cloth force that does nothing, for links that need none. */
int cloth_force_none(float *force)
{
    float z = 0.0f;
    force[0] = z;
    force[1] = z;
    force[2] = z;
    return 1;
}

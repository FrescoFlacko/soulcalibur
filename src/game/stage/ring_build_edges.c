/* @unit 8c04da20-8c04dc00 -round=zero -speed */
/* Works out the edges of the ring from its corner points. */
typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    float x, y, z;
} Vec3;
typedef struct {
    float x, z, y, w;
} Point;
typedef struct {
    float x, z;
    float prev_x, prev_z;
    float turn, angle;
    float height;
    float normal_x, normal_z;
    float heading;
} Edge;
typedef struct {
    char pad_00[0x2C];
    Point *points;
    char pad_30[0xC];
    short count;
} Pvr;
typedef struct {
    float x, y;
} Pair;
typedef struct {
    char pad_00[0x74];
    int unk_74[2];
    Edge *edges;
    int count;
    float start_angle;
    Pair unk_88[2];
} Reach;

extern Pvr g_render_state;
extern Reach g_collision_work;
extern float math_atan2_turns(float, float);
extern void math_vec3_store_normalized(float *, float, float, float);

Edge *ring_build_edges(Edge *edge)
{
    Pvr *pvr = &g_render_state;
    int n = pvr->count;
    Point *p = pvr->points;
    float px, pz, py;
    float x, z;
    float base, a;
    Vec4 v;
    int i;

    g_collision_work.edges = edge;
    g_collision_work.count = n;
    pz = p->z;
    px = p->x;
    g_collision_work.start_angle = -(base = math_atan2_turns(pz, px));
    py = p->y;
    while (p++, n-- > 0) {
        edge->prev_x = px;
        edge->prev_z = pz;
        if (n == 0)
            p = pvr->points;
        x = p->x;
        edge->x = x;
        edge->z = z = p->z;
        a = x;
        a = math_atan2_turns(z, a);
        while (a - base < 0.0f)
            a += 1.0f;
        while (a - base > 1.0f)
            a -= 1.0f;
        edge->turn = a - base;
        edge->angle = a;
        base = a;
        math_vec3_store_normalized((float *)&v, -(z - pz), 0.0f, x - px);
        edge->normal_x = v.x;
        edge->normal_z = v.z;
        edge->height = py;
        py = p->y;
        a = px - x;
        edge->heading = math_atan2_turns(z - pz, a);
        px = x;
        pz = z;
        edge++;
    }
    for (i = 0; i < 2; i++) {
        g_collision_work.unk_74[i] = 0;
        g_collision_work.unk_88[i].x = 0.0f;
        g_collision_work.unk_88[i].y = 0.0f;
    }
    return edge;
}

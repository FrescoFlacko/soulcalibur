/* @unit 8c03dbc0-8c03eca0 @fill NOP:00 -round=zero -speed */
#include "game/fighter.h"

/* Camera work at 8C266C10 (the Pvr of fighter.h, seen from the matrix side) */
typedef struct {
    char pad_000[0x10];
    float zoom;
    char pad_014[0x4];
    float scale_x, scale_y;
    char pad_020[0x34];
    Mtx mtx_54, mtx_94, mtx_D4, mtx_114, mtx_154, mtx_194, mtx_1D4;
    char pad_214[0x20];
    float light_x;
    char pad_238[0xC];
    float light_y;
    char pad_248[0xC];
    float light_z;
} View;

typedef struct {
    char pad_0000[0x1DC];
    Mtx mtx;
    float shadow_light_x, shadow_light_y, shadow_light_z;
    char pad_0228[0x43B4];
} Viewer;

extern View g_render_state;
extern Viewer g_fighter_models[2];
extern float g_atan_table[];
extern void math_vec3_cross(float *out, float *a, float *b);
extern void math_vec3_normalize(float *v);
extern void math_mtx_mul(Mtx *out, Mtx *a, Mtx *b);

#define SINCOS(a, s, c) fsca((int)((a)*65536.0f), s, c)

float math_atan2_turns(float y, float x)
{
    float size_y, size_x, turn;
    int i;
    if (y == 0.0f && x == 0.0f)
        return 0.125f;
    size_x = fabs(x);
    size_y = fabs(y);
    if (size_x > size_y) {
        i = size_y / size_x * 8192.0f;
        turn = g_atan_table[i];
        if (x < 0.0f)
            turn = 0.5f - turn;
    } else {
        i = size_x / size_y * 8192.0f;
        turn = g_atan_table[i];
        if (x < 0.0f)
            turn += 0.25f;
        else
            turn = 0.25f - turn;
    }
    if (y < 0.0f)
        turn = 0.0f - turn;
    return turn;
}

void math_mtx_set_scale(float *matrix, float scale)
{
    matrix[0] = scale;
    matrix[4] = 0.0f;
    matrix[8] = 0.0f;
    matrix[12] = 0.0f;
    matrix[1] = 0.0f;
    matrix[5] = scale;
    matrix[9] = 0.0f;
    matrix[13] = 0.0f;
    matrix[2] = 0.0f;
    matrix[6] = 0.0f;
    matrix[10] = scale;
    matrix[14] = 0.0f;
    matrix[3] = matrix[7] = matrix[11] = 0.0f;
    matrix[15] = 1.0f;
}

void math_mtx_rot_x(float *matrix, float x)
{
    float sine, cosine;
    SINCOS(x, &sine, &cosine);
    matrix[0] = 1.0f;
    matrix[4] = 0.0f;
    matrix[8] = 0.0f;
    matrix[1] = 0.0f;
    matrix[5] = cosine;
    matrix[9] = -sine;
    matrix[2] = 0.0f;
    matrix[6] = sine;
    matrix[10] = cosine;
    matrix[3] = matrix[7] = matrix[11] = 0.0f;
    matrix[15] = 1.0f;
}

void math_mtx_rot_y(float *matrix, float y)
{
    float sine, cosine;
    SINCOS(y, &sine, &cosine);
    matrix[0] = cosine;
    matrix[4] = 0.0f;
    matrix[8] = sine;
    matrix[1] = 0.0f;
    matrix[5] = 1.0f;
    matrix[9] = 0.0f;
    matrix[2] = -sine;
    matrix[6] = 0.0f;
    matrix[10] = cosine;
    matrix[3] = matrix[7] = matrix[11] = 0.0f;
    matrix[15] = 1.0f;
}

void math_mtx_rot_z(float *matrix, float z)
{
    float sine, cosine;
    SINCOS(z, &sine, &cosine);
    matrix[0] = cosine;
    matrix[4] = -sine;
    matrix[8] = 0.0f;
    matrix[1] = sine;
    matrix[5] = cosine;
    matrix[9] = 0.0f;
    matrix[2] = 0.0f;
    matrix[6] = 0.0f;
    matrix[10] = 1.0f;
    matrix[3] = matrix[7] = matrix[11] = 0.0f;
    matrix[15] = 1.0f;
}

void math_mtx_rot_zyx_bams(float *matrix, int x, int y, int z)
{
    float sin_x, cos_x, sin_y, cos_y, sin_z, cos_z;
    float cos_x_cos_z, sin_x_cos_z, cos_x_sin_z, sin_x_sin_z;
    fsca(x, &sin_x, &cos_x);
    fsca(y, &sin_y, &cos_y);
    fsca(z, &sin_z, &cos_z);
    cos_x_cos_z = cos_x * cos_z;
    sin_x_cos_z = sin_x * cos_z;
    cos_x_sin_z = cos_x * sin_z;
    sin_x_sin_z = sin_x * sin_z;
    matrix[0] = cos_z * cos_y;
    matrix[4] = sin_y * sin_x_cos_z - cos_x_sin_z;
    matrix[8] = sin_x_sin_z + sin_y * cos_x_cos_z;
    matrix[1] = sin_z * cos_y;
    matrix[5] = cos_x_cos_z + sin_y * sin_x_sin_z;
    matrix[9] = sin_y * cos_x_sin_z - sin_x_cos_z;
    matrix[2] = -sin_y;
    matrix[6] = cos_y * sin_x;
    matrix[10] = cos_y * cos_x;
    matrix[3] = 0.0f;
    matrix[7] = 0.0f;
    matrix[11] = 0.0f;
    matrix[15] = 1.0f;
}

void math_mtx_rot_zxy_bams(float *matrix, int x, int y, int z)
{
    float sin_x, cos_x, sin_y, cos_y, sin_z, cos_z;
    float cos_y_cos_z, cos_y_sin_z, sin_y_cos_z, sin_y_sin_z;
    fsca(x, &sin_x, &cos_x);
    fsca(y, &sin_y, &cos_y);
    fsca(z, &sin_z, &cos_z);
    cos_y_cos_z = cos_y * cos_z;
    cos_y_sin_z = cos_y * sin_z;
    sin_y_cos_z = sin_y * cos_z;
    sin_y_sin_z = sin_y * sin_z;
    matrix[0] = cos_y_cos_z - sin_x * sin_y_sin_z;
    matrix[4] = -(sin_z * cos_x);
    matrix[8] = -(sin_x * cos_y * sin_z) - sin_y_cos_z;
    matrix[1] = cos_y_sin_z + sin_x * sin_y_cos_z;
    matrix[5] = cos_z * cos_x;
    matrix[9] = sin_x * cos_y * cos_z - sin_y_sin_z;
    matrix[2] = sin_y * cos_x;
    matrix[6] = -sin_x;
    matrix[10] = cos_y * cos_x;
    matrix[3] = matrix[7] = matrix[11] = 0.0f;
    matrix[15] = 1.0f;
}

void math_mtx_rot_zyx(float *matrix, float x, float y, float z)
{
    float sin_x, cos_x, sin_y, cos_y, sin_z, cos_z;
    float cos_x_cos_z, sin_x_cos_z, cos_x_sin_z, sin_x_sin_z;
    SINCOS(x, &sin_x, &cos_x);
    SINCOS(y, &sin_y, &cos_y);
    SINCOS(z, &sin_z, &cos_z);
    cos_x_cos_z = cos_x * cos_z;
    sin_x_cos_z = sin_x * cos_z;
    cos_x_sin_z = cos_x * sin_z;
    sin_x_sin_z = sin_x * sin_z;
    matrix[0] = cos_z * cos_y;
    matrix[4] = sin_y * sin_x_cos_z - cos_x_sin_z;
    matrix[8] = sin_x_sin_z + sin_y * cos_x_cos_z;
    matrix[1] = sin_z * cos_y;
    matrix[5] = cos_x_cos_z + sin_y * sin_x_sin_z;
    matrix[9] = sin_y * cos_x_sin_z - sin_x_cos_z;
    matrix[2] = -sin_y;
    matrix[6] = cos_y * sin_x;
    matrix[10] = cos_y * cos_x;
    matrix[3] = matrix[7] = matrix[11] = 0.0f;
    matrix[15] = 1.0f;
}

void math_mtx_rot_zyx_inverse(float *matrix, float x, float y, float z)
{
    float sin_x, cos_x, sin_y, cos_y, sin_z, cos_z;
    float cos_x_cos_z, sin_x_cos_z, cos_x_sin_z, sin_x_sin_z;
    SINCOS(x, &sin_x, &cos_x);
    SINCOS(y, &sin_y, &cos_y);
    SINCOS(z, &sin_z, &cos_z);
    cos_x_cos_z = cos_x * cos_z;
    sin_x_cos_z = sin_x * cos_z;
    cos_x_sin_z = cos_x * sin_z;
    sin_x_sin_z = sin_x * sin_z;
    matrix[0] = cos_z * cos_y;
    matrix[4] = sin_z * cos_y;
    matrix[8] = -sin_y;
    matrix[1] = sin_y * sin_x_cos_z - cos_x_sin_z;
    matrix[5] = cos_x_cos_z + sin_y * sin_x_sin_z;
    matrix[9] = cos_y * sin_x;
    matrix[2] = sin_x_sin_z + sin_y * cos_x_cos_z;
    matrix[6] = sin_y * cos_x_sin_z - sin_x_cos_z;
    matrix[10] = cos_y * cos_x;
    matrix[3] = matrix[7] = matrix[11] = 0.0f;
    matrix[15] = 1.0f;
}

void math_mtx_rot_zxy(float *matrix, float x, float y, float z)
{
    float sin_x, cos_x, sin_y, cos_y, sin_z, cos_z;
    float cos_y_cos_z, cos_y_sin_z, sin_y_cos_z, sin_y_sin_z;
    SINCOS(x, &sin_x, &cos_x);
    SINCOS(y, &sin_y, &cos_y);
    SINCOS(z, &sin_z, &cos_z);
    cos_y_cos_z = cos_y * cos_z;
    cos_y_sin_z = cos_y * sin_z;
    sin_y_cos_z = sin_y * cos_z;
    sin_y_sin_z = sin_y * sin_z;
    matrix[0] = cos_y_cos_z - sin_x * sin_y_sin_z;
    matrix[4] = -(sin_z * cos_x);
    matrix[8] = -sin_x * cos_y * sin_z - sin_y_cos_z;
    matrix[1] = cos_y_sin_z + sin_x * sin_y_cos_z;
    matrix[5] = cos_z * cos_x;
    matrix[9] = cos_z * sin_x * cos_y - sin_y_sin_z;
    matrix[2] = sin_y * cos_x;
    matrix[6] = -sin_x;
    matrix[10] = cos_y * cos_x;
    matrix[3] = matrix[7] = matrix[11] = 0.0f;
    matrix[15] = 1.0f;
}

void math_mtx_rot_zxy_inverse(float *matrix, float x, float y, float z)
{
    float sin_x, cos_x, sin_y, cos_y, sin_z, cos_z;
    float cos_y_cos_z, cos_y_sin_z, sin_y_cos_z, sin_y_sin_z;
    SINCOS(x, &sin_x, &cos_x);
    SINCOS(y, &sin_y, &cos_y);
    SINCOS(z, &sin_z, &cos_z);
    cos_y_cos_z = cos_z * cos_y;
    cos_y_sin_z = sin_z * cos_y;
    sin_y_cos_z = cos_z * sin_y;
    sin_y_sin_z = sin_z * sin_y;
    matrix[0] = cos_y_cos_z - sin_x * sin_y_sin_z;
    matrix[4] = cos_y_sin_z + sin_x * sin_y_cos_z;
    matrix[8] = sin_y * cos_x;
    matrix[1] = -(sin_z * cos_x);
    matrix[5] = cos_z * cos_x;
    matrix[9] = -sin_x;
    matrix[2] = -(sin_x * cos_y_sin_z) - sin_y_cos_z;
    matrix[6] = sin_x * cos_y_cos_z - sin_y_sin_z;
    matrix[10] = cos_y * cos_x;
    matrix[3] = matrix[7] = matrix[11] = 0.0f;
    matrix[15] = 1.0f;
}

void math_mtx_rot_yzx(float *matrix, float x, float y, float z)
{
    float sin_x, cos_x, sin_y, cos_y, sin_z, cos_z;
    float cos_x_cos_y, sin_x_cos_y, cos_x_sin_y, sin_x_sin_y;
    SINCOS(x, &sin_x, &cos_x);
    SINCOS(y, &sin_y, &cos_y);
    SINCOS(z, &sin_z, &cos_z);
    cos_x_cos_y = cos_y * cos_x;
    cos_x_sin_y = sin_y * cos_x;
    sin_x_cos_y = cos_y * sin_x;
    sin_x_sin_y = sin_y * sin_x;
    matrix[0] = cos_z * cos_y;
    matrix[4] = sin_x_sin_y - sin_z * cos_x_cos_y;
    matrix[8] = cos_x_sin_y + sin_z * sin_x_cos_y;
    matrix[1] = sin_z;
    matrix[5] = cos_z * cos_x;
    matrix[9] = -(cos_z * sin_x);
    matrix[2] = -(cos_z * sin_y);
    matrix[6] = sin_x_cos_y + sin_z * cos_x_sin_y;
    matrix[10] = cos_x_cos_y - sin_z * sin_x_sin_y;
    matrix[3] = matrix[7] = matrix[11] = 0.0f;
    matrix[15] = 1.0f;
}

void math_mtx_rot_yzx_inverse(float *matrix, float x, float y, float z)
{
    float sin_x, cos_x, sin_y, cos_y, sin_z, cos_z;
    float cos_x_cos_y, sin_x_cos_y, cos_x_sin_y, sin_x_sin_y;
    SINCOS(x, &sin_x, &cos_x);
    SINCOS(y, &sin_y, &cos_y);
    SINCOS(z, &sin_z, &cos_z);
    cos_x_cos_y = cos_y * cos_x;
    cos_x_sin_y = cos_x * sin_y;
    sin_x_cos_y = sin_x * cos_y;
    sin_x_sin_y = sin_y * sin_x;
    matrix[0] = cos_z * cos_y;
    matrix[1] = sin_x_sin_y - sin_z * cos_x_cos_y;
    matrix[2] = cos_x_sin_y + sin_z * sin_x_cos_y;
    matrix[4] = sin_z;
    matrix[5] = cos_z * cos_x;
    matrix[6] = -(cos_z * sin_x);
    matrix[8] = -(cos_z * sin_y);
    matrix[9] = sin_x_cos_y + sin_z * cos_x_sin_y;
    matrix[10] = cos_x_cos_y - sin_z * sin_x_sin_y;
    matrix[3] = matrix[7] = matrix[11] = 0.0f;
    matrix[15] = 1.0f;
}

void math_mtx_copy(Mtx *dest, Mtx *source)
{
    dest->right.x = source->right.x;
    dest->up.x = source->up.x;
    dest->front.x = source->front.x;
    dest->x = source->x;
    dest->right.y = source->right.y;
    dest->up.y = source->up.y;
    dest->front.y = source->front.y;
    dest->y = source->y;
    dest->right.z = source->right.z;
    dest->up.z = source->up.z;
    dest->front.z = source->front.z;
    dest->z = source->z;
    dest->w0 = source->w0;
    dest->w1 = source->w1;
    dest->w2 = source->w2;
    dest->w = source->w;
}

void math_mtx_lerp(Mtx *dest, Mtx *from, Mtx *to, float amount)
{
    float rest = 1.0f - amount;
    if (amount < 0.0f) {
        math_mtx_copy(dest, from);
        return;
    } else if (amount > 1.0f) {
        math_mtx_copy(dest, to);
        return;
    }
    dest->x = from->x * rest + to->x * amount;
    dest->y = from->y * rest + to->y * amount;
    dest->z = from->z * rest + to->z * amount;
    dest->right.x = from->right.x * rest + to->right.x * amount;
    dest->right.y = from->right.y * rest + to->right.y * amount;
    dest->right.z = from->right.z * rest + to->right.z * amount;
    dest->up.x = from->up.x * rest + to->up.x * amount;
    dest->up.y = from->up.y * rest + to->up.y * amount;
    dest->up.z = from->up.z * rest + to->up.z * amount;
    math_vec3_normalize(&dest->right.x);
    math_vec3_cross(&dest->front.x, &dest->right.x, &dest->up.x);
    math_vec3_normalize(&dest->front.x);
    math_vec3_cross(&dest->up.x, &dest->front.x, &dest->right.x);
}

void math_mtx_copy_rot(Mtx *dest, Mtx *source)
{
    dest->right.x = source->right.x;
    dest->up.x = source->up.x;
    dest->front.x = source->front.x;
    dest->right.y = source->right.y;
    dest->up.y = source->up.y;
    dest->front.y = source->front.y;
    dest->right.z = source->right.z;
    dest->up.z = source->up.z;
    dest->front.z = source->front.z;
    dest->w0 = source->w0;
    dest->w1 = source->w1;
    dest->w2 = source->w2;
    dest->w = source->w;
}

void math_mtx_lerp_rot(Mtx *dest, Mtx *from, Mtx *to, float amount)
{
    float rest = 1.0f - amount;
    if (amount < 0.0f) {
        math_mtx_copy_rot(dest, from);
        return;
    } else if (amount > 1.0f) {
        math_mtx_copy_rot(dest, to);
        return;
    }
    dest->right.x = from->right.x * rest + to->right.x * amount;
    dest->right.y = from->right.y * rest + to->right.y * amount;
    dest->right.z = from->right.z * rest + to->right.z * amount;
    dest->up.x = from->up.x * rest + to->up.x * amount;
    dest->up.y = from->up.y * rest + to->up.y * amount;
    dest->up.z = from->up.z * rest + to->up.z * amount;
    math_vec3_normalize(&dest->right.x);
    math_vec3_cross(&dest->front.x, &dest->right.x, &dest->up.x);
    math_vec3_normalize(&dest->front.x);
    math_vec3_cross(&dest->up.x, &dest->front.x, &dest->right.x);
}

void math_mtx_lerp_rot_by_front(Mtx *dest, Mtx *from, Mtx *to, float amount)
{
    float rest = 1.0f - amount;
    if (amount < 0.0f) {
        math_mtx_copy_rot(dest, from);
        return;
    } else if (amount > 1.0f) {
        math_mtx_copy_rot(dest, to);
        return;
    }
    dest->front.x = from->front.x * rest + to->front.x * amount;
    dest->front.y = from->front.y * rest + to->front.y * amount;
    dest->front.z = from->front.z * rest + to->front.z * amount;
    dest->up.x = from->up.x * rest + to->up.x * amount;
    dest->up.y = from->up.y * rest + to->up.y * amount;
    dest->up.z = from->up.z * rest + to->up.z * amount;
    math_vec3_normalize(&dest->front.x);
    math_vec3_cross(&dest->right.x, &dest->up.x, &dest->front.x);
    math_vec3_normalize(&dest->right.x);
    math_vec3_cross(&dest->up.x, &dest->front.x, &dest->right.x);
}

void render_set_ground_matrix(Mtx *matrix)
{
    View *view = &g_render_state;

    view->mtx_1D4.right.x = matrix->right.x;
    view->mtx_1D4.up.x = matrix->up.x;
    view->mtx_1D4.front.x = matrix->front.x;
    view->mtx_1D4.right.y = matrix->right.y;
    view->mtx_1D4.up.y = matrix->up.y;
    view->mtx_1D4.front.y = matrix->front.y;
    view->mtx_1D4.right.z = matrix->right.z;
    view->mtx_1D4.up.z = matrix->up.z;
    view->mtx_1D4.front.z = matrix->front.z;
    view->mtx_1D4.w0 = view->mtx_1D4.w1 = view->mtx_1D4.w2 = view->mtx_1D4.w = 0.0f;
    view->mtx_1D4.x = -matrix->x;
    view->mtx_1D4.y = -matrix->y;
    view->mtx_1D4.z = -matrix->z;
    ld_ext((void *)&view->mtx_1D4);
    ftrv(&view->mtx_1D4.x, &g_render_state.mtx_1D4.x);
    view->mtx_1D4.w = 1.0f;
}

/* Makes m the camera and works out every matrix that depends on it: the view with the aspect ratio of the screen,
 * the same with the zoom, and both applied to the world. Then follow the matrices that flatten a model onto the
 * ground along the light, one for the stage and one for each fighter. */
void render_set_camera_matrix(Mtx *camera)
{
    View *view = &g_render_state;
    Vec4 negated, out;
    float light_height, min_height;
    int i;
    Viewer *model;
    Mtx *view_mtx, *zoom_mtx;
    float zoom, scale_x, scale_y;

    view->mtx_114 = *camera;
    zoom = view->zoom;
    scale_x = view->scale_x;
    scale_y = view->scale_y;
    negated.x = -camera->x;
    negated.y = -camera->y;
    negated.z = -camera->z;
    negated.w = 0.0f;
    view_mtx = &view->mtx_194;
    view_mtx->right.x = camera->right.x * scale_x;
    view_mtx->up.x = camera->up.x * scale_x;
    view_mtx->front.x = camera->front.x * scale_x;
    view_mtx->right.y = camera->right.y * scale_y;
    view_mtx->up.y = camera->up.y * scale_y;
    view_mtx->front.y = camera->front.y * scale_y;
    view_mtx->right.z = camera->right.z;
    view_mtx->up.z = camera->up.z;
    view_mtx->front.z = camera->front.z;
    view_mtx->w0 = view_mtx->w1 = view_mtx->w2 = view_mtx->w = 0.0f;
    ld_ext((void *)view_mtx);
    ftrv((float *)&negated, &view_mtx->x);
    zoom_mtx = &view->mtx_54;
    zoom_mtx->right.x = view_mtx->right.x * zoom;
    zoom_mtx->up.x = view_mtx->up.x * zoom;
    zoom_mtx->front.x = view_mtx->front.x * zoom;
    zoom_mtx->right.y = view_mtx->right.y * zoom;
    zoom_mtx->up.y = view_mtx->up.y * zoom;
    zoom_mtx->front.y = view_mtx->front.y * zoom;
    zoom_mtx->right.z = view_mtx->right.z;
    zoom_mtx->up.z = view_mtx->up.z;
    zoom_mtx->front.z = view_mtx->front.z;
    zoom_mtx->w0 = zoom_mtx->w1 = zoom_mtx->w2 = zoom_mtx->w = 0.0f;
    zoom_mtx->x = view_mtx->x * zoom;
    zoom_mtx->y = view_mtx->y * zoom;
    zoom_mtx->z = view_mtx->z;
    math_mtx_mul(&view->mtx_94, &view->mtx_54, &view->mtx_1D4);
    math_mtx_mul(&view->mtx_154, &view->mtx_194, &view->mtx_1D4);
    view_mtx = &view->mtx_D4;
    math_mtx_set_scale((float *)view_mtx, 1.0f);
    min_height = 0.5f;
    light_height = fabs(view->light_y);
    if (min_height > light_height)
        light_height = min_height;
    view_mtx->up.x = view->light_x / light_height;
    view_mtx->y = 0.0f;
    view_mtx->up.y = 0.0f;
    view_mtx->up.z = view->light_z / light_height;
    math_mtx_mul(view_mtx, &view->mtx_54, view_mtx);
    model = g_fighter_models;
    for (i = 0; i < 2; i++, model++) {
        view_mtx = &model->mtx;
        view_mtx->right.x = view_mtx->front.z = view_mtx->w = 1.0f;
        view_mtx->x = view_mtx->y = view_mtx->z = view_mtx->front.x = view_mtx->right.y =
            view_mtx->front.y = view_mtx->right.z = view_mtx->w0 = view_mtx->w1 = view_mtx->w2 =
                0.0f;
        light_height = fabs(model->shadow_light_y);
        if (min_height > light_height)
            light_height = min_height;
        view_mtx->up.x = model->shadow_light_x / light_height;
        view_mtx->up.y = 0.0f;
        view_mtx->up.z = model->shadow_light_z / light_height;
        math_mtx_mul(view_mtx, &view->mtx_54, view_mtx);
    }
}

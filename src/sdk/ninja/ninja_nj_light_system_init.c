/* @unit 8c234ff8-8c23506c @shc 5.1r08 -noextra */
typedef unsigned int Uint32;
typedef struct {
    float spc[4];
    float amb[4];
    float dif[4];
    float exp;
} NJS_LIGHTMAT;

typedef struct {
    Uint32 light[32];
    Uint32 num;
} NJS_LIGHTSYS;

extern Uint32 _nj_light_count_;
extern NJS_LIGHTMAT _nj_light_material_;
extern NJS_LIGHTSYS _nj_light_queue_;

void njLightSystemInit(void)
{
    Uint32 i;

    _nj_light_count_ = 0;
    _nj_light_material_.amb[0] = 1.0f;
    _nj_light_material_.amb[1] = 0.5f;
    _nj_light_material_.amb[2] = 0.5f;
    _nj_light_material_.amb[3] = 0.5f;
    _nj_light_material_.dif[0] = 1.0f;
    _nj_light_material_.dif[1] = 0.5f;
    _nj_light_material_.dif[2] = 0.5f;
    _nj_light_material_.dif[3] = 0.5f;
    _nj_light_material_.spc[0] = 1.0f;
    _nj_light_material_.spc[1] = 0.0f;
    _nj_light_material_.spc[2] = 0.0f;
    _nj_light_material_.spc[3] = 0.0f;
    _nj_light_material_.exp = 6.0f;
    _nj_light_queue_.num = 0;
    for (i = 0; i < 32; i++)
        _nj_light_queue_.light[i] = 0;
}

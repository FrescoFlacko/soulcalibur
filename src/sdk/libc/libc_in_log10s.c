/* @unit 8c1004fc-8c100518 @fill 00 @shc 5.1r08 -noextra -speed */
extern float _in_logs(float x);
extern const float k_logf_log10_e;

float _in_log10s(float x)
{
    return k_logf_log10_e * _in_logs(x);
}

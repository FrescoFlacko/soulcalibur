/* @unit 8c23ab40-8c23aba0 @fill 00:00:0900 @poolalign 32 @shc 5.1r08 -speed */
/* Kamui settings lookup (inifile.c).
   The structure follows the Sonic Adventure decompilation, checked against this ROM. */
extern const char k_kmi_profile_section_hardware[];
extern const char k_kmi_profile_key_texture_16mb[];
typedef int KMINT32;
KMINT32 kmiGetProfileInt(const char *section, const char *key, KMINT32 fallback);
extern int strcmp(const char *s1, const char *s2);

KMINT32 kmiGetProfileInt(const char *section, const char *key, KMINT32 fallback)
{
    KMINT32 value;

    if (strcmp(section, k_kmi_profile_section_hardware) == 0) {

        if (strcmp(key, k_kmi_profile_key_texture_16mb) == 0) {
            value = 0;
        }
    } else {
        value = fallback;
    }

    return value;
}

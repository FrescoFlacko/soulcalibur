/* @unit 8c22a86c-8c22a8a4 @shc 5.1r08 -noextra */
typedef int Sint32;

extern Sint32 k_sd_snd_mem_fill_value;
extern Sint32 sdARM7ResetKeep(), syG2Write();

Sint32 sdSndMemClear(void)
{
    sdARM7ResetKeep();
    syG2Write(&k_sd_snd_mem_fill_value, 0xa0800000, 4, 0x80000, 0, 1);
    return 0;
}

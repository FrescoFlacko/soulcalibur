/* @unit 8c3923e4-8c3923ec */
/* Raises trap 2. snasm_trapa2_entry_ptr holds this function's address. */
#include <machine.h>

void snasm_trapa2_entry(void)
{
    trapa(2);
}

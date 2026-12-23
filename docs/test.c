#include <stdint.h>
#include "doomgeneric.h"

static volatile uint32_t diagnostic_counter;

void test_main(void)
{
    char arg0[] = "freedoom";
    char arg1[] = "-iwad";
    char arg2[] = "freedoom2.wad";

    char *argv[] = {
        arg0,
        arg1,
        arg2
    };

    diagnostic_counter = 0;

    doomgeneric_Create(3, argv);

    for (;;)
    {
        doomgeneric_Tick();
        ++diagnostic_counter;
    }
}

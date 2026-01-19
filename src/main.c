#include "bds_lib.h"
#include "types.h"

extern void initGame();
extern void execGame();
void NitroMain(void) {
    initBDS(g_pack_data_info);
    initGame();

    do {
        execBefore();
        execGame();
        execAfter();
    } while (true);
}

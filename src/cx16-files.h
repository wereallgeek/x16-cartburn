/**
 * @file cx16-files.h
 *
 * @brief COMMANDER X16 CARTRIDGE BURN UTILITY - .BIN FILE SELECTION
 */

#include "cx16-defines.h"
#include "cx16-globals.h"

extern unsigned char dir_count;

void files_read_dir();
unsigned char files_select(unsigned char rom_chip);
void files_get_name(unsigned char index, unsigned char* name);

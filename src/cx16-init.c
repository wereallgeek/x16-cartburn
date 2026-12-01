/**
 * @file cx16-init.c
 *
 * @brief COMMANDER X16 CARTRIDGE BURN UTILITY - INITIALIZATION
 *
 * Derived from the x16-flash update utility (GPL-3.0), see cx16-defines.h for the authors.
 */

#include "cx16-defines.h"
#include "cx16-globals.h"
#include "cx16-status.h"
#include "cx16-utils.h"
#include "cx16-display.h"
#include "cx16-display-text.h"
#include "cx16-rom.h"

#include "cx16-init.h"

#pragma code_seg(CodeOverwrite)

void init() {
    display_frame_init_64(); // ST1 | Reset canvas to 64 columns
    display_frame_draw();
    display_frame_title("We're all geeks - CX16 Cartridge Burn Utility (v0.1.0) "); // ST2 | Ensure correct version
    display_info_title();
    display_action_progress("Introduction, please read carefully the below!");
    display_progress_clear();
    rom_defaults(); // Resident default values for all the chips, ROM0 stays UNKNOWN for ever.
    display_chip_rom();
    for(unsigned char rom_chip=1; rom_chip<8; rom_chip++) {
        display_info_rom(rom_chip, STATUS_NONE, NULL);
    }
}

#pragma code_seg(Code)
#pragma data_seg(Data)

/**
 * @file cx16-status.c
 *
 * @brief COMMANDER X16 CARTRIDGE BURN UTILITY - STATUS ROUTINES
 *
 * Derived from the x16-flash update utility (GPL-3.0), see cx16-defines.h for the authors.
 * Only the cartridge ROM chips 1 .. 7 are tracked. Entry 0 (main CX16 ROM) always stays STATUS_NONE.
 */

#include "cx16-defines.h"
#include "cx16-globals.h"

// Globals
__mem unsigned char status_rom[8] = {0};

/**
 * @brief Check the status of a ROM chip.
 *
 * @param rom_chip The ROM chip number, from 1 to 7.
 * @param status The status to be checked.
 * @return unsigned char true if the status is equal.
 */
unsigned char check_status_rom(unsigned char rom_chip, unsigned char status) {
    return (unsigned char)(status_rom[rom_chip] == status);
}

/**
 * @brief Check the status of all cartridge ROMs.
 *
 * @param status The status to be checked.
 * @return unsigned char true if one chip is equal to the status.
 */
unsigned char check_status_card_roms(unsigned char status) {
    for(unsigned char rom_chip = 1; rom_chip < 8; rom_chip++) {
        if(check_status_rom(rom_chip, status)) {
            return 1;
        }
    }
    return 0;
}

/**
 * @brief Check the status of any of the ROMs (same as check_status_card_roms).
 *
 * @param status The status to be checked.
 * @return unsigned char true if one chip is equal to the status.
 */
unsigned char check_status_roms(unsigned char status) {
    return check_status_card_roms(status);
}

/**
 * @brief Check that the status of all the cartridge ROMs is lower or equal to the status.
 *
 * @param status The status to be checked.
 * @return unsigned char true if all chips are lower or equal to the status.
 */
unsigned char check_status_roms_less(unsigned char status) {
    for(unsigned char rom_chip = 1; rom_chip < 8; rom_chip++) {
        if((unsigned char)(status_rom[rom_chip] > status)) {
            return 0;
        }
    }
    return 1;
}

/**
 * @file cx16-status.h
 *
 * @brief COMMANDER X16 CARTRIDGE BURN UTILITY - STATUS ROUTINES
 */

#include "cx16-defines.h"
#include "cx16-globals.h"

extern unsigned char status_rom[8];

inline unsigned char check_status_rom(unsigned char rom_chip, unsigned char status);
inline unsigned char check_status_card_roms(unsigned char status);
inline unsigned char check_status_roms(unsigned char status);
inline unsigned char check_status_roms_less(unsigned char status);

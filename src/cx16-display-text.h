/**
 * @file cx16-display-text.h
 *
 * @brief COMMANDER X16 CARTRIDGE BURN UTILITY - BRIEFING TEXTS
 *
 * Derived from the x16-flash update utility (GPL-3.0), see cx16-defines.h for the authors.
 */

#pragma data_seg(DataOverwrite)

const char display_intro_briefing_count = 14;
const char* display_into_briefing_text[14] = {
    "Welcome to the CX16 Cartridge Burn Utility! This program",
    "burns the ROM chips of a ROM expansion cartridge (ROM1-ROM7).",
    "",
    "For each ROM chip detected on the cartridge you will be asked",
    "to select a .BIN file from the SDCard. Any file name is fine,",
    "as long as its size fits the chip.",
    "The main CX16 ROM, the VERA and the SMC are NEVER touched.",
    "",
    "  Important: Ensure the J1 (ROM1-6) and J2 (ROM7) write-enable",
    "  jumpers are closed on the ROM expansion cartridge.",
    "",
    "Version numbers inside the files are NOT validated.",
    "Double check that you select the right file for each ROM!",
    "Based on x16-flash by Sven Van de Velde."
};

const char display_intro_colors_count = 16;
const char* display_into_colors_text[16] = {
    "The panels above indicate the burn progress,",
    "using status indicators and colors as specified below:",
    "",
    " -   None       Not detected, no action.",
    " -   Skipped    Detected, but no action, eg. no file selected.",
    " -   Detected   Detected, file selection pending.",
    " -   Checking   Verifying size of the burn file.",
    " -   Reading    Reading the burn file into RAM.",
    " -   Comparing  Comparing the RAM with the ROM.",
    " -   Burn       Ready to burn the ROM chip.",
    " -   Burning    Burning the ROM chip.",
    " -   Burned     Burned the ROM chip successfully.",
    " -   Issue      Problem identified, nothing is burned.",
    " -   Error      Error found during the burn.",
    "",
    "Errors can indicate J1/J2 jumpers are not closed!"
};

#pragma data_seg(Data)

const char display_no_rom_chip_count = 8;
const char* display_no_rom_chip_text[8] = {
    "No ROM chip was detected on a ROM expansion cartridge.",
    "",
    "Please check that:",
    " - the ROM expansion cartridge is plugged in a slot,",
    " - the ROM chips are SST39SF010A, 020A or 040 chips,",
    " - the J1 (ROM1-6) and J2 (ROM7) jumpers are CLOSED.",
    "",
    "Nothing was burned."
};


const char* TEXT_PROGRESS_FLASHING = "Flashing ... (-) equal, (+) flashed, (!) error.";

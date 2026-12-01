/**
 * @file cx16-defines.h
 *
 * @brief COMMANDER X16 CARTRIDGE BURN UTILITY - GLOBAL DEFINES AND CONDITIONAL COMPILE
 *
 * Derived from the x16-flash update utility (GPL-3.0):
 * @author Wavicle from CX16 community (https://gist.github.com/jburks) -- Advice and outline of the ROM update logic.
 * @author MooingLemur from CX16 community (https://github.com/mooinglemur)
 * @author Stefan Jakobsson from CX16 community (https://github.com/stefan-b-jakobsson)
 * @author Sven Van de Velde from CX16 community (https://github.com/FlightControl-User) -- Creation of the original program.
 *
 * This derived program only handles the ROM chips of a ROM expansion cartridge (ROM1 .. ROM7).
 * The main CX16 ROM (ROM0), the VERA and the SMC are never touched.
 */

#define __DEBUG  {asm{.byte $db}};
// #define __DEBUG_FILE

#define __STDIO_FILECOUNT 1

// Some addressing constants.
#define RAM_BASE                ((unsigned int)0x7800)
#define RAM_HIGH                ((unsigned int)0x9800)
#define BRAM_LOW                ((unsigned int)0xA000)
#define BRAM_HIGH               ((unsigned int)0xC000)

// These pre-processor directives allow to disable specific ROM flashing functions (for emulator development purposes).
// Normally they should be all activated.
// For a "dry run" of the user interface in the emulator, comment out __ROM_CHIP_DETECT (simulated chips)
// and __ROM_FLASH (no write to any chip).
#define __INTRO

#define __ROM_CHIP_PROCESS

#define __ROM_FLASH

#define __ROM_CHIP_DETECT

#define __ROM_CHIP_CHECK

#define __ROM_CHIP_FLASH

#define __FLASH_ERROR_DETECT

// To print the graphics on the vera.
#define VERA_CHR_SPACE 0x20
#define VERA_CHR_UL 0x7E
#define VERA_CHR_UR 0x7C
#define VERA_CHR_BL 0x7B
#define VERA_CHR_BR 0x6C
#define VERA_CHR_HL 0x62
#define VERA_CHR_VL 0x61

#define VERA_REV_SPACE 0xA0
#define VERA_REV_UL 0xFE
#define VERA_REV_UR 0xFC
#define VERA_REV_BL 0xFB
#define VERA_REV_BR 0xEC
#define VERA_REV_HL 0xE2
#define VERA_REV_VL 0xE1

// Layout of the chip panel. One cell per cartridge ROM chip (ROM1 .. ROM7, index 0 is not used).
// CHIP_CELL_X holds the frame lines: the cell of ROM chip n is between CHIP_CELL_X[n-1] and CHIP_CELL_X[n].
// CHIP_ROM_X holds the X position of the drawn chip of ROM chip n.
#define CHIP_ROM_Y 3
#define CHIP_ROM_W 3
const unsigned char CHIP_CELL_X[8] = {0, 9, 19, 28, 38, 47, 57, 67};
const unsigned char CHIP_ROM_X[8]  = {0, 2, 12, 21, 31, 40, 50, 60};

const char PROGRESS_X = 2;
const char PROGRESS_Y = 32;
const char PROGRESS_W = 64;
const char PROGRESS_H = 16;

#define INFO_X 4
#define INFO_Y 17
#define INFO_W 64
#define INFO_H 10

#define DISPLAY_BG_COLOR BLUE
#define DISPLAY_FG_COLOR WHITE
#define DISPLAY_FR_COLOR LIGHT_BLUE
#define DISPLAY_CHIP_COLOR BLACK
#define DISPLAY_PIN_COLOR GREY

// The lowest ROM address that this program may ever write to: ROM chip 1 starts at 0x80000.
// Everything below belongs to the main CX16 ROM (ROM0) and is never written.
#define ROM_WRITE_MIN ((unsigned long)0x80000)

// Key codes returned by the KERNAL.
#define KEY_STOP        0x03
#define KEY_RETURN      0x0D
#define KEY_ESC         0x1B
#define KEY_CRSR_DOWN   0x11
#define KEY_CRSR_UP     0x91
// Upper case ASCII values, used after util_fold().
#define KEY_E           0x45
#define KEY_N           0x4E
#define KEY_R           0x52
#define KEY_S           0x53
#define KEY_Y           0x59

// File selection.
#define DIR_MAX_FILES       48      // Maximum amount of .BIN files that can be listed.
#define DIR_NAME_LEN        32      // Size of one file name slot (31 characters + 0).
#define DIR_VISIBLE         12      // Amount of files visible in the selection window.
#define FILE_SKIP           255     // Returned by the selection when the ROM chip is skipped.
#define ROM_FILE_NAME_LEN   32      // Size of the file name kept for each ROM chip.

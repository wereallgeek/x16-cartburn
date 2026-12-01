/**
 * @file cx16-cartburn.c
 *
 * @brief COMMANDER X16 CARTRIDGE BURN UTILITY - MAIN LOGIC FLOW
 *
 * Derived from the x16-flash update utility (GPL-3.0):
 * @author Wavicle from CX16 community (https://gist.github.com/jburks) -- Advice and outline of the ROM update logic.
 * @author MooingLemur from CX16 community (https://github.com/mooinglemur)
 * @author Stefan Jakobsson from CX16 community (https://github.com/stefan-b-jakobsson)
 * @author Sven Van de Velde from CX16 community (https://github.com/FlightControl-User) -- Creation of the original program.
 *
 * This program burns the ROM chips of a ROM expansion cartridge (ROM1 .. ROM7) with .BIN files
 * selected by the user from the SDCard. The main CX16 ROM (ROM0), the VERA and the SMC are never touched.
 * The version of the selected files is not validated.
 *
 * @version 0.1
 */

// Ensures the proper character set is used for the COMMANDER X16.
#pragma encoding(screencode_mixed)

// Uses all parameters to be passed using zero pages (fast).
#pragma var_model(mem)

// Linkage
#pragma link("cx16-cartburn.ld")


#include "cx16-defines.h"
#include "cx16-globals.h"

#pragma var_model(zp)

#include "cx16-init.h"
#include "cx16-status.h"
#include "cx16-utils.h"
#include "cx16-display.h"
#include "cx16-display-text.h"
#include "cx16-rom.h"
#include "cx16-files.h"

#pragma code_seg(CodeOverwrite)
#pragma data_seg(DataOverwrite)

void main_intro() {

    display_progress_text(display_into_briefing_text, display_intro_briefing_count);
    util_wait_space();

    display_progress_text(display_into_colors_text, display_intro_colors_count);
    for(unsigned char intro_status=0; intro_status<11; intro_status++) {
        display_info_led(PROGRESS_X + 3, PROGRESS_Y + 3 + intro_status, status_color[intro_status]);
    }
    util_wait_space();
    display_progress_clear();
}

/**
 * @brief Select and check the file to burn on each detected ROM chip.
 *
 * The directory of the SDCard is read once. For each detected ROM chip (ROM1 .. ROM7) the user selects a .BIN file,
 * or skips the chip. The file is accepted when:
 *  - it can be read and is not empty,
 *  - its size is a multiple of $4000 (16KB),
 *  - it is not larger than the ROM chip.
 * When the file is not accepted, the user can select another file or skip the chip.
 */
void main_rom_check() {

    display_progress_clear();
    display_action_progress("Reading the SDCard directory ...");
    files_read_dir();

    for(unsigned char rom_chip = 1; rom_chip < 8; rom_chip++) {

        // If the ROM chip was detected and is known ...
        if(rom_device_ids[rom_chip] != UNKNOWN) {

            unsigned char chip_done = 0;
            while(!chip_done) {

                unsigned char selected = files_select(rom_chip);

                if(selected == FILE_SKIP) {
                    // RF1 | No file selected | Skip this ROM chip. | Skip
                    display_progress_clear();
                    display_info_rom(rom_chip, STATUS_SKIP, "No file selected");
                    chip_done = 1;
                } else {
                    unsigned char* file = &rom_file_names[rom_chip*ROM_FILE_NAME_LEN];
                    files_get_name(selected, file);

                    char file_text[32];
                    util_name_text(file_text, file, 24);

                    display_progress_clear();
                    sprintf(info_text, "Checking %s ...", file_text);
                    display_action_progress(info_text);
                    display_info_rom(rom_chip, STATUS_CHECKING, file_text);

                    // Read the file, just to check its size.
                    unsigned long rom_bytes_read = rom_read(rom_chip, file, STATUS_CHECKING, rom_chip*32, rom_sizes[rom_chip]);

                    unsigned long chip_size = rom_sizes[rom_chip];
                    unsigned char* issue_text = NULL;
                    unsigned char* issue_info = NULL;
                    if(!rom_bytes_read) {
                        // RF2 | The file can't be read or its size is 0 | Ask the user to select another file. | Issue
                        issue_text = "The file can't be read or is empty.";
                        issue_info = "Can't read file!";
                    } else if(rom_bytes_read > chip_size) {
                        // RF4 | File size over the size of the chip | Ask the user to select another file. | Issue
                        issue_text = "The file is larger than the ROM chip.";
                        issue_info = "File too large!";
                    } else if(rom_bytes_read % 0x4000) {
                        // RF3 | File size not % 0x4000 | Ask the user to select another file. | Issue
                        issue_text = "The file size is not a multiple of 16KB.";
                        issue_info = "File size error!";
                    }

                    if(issue_text) {
                        display_info_rom(rom_chip, STATUS_ISSUE, issue_info);
                        display_progress_clear();
                        display_progress_line(0, "There is an issue with the selected file:");
                        display_progress_line(2, issue_text);
                        display_progress_line(4, "You can select another file, or skip this ROM.");
                        util_wait_space();
                    } else {
                        // RF5 | File all ok | Display the file name and set ROM to Burn | Burn
                        file_sizes[rom_chip] = rom_bytes_read;
                        display_info_rom(rom_chip, STATUS_FLASH, file_text);
                        chip_done = 1;
                    }
                }
            }
        }
    }
    display_progress_clear();
}

#pragma code_seg(Code)
#pragma data_seg(Data)

void main_rom_detect() {

    // Block all interrupts to prevent a changed ROM bank to make an interrupt go wrong.
    SEI();
    bank_set_brom(0);

    // Detecting the ROM chips of the cartridge. ROM0 (the main CX16 ROM) is not detected, nor touched.
    rom_detect();
    display_chip_rom();

    for(unsigned char rom_chip = 1; rom_chip < 8; rom_chip++) {
        if(rom_device_ids[rom_chip] != UNKNOWN) {
            // RD1 | Known ROM chip device ID | Set to Detected. | None
            display_info_rom(rom_chip, STATUS_DETECTED, NULL);
        }
        // RD2 | Unknown ROM chip device ID | Don't do anything and leave the status to None. | None
    }

    bank_set_brom(4);
    CLI();
}

void main_rom_flash() {
    // Burn the ROM chips.
    // We loop first all the ROM chips and read the file contents.
    // Then we verify the file contents and burn the ROM only for the differences.
    // If the file contents are the same as the ROM contents, then no burning is required.
    // The ROM chips are burned from ROM7 down to ROM1. ROM0 is never burned.
    for(unsigned char rom_chip = 7; rom_chip > 0; rom_chip--) {

        if(check_status_rom(rom_chip, STATUS_FLASH)) {

            bank_set_brom(0);

            display_progress_clear();

            unsigned char rom_bank = rom_chip * 32;
            unsigned char* file = &rom_file_names[rom_chip*ROM_FILE_NAME_LEN];
            char file_text[32];
            util_name_text(file_text, file, 24);
            sprintf(info_text, "Reading %s ... (.) data ( ) empty", file_text);
            display_action_progress(info_text);

            unsigned long rom_bytes_read = rom_read(rom_chip, file, STATUS_READING, rom_bank, rom_sizes[rom_chip]);

            // If the ROM file was correctly read, verify the file ...
            if(rom_bytes_read) {

                // Now we compare the RAM with the actual ROM contents.
                display_action_progress("Comparing ... (.) data, (=) same, (*) different.");
                display_info_rom(rom_chip, STATUS_COMPARING, "");

                // Verify the ROM...
                unsigned long rom_differences = rom_verify(
                    rom_chip, rom_bank, file_sizes[rom_chip]);

                if (!rom_differences) {
                    // RFL1 | ROM and file equal | Display that there are no differences between the ROM and the file. | Skip
                    display_info_rom(rom_chip, STATUS_SKIP, "No update required");
                } else {
                    // If there are differences, the ROM needs to be burned.
                    sprintf(info_text, "%05x differences!", rom_differences);
                    display_info_rom(rom_chip, STATUS_FLASH, info_text);

                    unsigned long rom_flash_errors = rom_flash(
                        rom_chip, rom_bank, file_sizes[rom_chip]);
                    if(rom_flash_errors) {
                        // RFL2 | Burn ROM resulting in errors
                        sprintf(info_text, "%u flash errors!", rom_flash_errors);
                        display_info_rom(rom_chip, STATUS_ERROR, info_text);
                    } else {
                        // RFL3 | Burn ROM and all ok
                        display_info_rom(rom_chip, STATUS_FLASHED, NULL);
                    }
                }
            } else {
                display_info_rom(rom_chip, STATUS_ERROR, "Can't read file!");
            }
        }
    }
}

void main_debriefing() {

    // Interrupts back on and BASIC ROM selected, to be able to read the keyboard.
    // Never leave a cartridge ROM bank selected while the interrupts are enabled!
    bank_set_brom(4);
    CLI();

    display_progress_clear();

    if(rom_detected_count() == 0) {
        // DE0 | No ROM chip detected on a cartridge
        vera_display_set_border_color(YELLOW);
        display_action_progress("No ROM chip detected! Nothing was burned.");
        display_progress_text(display_no_rom_chip_text, display_no_rom_chip_count);
    } else if(check_status_roms_less(STATUS_SKIP)) {
        // DE1 | All ROM chips skipped
        vera_display_set_border_color(BLACK);
        display_action_progress("No cartridge ROM has been burned!");
        display_progress_line(0, "Nothing was burned.");
    } else if(check_status_roms(STATUS_ERROR)) {
        // DE2 | There is an error with one of the ROM chips
        vera_display_set_border_color(RED);
        display_action_progress("Burn failure! A cartridge ROM may be corrupt!");
        display_progress_line(0, "There was an error burning a ROM chip.");
        display_progress_line(1, "Check the J1/J2 jumpers, then burn the cartridge again.");
    } else if(check_status_roms(STATUS_ISSUE)) {
        // DE3 | There is an Issue with one of the ROM chips
        vera_display_set_border_color(YELLOW);
        display_action_progress("Burn issues, nothing has been burned!");
        display_progress_line(0, "There was an issue with one of the ROM chips.");
    } else {
        // DE4 | All ok
        vera_display_set_border_color(GREEN);
        display_action_progress("Your cartridge burn is a success!");
        textcolor(GREEN);
        display_progress_line(0, "It is done!");
        textcolor(DISPLAY_FG_COLOR);
        display_progress_line(1, "The ROM chips of your cartridge have been burned.");
    }

    display_progress_line(5, "What do you want to do now?");
    display_progress_line(7, "  [R]  Reboot now");
    display_progress_line(8, "  [E]  Exit to BASIC");

    while(true) {
        unsigned char ch = util_fold(util_wait_key("Press [R] to reboot or [E] to exit to BASIC ...", NULL));
        if(ch == KEY_R) {
            system_reset();
        }
        if(ch == KEY_E) {
            util_exit_to_basic();
            return;
        }
    }
}

void main() {

    init();

#ifdef __INTRO
    main_intro();
#endif

#ifdef __ROM_CHIP_PROCESS
    main_rom_detect();
#endif

    if(rom_detected_count() > 0) {

#ifdef __ROM_CHIP_CHECK
        main_rom_check();
#endif

        // No flash at all when there is an issue or an error with one of the chips.
        if(!check_status_roms(STATUS_ISSUE) && !check_status_roms(STATUS_ERROR)) {

            // If at least one ROM chip is ready to burn, ask for the confirmation.
            if(check_status_card_roms(STATUS_FLASH)) {
                display_action_progress("Chipsets have been detected and burn files validated!");
                unsigned char burn = util_wait_yn("Continue with burn of highlighted chipsets? [Y/N]");
                if(!burn) {
                    // We cancel all burns, the ROM chips are skipped.
                    for(unsigned char rom_chip = 1; rom_chip < 8; rom_chip++) {
                        if(rom_device_ids[rom_chip] != UNKNOWN) {
                            display_info_rom(rom_chip, STATUS_SKIP, "Cancelled");
                        }
                    }
                    display_action_text("You have selected to cancel the burn ... ");
                }
            }

#ifdef __ROM_CHIP_PROCESS
#ifdef __ROM_CHIP_FLASH
            // Point of no return for the interrupts!
            SEI();

            main_rom_flash();

            display_progress_clear();
#endif
#endif
        }
    }

    main_debriefing();

    return;
}

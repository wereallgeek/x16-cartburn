/**
 * @file cx16-files.c
 *
 * @brief COMMANDER X16 CARTRIDGE BURN UTILITY - .BIN FILE SELECTION
 *
 * Lists the .BIN files of the current directory of the SDCard and lets the user select one for a ROM chip.
 * The directory is read with the KERNAL, like OPEN 2,8,0,"$" in BASIC, and parsed.
 * File names are kept exactly as returned by the DOS (PETSCII) and are given back as is to fopen.
 *
 * This code is only used before any ROM file is loaded in RAM, so it lives in the overwrite segments.
 */

#include "cx16-defines.h"
#include "cx16-globals.h"
#include "cx16-utils.h"
#include "cx16-display.h"
#include "cx16-rom.h"
#include "cx16-files.h"

#pragma code_seg(CodeOverwrite)
#pragma data_seg(DataOverwrite)

#define DIR_MAX_LINES 700

char dir_names[DIR_MAX_FILES*DIR_NAME_LEN];
unsigned int dir_blocks[DIR_MAX_FILES];
unsigned char dir_count = 0;

const char DIR_CMD[2] = {0x24, 0}; // The name "$" is the directory.

// Thin wrappers around the KERNAL. The ROM bank must be 0 (KERNAL) when they are called.

void dir_k_setnam() {
    asm {
        lda #1
        ldx #<DIR_CMD
        ldy #>DIR_CMD
        jsr $ffbd
    }
}

void dir_k_setlfs() {
    asm {
        lda #2
        ldx #8
        ldy #0
        jsr $ffba
    }
}

// Returns 1 if the open failed.
unsigned char dir_k_open() {
    unsigned char error = 0;
    asm {
        jsr $ffc0
        lda #0
        rol
        sta error
    }
    return error;
}

void dir_k_chkin() {
    asm {
        ldx #2
        jsr $ffc6
    }
}

unsigned char dir_k_chrin() {
    unsigned char c = 0;
    asm {
        jsr $ffcf
        sta c
    }
    return c;
}

unsigned char dir_k_readst() {
    unsigned char st = 0;
    asm {
        jsr $ffb7
        sta st
    }
    return st;
}

void dir_k_clrchn() {
    asm {
        jsr $ffcc
    }
}

void dir_k_close() {
    asm {
        lda #2
        jsr $ffc3
    }
}

/**
 * @brief Read the directory of the SDCard and keep the .BIN files (not the sub directories).
 */
void files_read_dir() {

    dir_count = 0;
    bank_set_brom(0);

    dir_k_setnam();
    dir_k_setlfs();
    if(dir_k_open()) {
        dir_k_clrchn();
        dir_k_close();
        return;
    }
    dir_k_chkin();

    // The first 2 bytes are the load address.
    dir_k_chrin();
    dir_k_chrin();

    char name[DIR_NAME_LEN];
    unsigned int line = 0;
    unsigned char stop = 0;

    while(!stop && line < DIR_MAX_LINES) {

        // Each line starts with a link and with the amount of blocks. A zero link ends the directory.
        unsigned char link_lo = dir_k_chrin();
        unsigned char link_hi = dir_k_chrin();
        if((link_lo == 0 && link_hi == 0) || dir_k_readst()) {
            break;
        }
        unsigned char blocks_lo = dir_k_chrin();
        unsigned char blocks_hi = dir_k_chrin();

        // Then the text of the line: the name is between quotes, then the type (PRG, SEQ, DIR, ...).
        unsigned char state = 0;
        unsigned char name_len = 0;
        unsigned char name_ok = 1;
        unsigned char t0 = 0;
        unsigned char t1 = 0;
        unsigned char t2 = 0;
        unsigned char guard = 0;
        while(guard < 200) {
            unsigned char c = dir_k_chrin();
            if(c == 0) {
                break;
            }
            if(dir_k_readst()) {
                stop = 1;
                break;
            }
            if(state == 0) {
                if(c == 0x22) {
                    state = 1;
                }
            } else if(state == 1) {
                if(c == 0x22) {
                    state = 2;
                } else {
                    if(name_len < DIR_NAME_LEN-1) {
                        name[name_len] = c;
                        name_len++;
                    } else {
                        name_ok = 0; // Name too long to be kept.
                    }
                }
            } else {
                if(c != 0x20 && c != 0x3C) {
                    t0 = t1;
                    t1 = t2;
                    t2 = c;
                }
            }
            guard++;
        }

        // The first line is the disk header, it is not a file.
        if(line > 0 && state == 2 && name_ok && name_len >= 5 && dir_count < DIR_MAX_FILES) {
            unsigned char is_bin = 0;
            if(name[name_len-4] == 0x2E && util_fold(name[name_len-3]) == 0x42 && util_fold(name[name_len-2]) == 0x49 && util_fold(name[name_len-1]) == 0x4E) {
                is_bin = 1;
            }
            unsigned char is_dir = 0;
            if(util_fold(t0) == 0x44 && util_fold(t1) == 0x49 && util_fold(t2) == 0x52) {
                is_dir = 1;
            }
            if(is_bin && !is_dir) {
                unsigned int base = (unsigned int)dir_count * DIR_NAME_LEN;
                for(unsigned char i = 0; i < name_len; i++) {
                    dir_names[base+i] = name[i];
                }
                dir_names[base+name_len] = 0;
                dir_blocks[dir_count] = ((unsigned int)blocks_hi << 8) | blocks_lo;
                dir_count++;
            }
        }
        line++;
    }

    dir_k_clrchn();
    dir_k_close();
}

/**
 * @brief Copy the raw (DOS) name of a listed file.
 *
 * @param index The index in the list.
 * @param name The destination, DIR_NAME_LEN bytes.
 */
void files_get_name(unsigned char index, unsigned char* name) {
    unsigned int base = (unsigned int)index * DIR_NAME_LEN;
    unsigned char i = 0;
    while(i < DIR_NAME_LEN-1 && dir_names[base+i] != 0) {
        name[i] = dir_names[base+i];
        i++;
    }
    name[i] = 0;
}

/**
 * @brief Approximate size in KB of a file, calculated from the blocks of 254 bytes listed by the DOS.
 */
unsigned int files_size_kb(unsigned int blocks) {
    unsigned long b = blocks;
    b = (b << 8) - (b << 1); // blocks * 254
    return (unsigned int)(b >> 10);
}

/**
 * @brief Draw the selection window in the progress area.
 */
void files_draw(unsigned char rom_chip, unsigned char top, unsigned char cursor) {

    char line[72];
    char name_text[32];
    char size_text[10];

    display_progress_clear();

    sprintf(line, "Select the .BIN file to burn on ROM%u (%sKB chip):", rom_chip, rom_size_strings[rom_chip]);
    display_progress_line(0, line);

    if(dir_count == 0) {
        display_progress_line(2, "No .BIN files were found on the SDCard in the");
        display_progress_line(3, "current folder!");
        display_progress_line(15, "[S] Skip this ROM");
        return;
    }

    for(unsigned char i = 0; i < DIR_VISIBLE; i++) {
        unsigned char f = top + i;
        if(f >= dir_count) {
            break;
        }
        unsigned int base = (unsigned int)f * DIR_NAME_LEN;
        util_name_text(name_text, &dir_names[base], 28);
        sprintf(size_text, "%uK", files_size_kb(dir_blocks[f]));
        if(f == cursor) {
            textcolor(YELLOW);
            sprintf(line, "> %-28s %-6s", name_text, size_text);
        } else {
            textcolor(DISPLAY_FG_COLOR);
            sprintf(line, "  %-28s %-6s", name_text, size_text);
        }
        display_progress_line(2+i, line);
    }
    textcolor(DISPLAY_FG_COLOR);

    sprintf(line, "File %u of %u", cursor+1, dir_count);
    display_progress_line(14, line);
    display_progress_line(15, "[UP/DOWN] Move  [RETURN] Select  [S] Skip this ROM");
}

/**
 * @brief Let the user select the file to burn on a ROM chip.
 *
 * @param rom_chip The ROM chip, 1 to 7.
 * @return unsigned char The index of the selected file, or FILE_SKIP if the ROM chip must be skipped.
 */
unsigned char files_select(unsigned char rom_chip) {

    unsigned char cursor = 0;
    unsigned char top = 0;

    while(true) {

        files_draw(rom_chip, top, cursor);

        unsigned char moved = 0;
        while(!moved) {

            unsigned char key = util_wait_key("Select the file for this ROM chip ...", NULL);

            if(key == KEY_CRSR_DOWN) {
                if(cursor + 1 < dir_count) {
                    cursor++;
                    if(cursor >= top + DIR_VISIBLE) {
                        top = cursor - DIR_VISIBLE + 1;
                    }
                    moved = 1;
                }
            } else if(key == KEY_CRSR_UP) {
                if(cursor > 0) {
                    cursor--;
                    if(cursor < top) {
                        top = cursor;
                    }
                    moved = 1;
                }
            } else if(key == KEY_RETURN) {
                if(dir_count > 0) {
                    return cursor;
                }
            } else if(util_fold(key) == KEY_S || key == KEY_ESC || key == KEY_STOP) {
                return FILE_SKIP;
            }
        }
    }
    return FILE_SKIP;
}

#pragma code_seg(Code)
#pragma data_seg(Data)

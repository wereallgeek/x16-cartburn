/**
 * @file cx16-utils.c
 *
 * @brief COMMANDER X16 CARTRIDGE BURN UTILITY - UTILITY ROUTINES
 *
 * Derived from the x16-flash update utility (GPL-3.0), see cx16-defines.h for the authors.
 */

#include "cx16-defines.h"
#include "cx16-globals.h"

#include "cx16-display.h"

/**
 * @brief Reset the CX16 (like a power on reset, without the SMC).
 */
void system_reset() {

    bank_set_bram(0);
    bank_set_brom(0);

    *((char*)0x9F25) = 0x80;

#ifndef __INTELLISENSE__
    asm {
        jmp ($FFFC)
    }
#endif

    while(1);
}

/**
 * @brief Set the screen mode with the KERNAL SCREEN_MODE routine ($FF5F), without depending on the KickC headers.
 *
 * @param mode The screen mode, 0 is the default 80 columns mode.
 */
void util_screen_set_mode(unsigned char mode) {
#ifndef __INTELLISENSE__
    asm {
        lda mode
        clc
        jsr $ff5f
    }
#endif
}

/**
 * @brief Select a character set with the KERNAL SCREEN_SET_CHARSET routine ($FF62).
 *
 * @param charset 1 = ISO, 2 = PETSCII upper case/graphics, 3 = PETSCII lower case/upper case.
 */
void util_screen_set_charset(unsigned char charset) {
#ifndef __INTELLISENSE__
    asm {
        lda charset
        ldx #0
        ldy #0
        jsr $ff62
    }
#endif
}

/**
 * @brief Give the screen back to BASIC, so that the program can return to the READY prompt.
 * Restores the borders, the 80 columns screen mode, the default character set and clears the screen.
 */
void util_exit_to_basic() {

    bank_set_bram(0);
    bank_set_brom(4);
    CLI();

    vera_display_set_border_color(BLACK);
    vera_display_set_hstart(0);
    vera_display_set_hstop(160);
    vera_display_set_vstart(0);
    vera_display_set_vstop(240);
    util_screen_set_mode(0);
    util_screen_set_charset(2);

    // Clear the screen and home the cursor using the KERNAL, so that READY. appears at the top.
#ifndef __INTELLISENSE__
    asm {
        lda #147
        jsr $ffd2
    }
#endif
}

/**
 * @brief Wait for a key.
 *
 * @param info_text The text displayed while waiting.
 * @param filter The list of accepted keys. If NULL, any key is accepted.
 * @return unsigned char The key code.
 */
unsigned char util_wait_key(unsigned char* info_text, unsigned char* filter) {

    display_action_text(info_text);

    unsigned char ch = 0;

    unsigned char bram = bank_get_bram();
    unsigned char brom = bank_get_brom();
    bank_set_bram(0);
    bank_set_brom(4);
    CLI();

    while (true) {
        ch = kbhit();
        // if there is a filter, check the filter, otherwise return ch.
        if (filter) {
            // Check if ch is part of the filter.
            unsigned char found = 0;
            if(ch) {
                for(unsigned char i = 0; filter[i] != 0; i++) {
                    if(filter[i] == ch) {
                        found = 1;
                    }
                }
            }
            if(found) {
                break;
            }
        } else {
            if(ch)
                break;
        }
    }

    bank_set_bram(bram);
    bank_set_brom(brom);

    display_action_text("");

    return ch;
}

void util_wait_space() {
    util_wait_key("Press [SPACE] to continue ...", " ");
    display_action_text("");
}

/**
 * @brief Fold a key or a file name character to its upper case ASCII value.
 * Handles the PETSCII shifted letters (0xC1-0xDA) and the ASCII lower case letters.
 */
unsigned char util_fold(unsigned char c) {
    if(c >= 0xC1 && c <= 0xDA) {
        return c - 0x80;
    }
    if(c >= 0x61 && c <= 0x7A) {
        return c - 0x20;
    }
    return c;
}

/**
 * @brief Wait until the user presses Y or N.
 *
 * @param info_text The question.
 * @return unsigned char 1 for Y, 0 for N.
 */
unsigned char util_wait_yn(unsigned char* info_text) {
    while(true) {
        unsigned char ch = util_fold(util_wait_key(info_text, NULL));
        if(ch == KEY_Y) {
            return 1;
        }
        if(ch == KEY_N) {
            return 0;
        }
    }
    return 0;
}

/**
 * @brief Convert a file name as returned by the DOS (PETSCII) into screen codes,
 * so that it can be displayed with the lower case character set.
 *
 * @param dst The destination, receives at most max characters and a terminating 0.
 * @param src The file name, terminated by 0.
 * @param max The maximum amount of characters to convert.
 */
void util_name_text(unsigned char* dst, unsigned char* src, unsigned char max) {
    unsigned char i = 0;
    while(i < max && src[i] != 0) {
        unsigned char c = src[i];
        if(c >= 0x41 && c <= 0x5A) {
            c = c - 0x40;       // Unshifted PETSCII letters are lower case screen codes 1-26.
        } else if(c >= 0xC1 && c <= 0xDA) {
            c = c - 0x80;       // Shifted PETSCII letters are upper case screen codes 0x41-0x5A.
        } else if(c >= 0x61 && c <= 0x7A) {
            c = c - 0x60;       // Plain ASCII lower case, just in case.
        } else if(c == 0x40) {
            c = 0x00;           // @
        } else if(c >= 0x5B && c <= 0x5F) {
            c = c - 0x40;
        } else if(c == 0xA4) {
            c = 0x64;           // Underscore.
        } else if(c < 0x20 || c > 0x3F) {
            c = 0x3F;           // Anything else is displayed as ?
        }
        dst[i] = c;
        i++;
    }
    dst[i] = 0;
}

/**
 * @brief Wait a moment.
 */
void wait_moment(unsigned char w) {
    for(unsigned char j=0; j<w; j++)
        for(unsigned int i=65535; i>0; i--);
}

// File access through the KERNAL directly, without the stdio library of KickC.
__mem unsigned char io_len;
__mem unsigned char* io_name;
__mem unsigned char io_ok;
__mem unsigned char io_byte;
__mem unsigned char io_st;

/**
 * @brief Open a file on device 8 for reading, logical file 2.
 *
 * @param name The file name as returned by the DOS (PETSCII), terminated by 0.
 * @return unsigned char 1 if the file is opened, 0 otherwise.
 */
unsigned char util_file_open(unsigned char* name) {
    unsigned char n = 0;
    while(name[n] != 0) {
        n++;
    }
    io_len = n;
    io_name = name;
    io_ok = 0;
#ifndef __INTELLISENSE__
    asm {
        lda io_len
        ldx io_name
        ldy io_name+1
        jsr $ffbd
        lda #2
        ldx #8
        ldy #2
        jsr $ffba
        jsr $ffc0
        bcs !fail+
        ldx #2
        jsr $ffc6
        bcs !fail+
        lda #1
        sta io_ok
    !fail:
    }
#endif
    return io_ok;
}

/**
 * @brief Read one byte from the open file. The status is left in io_st (0x40 = end of file).
 */
void util_file_getc() {
#ifndef __INTELLISENSE__
    asm {
        jsr $ffcf
        sta io_byte
        jsr $ffb7
        sta io_st
    }
#endif
}

__mem unsigned int io_got;
__mem unsigned char io_nosup;
__mem unsigned char* io_dst;

/**
 * @brief Read one block from the open file with the KERNAL MACPTR call (fast).
 * io_nosup is set to 1 when MACPTR is not supported. The amount read is left in io_got.
 */
void util_file_block(unsigned char* dst, unsigned char count) {
    io_len = count;
    io_dst = dst;
    io_got = 0;
    io_nosup = 0;
#ifndef __INTELLISENSE__
    asm {
        lda io_len
        ldx io_dst
        ldy io_dst+1
        clc
        jsr $ff44
        stx io_got
        sty io_got+1
        bcc !ok+
        lda #1
        sta io_nosup
    !ok:
    }
#endif
}

/**
 * @brief Read up to max bytes from the open file into memory, by blocks.
 *
 * @return unsigned int The amount of bytes read, 0 at end of file.
 */
unsigned int util_file_read(unsigned char* dst, unsigned int max) {
    unsigned int count = 0;
    while(count < max) {
        unsigned int chunk = max - count;
        if(chunk > 128) {
            chunk = 128;
        }
        util_file_block(dst, (unsigned char)chunk);
        if(io_nosup) {
            break;
        }
        if(io_got == 0) {
            return count;
        }
        dst += io_got;
        count += io_got;
    }
    // Fallback when MACPTR is not available: slow byte by byte reading.
    while(count < max && io_nosup) {
        util_file_getc();
        if((io_st & 0xBF) != 0) {
            break;
        }
        *dst = io_byte;
        dst++;
        count++;
        if(io_st != 0) {
            break;
        }
    }
    return count;
}

void util_file_close() {
#ifndef __INTELLISENSE__
    asm {
        lda #2
        jsr $ffc3
        jsr $ffcc
    }
#endif
}

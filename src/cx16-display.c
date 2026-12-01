/**
 * @file cx16-display.c
 *
 * @brief COMMANDER X16 CARTRIDGE BURN UTILITY - DISPLAY FUNCTIONS
 *
 * Derived from the x16-flash update utility (GPL-3.0), see cx16-defines.h for the authors.
 */

#include "cx16-defines.h"
#include "cx16-globals.h"
#include "cx16-utils.h"
#include "cx16-display-text.h"
#include "cx16-rom.h"
#include "cx16-status.h"

#pragma code_seg(CodeOverwrite)
#pragma data_seg(DataOverwrite)

/**
 * @brief Read the character code displayed at a position of the text screen (layer 1), directly from the VERA.
 * Replaces cpeekcxy, which does not exist in all KickC versions.
 *
 * @param x The column.
 * @param y The row.
 * @return unsigned char The screen code at that position.
 */
unsigned char display_peek(unsigned char x, unsigned char y) {
    unsigned char config = *((unsigned char*)0x9F34);   // VERA L1_CONFIG: bits 5-4 are the map width.
    unsigned char mapbase = *((unsigned char*)0x9F35);  // VERA L1_MAPBASE: bits 7-0 are address bits 16-9.

    // Bytes per map row: 2 bytes per tile, so 64 bytes for 32 tiles, doubled for each width step.
    unsigned int rowskip = 64;
    for(unsigned char w = (config >> 4) & 3; w > 0; w--) {
        rowskip = rowskip + rowskip;
    }
    // The offset of the character in the map, using additions only. It always fits in 16 bits.
    unsigned int offset = (unsigned int)x + (unsigned int)x;
    for(unsigned char r = y; r > 0; r--) {
        offset = offset + rowskip;
    }
    // The address of the map is mapbase << 9: bits 15-8 are (mapbase << 1), bit 16 is (mapbase >> 7).
    unsigned int base16 = MAKEWORD((unsigned char)(mapbase << 1), 0);
    unsigned int sum16 = base16 + offset;
    unsigned char high = mapbase >> 7;
    if(sum16 < base16) {
        high++; // Carry to bit 16.
    }
    *((unsigned char*)0x9F25) &= 0xFE;                  // Use data port 0.
    *((unsigned char*)0x9F20) = (unsigned char)sum16;
    *((unsigned char*)0x9F21) = BYTE1(sum16);
    *((unsigned char*)0x9F22) = high & 1;               // No auto increment.
    return *((unsigned char*)0x9F23);
}

/**
 * @brief Return the connection mask of the frame character at a position.
 *
 * @param x The column.
 * @param y The row.
 * @return unsigned char The mask.
 */
unsigned char display_frame_maskxy(unsigned char x, unsigned char y) {
    unsigned char c = display_peek(x, y);
    switch(c) {
        case 0x70: // DR corner.
            return 0b0110;
        case 0x6E: // DL corner.
            return 0b0011;
        case 0x6D: // UR corner.
            return 0b1100;
        case 0x7D: // UL corner.
            return 0b1001;
        case 0x40: // HL line.
            return 0b0101;
        case 0x5D: // VL line.
            return 0b1010;
        case 0x6B: // VR junction.
            return 0b1110;
        case 0x73: // VL junction.
            return 0b1011;
        case 0x72: // HD junction.
            return 0b0111;
        case 0x71: // HU junction.
            return 0b1101;
        case 0x5B: // HV junction.
            return 0b1111;
        default:
            return 0b0000;
    }
}

/**
 * @brief 
 * 
 * @param mask 
 * @return unsigned char 
 */
unsigned char display_frame_char(unsigned char mask) {
    switch(mask) {
        case 0b0110:
            return 0x70; // DR corner.
        case 0b0011:
            return 0x6E; // DL corner.
        case 0b1100:
            return 0x6D; // UR corner.
        case 0b1001:
            return 0x7D; // UL corner.
        case 0b0101:
            return 0x40; // HL line.
        case 0b1010:
            return 0x5D; // VL line.
        case 0b1110:
            return 0x6B; // VR junction.
        case 0b1011:
            return 0x73; // VL junction.
        case 0b0111:
            return 0x72; // HD junction.
        case 0b1101:
            return 0x71; // HU junction.
        case 0b1111:
            return 0x5B; // HV junction.
        default:
            return 0x20; // Space.
    }
}

/**
 * @brief Draw a rectangle or a line given the coordinates.
 * Draw a line horizontal from a given xy position and a given length.  
 * The line should calculate the matching characters to draw and glue them.  
 * So it first needs to peek the characters at the given position.  
 * And then calculate the resulting characters to draw.
 * 
 * @param x0 Left up X position, counting from 0.
 * @param y0 Left up Y position, counting from 0,
 * @param x1 Right down X position, counting from 0.
 * @param y1 Right down Y position, counting from 0.
 */
void display_frame(unsigned char x0, unsigned char y0, unsigned char x1, unsigned char y1) {
    unsigned char w = x1 - x0;
    unsigned char h = y1 - y0;
    unsigned char x = x0, y = y0;
    unsigned char mask = display_frame_maskxy(x, y);
    mask |= 0b0110; // Add a corner.
    unsigned char c = display_frame_char(mask);
    cputcxy(x, y, c);
    if(w>=2) {
        x++;
        while(x < x1) {
            mask = display_frame_maskxy(x, y);
            mask |= 0b0101; // Add a full line.
            c = display_frame_char(mask);
            cputcxy(x, y, c);
            x++;
        }
    }
    mask = display_frame_maskxy(x, y);
    mask |= 0b0011; // Add a corner.
    c = display_frame_char(mask);
    cputcxy(x, y, c);

    if(h>=2) {
        y++;
        while(y < y1) {
            mask = display_frame_maskxy(x0, y);
            mask |= 0b1010; // Add a full line.
            c = display_frame_char(mask);
            cputcxy(x0, y, c);
            mask = display_frame_maskxy(x1, y);
            mask |= 0b1010; // Add a full line.
            c = display_frame_char(mask);
            cputcxy(x1, y, c);
            y++;
        }
        x = x0;
        mask = display_frame_maskxy(x, y);
        mask |= 0b1100; // Add a corner.
        c = display_frame_char(mask);
        cputcxy(x, y, c);
        if(w>=2) {
            x++;
            while(x < x1) {
                mask = display_frame_maskxy(x, y);
                mask |= 0b0101; // Add a full line.
                c = display_frame_char(mask);
                cputcxy(x, y, c);
                x++;
            }
        }
        mask = display_frame_maskxy(x, y);
        mask |= 0b1001; // Add a corner.
        c = display_frame_char(mask);
        cputcxy(x, y, c);
    }
}

/**
 * @brief Create the cartridge burn frame for X = 64, Y = 40 positions.
 * The chip panel has one cell for each cartridge ROM chip (ROM1 .. ROM7).
 */
void display_frame_draw() {
    textcolor(DISPLAY_FR_COLOR);
    bgcolor(DISPLAY_BG_COLOR);

    clrscr();
    display_frame(0, 0, 67, 14);
    display_frame(0, 0, 67, 2);
    display_frame(0, 2, 67, 14);

    // Chipset areas
    for(unsigned char r = 1; r < 8; r++) {
        display_frame(CHIP_CELL_X[r-1], 2, CHIP_CELL_X[r], 14);
    }

    // Progress area
    display_frame(0, 14, 67, PROGRESS_Y-5);
    display_frame(0, PROGRESS_Y-5, 67, PROGRESS_Y-2);
    display_frame(0, PROGRESS_Y-2, 67, 49);

    textcolor(DISPLAY_FG_COLOR);
}
/**
 * @brief Initialize the display and size the borders for 64 characters horizontally.
 */
void display_frame_init_64() {
    vera_display_set_border_color(BLUE);
    util_screen_set_mode(0);  // Default 80 columns mode.
    screenlayer1(); // Reset the screen layer values for conio.
    util_screen_set_charset(3);  // Lower case characters.
    vera_display_set_hstart(11);  // Set border.
    vera_display_set_hstop(147);  // Set border.
    vera_display_set_vstart(19);  // Set border.
    vera_display_set_vstop(219);  // Set border.
    vera_sprites_hide();  // Hide sprites.
    vera_layer0_hide();  // Layer 0 deactivated.
    vera_layer1_show();  // Layer 1 is the current text canvas.
    textcolor(DISPLAY_FG_COLOR);  // Text color.
    bgcolor(DISPLAY_BG_COLOR);  // With a background.
    // cx16-conio.c won't compile scrolling code for this program with the underlying define, resulting in less code overhead!
    #define __CONIO_NOSCROLL
    clrscr(); 
}

/**
 * @brief Print the frame title.
 * 
 * @param title_text The title.
 */
void display_frame_title(unsigned char* title_text) {
    gotoxy(2, 1);
    printf("%-65s", title_text);
}

#pragma code_seg(Code)
#pragma data_seg(Data)

/**
 * @brief Print one line of a chip figure.
 * 
 * @param x Start X
 * @param y Start Y
 * @param w Width
 * @param c Fore color
 */
void display_chip_line(char x, char y, char w, char c) {

    gotoxy(x, y);

    textcolor(DISPLAY_PIN_COLOR);
    bgcolor(DISPLAY_BG_COLOR);
    cputc(VERA_CHR_UR);

    textcolor(DISPLAY_FG_COLOR);
    bgcolor(DISPLAY_CHIP_COLOR);
    for(char i=0; i<w; i++) {
        cputc(VERA_CHR_SPACE);
    }

    textcolor(DISPLAY_PIN_COLOR);
    bgcolor(DISPLAY_BG_COLOR);
    cputc(VERA_CHR_UL);

    textcolor(DISPLAY_FG_COLOR);
    bgcolor(DISPLAY_CHIP_COLOR);
    cputcxy(x+2, y, c);

    textcolor(DISPLAY_FG_COLOR);
    bgcolor(DISPLAY_BG_COLOR);
}

/**
 * @brief Print last line of a chip figure.
 * 
 * @param x Start X
 * @param y Start Y
 * @param w Width
 */
void display_chip_end(char x, char y, char w) {

    gotoxy(x, y);

    textcolor(DISPLAY_PIN_COLOR);
    bgcolor(DISPLAY_BG_COLOR);
    cputc(VERA_CHR_UR);

    textcolor(DISPLAY_BG_COLOR);
    bgcolor(DISPLAY_CHIP_COLOR);
    for(char i=0; i<w; i++) {
        cputc(VERA_CHR_HL);
    }

    textcolor(DISPLAY_PIN_COLOR);
    bgcolor(DISPLAY_BG_COLOR);
    cputc(VERA_CHR_UL);

    textcolor(DISPLAY_FG_COLOR);
    bgcolor(DISPLAY_BG_COLOR);
}

/**
 * @brief Print the colored led of a chip figure.
 * 
 * @param x Start X
 * @param y Start Y
 * @param w width
 * @param tc Fore color
 * @param bc Back color
 */
void display_chip_led(char x, char y, char w, char tc) {

    textcolor(tc);

    do {
        cputcxy(x, y, 0x6F);
        cputcxy(x, y+1, 0x77);
        x++;
    } while(--w);

    textcolor(DISPLAY_FG_COLOR);
}

/**
 * @brief Print the colored led of an info line in the info frame.
 * 
 * @param x Start X
 * @param y Start Y
 * @param tc Fore color
 * @param bc Back color
 */
void display_info_led(char x, char y, char tc) {
    textcolor(tc);
    cputcxy(x, y, VERA_CHR_UR);
    textcolor(DISPLAY_FG_COLOR);
}

/**
 * @brief Print a full chip.
 * 
 * @param x Start X
 * @param y Start Y
 * @param w Width
 * @param text Vertical text to be displayed in the chip, starting from the top.
 */
void display_print_chip(unsigned char x, unsigned char y, unsigned char w, unsigned char* text) {
    display_chip_line(x, y++, w, *text++);
    display_chip_line(x, y++, w, *text++);
    display_chip_line(x, y++, w, *text++);
    display_chip_line(x, y++, w, *text++);
    display_chip_line(x, y++, w, *text++);
    display_chip_line(x, y++, w, *text++);
    display_chip_line(x, y++, w, *text++);
    display_chip_line(x, y++, w, *text++);
    display_chip_end(x, y++, w);
}


/**
 * @brief Print ROM led above the ROM chip.
 *
 * @param chip ROM chip number on the cartridge, 1 to 7.
 * @param c Led color
 */
void display_rom_led(unsigned char chip, unsigned char c) {
    display_chip_led(CHIP_ROM_X[chip]+1, CHIP_ROM_Y, CHIP_ROM_W, c);
    display_info_led(INFO_X-2, INFO_Y+chip-1, c);
}

/**
 * @brief Print all cartridge ROM chips (ROM1 .. ROM7). The main CX16 ROM is not shown.
 *
 */
void display_chip_rom() {

    char rom[16];
    for (unsigned char r = 1; r < 8; r++) {
        // Build the vertical chip text "ROMn 512" without the string library.
        rom[0] = 'R'; rom[1] = 'O'; rom[2] = 'M'; rom[3] = r+'0'; rom[4] = ' ';
        unsigned char* size_string = rom_size_strings[r];
        unsigned char k = 0;
        while(size_string[k] != 0 && k < 8) {
            rom[5+k] = size_string[k];
            k++;
        }
        rom[5+k] = 0;
        display_rom_led(r, DISPLAY_PIN_COLOR);
        display_print_chip(CHIP_ROM_X[r], CHIP_ROM_Y+2, CHIP_ROM_W, rom);
    }
}

/**
 * @brief Clean the progress area for the flashing.
 */
void display_progress_clear() {
    textcolor(DISPLAY_FG_COLOR);
    bgcolor(DISPLAY_BG_COLOR);

    unsigned char h = PROGRESS_Y + PROGRESS_H;
    unsigned char y = PROGRESS_Y;
    unsigned char w = PROGRESS_W;
    while (y < h) {
        unsigned char x = PROGRESS_X;
        for(unsigned char i = 0; i < w; i++) {
            cputcxy(x, y, ' ');
            x++;
        }
        y++;
    }
}

/**
 * @brief Print one line of text in the progress frame at a line position.
 *
 * @param line The start line, counting from 0.
 * @param text The text to be displayed.
 */
void display_progress_line(unsigned char line, unsigned char* text) {
    cputsxy(PROGRESS_X, PROGRESS_Y+line, text);
}

/**
 * @brief Print a block of text within the progress frame with a count of lines.
 *
 * @param text A pointer to an array of strings to be displayed (char**).
 * @param lines The amount of lines to be displayed, starting from the top of the progress frame.
 */
void display_progress_text(unsigned char** text, unsigned char lines) {
    display_progress_clear();
    for(unsigned char l=0; l<lines; l++) {
        display_progress_line(l, text[l]);
    }
}


/**
 * @brief Print the progress at the action frame, which is the first line.
 *
 * @param info_text The progress text to be displayed.
 */
void display_action_progress(unsigned char* info_text) {
    unsigned char x = wherex();
    unsigned char y = wherey();
    gotoxy(2, PROGRESS_Y-4);
    printf("%-65s", info_text);
    gotoxy(x, y);
}


/**
 * @brief Print an info line at the action frame, which is the second line.
 *
 * @param info_text The info text to be displayed.
 */
void display_action_text(unsigned char* info_text) {
    unsigned char x = wherex();
    unsigned char y = wherey();
    gotoxy(2, PROGRESS_Y-3);
    printf("%-65s", info_text);
    gotoxy(x, y);
}


/**
 * @brief Display the title in the info pane.
 *
 */
void display_info_title() {
    cputsxy(INFO_X-2, INFO_Y-2, "# Chip Status    Type   Capacity      Update Info");
    cputsxy(INFO_X-2, INFO_Y-1, "- ---- --------- ------ ------------- --------------------------");
}


/**
 * @brief Display the ROM status of a specific cartridge rom chip.
 *
 * @param rom_chip The ROM chip, 1 to 7. Chip 0 (main CX16 ROM) is never displayed.
 * @param info_status The status.
 * @param info_text The status text.
 */
void display_info_rom(unsigned char rom_chip, unsigned char info_status, unsigned char* info_text) {
    if(rom_chip == 0) {
        return;
    }
    unsigned char x = wherex(); unsigned char y = wherey();
    char capacity[13];
    capacity[0] = 0;
    if(rom_device_ids[rom_chip] != UNKNOWN) {
        sprintf(capacity, "%sKB", rom_size_strings[rom_chip]);
    }
    status_rom[rom_chip] = info_status;
    display_rom_led(rom_chip, status_color[info_status]);
    gotoxy(INFO_X, INFO_Y+rom_chip-1);
    printf("ROM%u %-9s %-6s %-13s ", rom_chip, status_text[info_status], rom_device_names[rom_chip], capacity);
    if(info_text) {
        gotoxy(INFO_X+64-28, INFO_Y+rom_chip-1);
        printf("%-25s", info_text);
    }
    gotoxy(x,y);
}

void display_action_text_reading(unsigned char* action, unsigned char* file, unsigned long bytes, unsigned long size, bram_bank_t bram_bank, bram_ptr_t bram_ptr) {
    sprintf(info_text, "%s %s:%05x/%05x -> RAM:%02x:%04p ...", action, file, bytes, size, bram_bank, bram_ptr);
    display_action_text(info_text);
}

void display_action_text_flashing(unsigned long bytes, unsigned char* chip, bram_bank_t bram_bank, bram_ptr_t bram_ptr, unsigned long address ) {
    sprintf(info_text, "Flashing %u bytes from RAM:%02x:%04p -> %s:%05x ... ", bytes, bram_bank, bram_ptr, chip, address);
    display_action_text(info_text);
}

void display_action_text_flashed(unsigned long bytes, unsigned char* chip) {
    sprintf(info_text, "Flashed %u bytes from RAM -> %s ... ", bytes, chip);
    display_action_text(info_text);
}

unsigned char* get_info_text_flashing(unsigned long flash_bytes) {
    sprintf(info_text, "%u bytes flashed", flash_bytes);
    return info_text;
}

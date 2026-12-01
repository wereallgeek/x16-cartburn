/**
 * @file cx16-utils.h
 *
 * @brief COMMANDER X16 CARTRIDGE BURN UTILITY - UTILITY ROUTINES
 */

#include "cx16-defines.h"
#include "cx16-globals.h"

void system_reset();
void util_exit_to_basic();
void util_screen_set_mode(unsigned char mode);
void util_screen_set_charset(unsigned char charset);
unsigned char util_wait_key(unsigned char* info_text, unsigned char* filter);
void util_wait_space();
unsigned char util_fold(unsigned char c);
unsigned char util_wait_yn(unsigned char* info_text);
void util_name_text(unsigned char* dst, unsigned char* src, unsigned char max);
void wait_moment(unsigned char w);
unsigned char util_file_open(unsigned char* name);
void util_file_getc();
unsigned int util_file_read(unsigned char* dst, unsigned int max);
void util_file_close();
void util_file_block(unsigned char* dst, unsigned char count);

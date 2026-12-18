#ifndef MP3_READER_H
#define MP3_READER_H

#include <stdio.h>
#include <stdint.h>

FILE *open_mp3_file(const char *filename);

int read_id3_header(FILE *fp, unsigned char *header);

uint32_t calculate_tag_size(unsigned char *header);

void extract_metadata(unsigned char *frame_header,
                      unsigned char *frame_data,
                      uint32_t frame_size);

void read_frames(FILE *fp, uint32_t tag_size);

void read_id3v1(FILE *fp);

const char *get_genre_name(unsigned char genre_id);

void trim_spaces(char *str);

void print_utf8(unsigned int codepoint);

void print_utf16(unsigned char *data, unsigned int length,
                 unsigned char encoding);

void print_text_data(unsigned char *data, uint32_t frame_size);

#endif


#ifndef MP3_READER_H
#define MP3_READER_H

#include <stdio.h>
#include <stdint.h>

/* File handling */
FILE *open_mp3_file(const char *filename);

/* ID3 header handling */
int read_id3_header(FILE *fp, unsigned char *header);
int calculate_tag_size(unsigned char *header, uint32_t *tag_size);

/* Metadata reading */
void read_frames(FILE *fp, uint32_t tag_size, unsigned char version);
void extract_metadata(unsigned char *frame_header,
                      unsigned char *frame_data,
                      uint32_t frame_size);
void read_id3v1(FILE *fp);

/* Text and encoding handling */
const char *get_genre_name(unsigned char genre_id);
void trim_spaces(char *str);
void print_utf8(unsigned int codepoint);
void print_utf16(unsigned char *data,
                 unsigned int length,
                 unsigned char encoding);
void print_text_data(unsigned char *data,
                     uint32_t frame_size);

/* Tag editing */
int edit_tag(const char *filename,
             const char *option,
             const char *value);

/* Album artwork extraction */
int extract_album_art(const char *filename);

/* Tag deletion */
int delete_selected_tag(const char *filename,
                        const char *frame_id);
int delete_all_tags(const char *filename);

#endif

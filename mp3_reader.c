
#include "mp3_reader.h"
#include <string.h>
#include <stdlib.h>

void print_text_data(unsigned char *data, uint32_t frame_size);
/* Function 1: Open MP3 file */

FILE *open_mp3_file(const char *filename)
{
    FILE *fp;

    fp = fopen(filename, "rb");

    if (fp == NULL)
    {
        printf("ERROR: Unable to open file\n");
        return NULL;
    }

    return fp;
}

/* Function 2: Read ID3 header */

int read_id3_header(FILE *fp, unsigned char *header)
{
    if (fread(header, 1, 10, fp) != 10)
    {
        printf("Unable to read MP3 header\n");
        return 0;
    }

    if (memcmp(header, "ID3", 3) != 0)
    {
        printf("No ID3v2 tag found\n");
        return 0;
    }

    if (header[3] != 3 || header[4] != 0)
    {
        printf("This program currently supports ID3v2.3.0 only\n");
        return 0;
    }

    if (header[5] & 0x1F)
    {
        printf("Invalid ID3v2.3 header flags\n");
        return 0;
    }

    if (header[5] & 0x40)
{
    printf("ID3v2.3 extended header is not supported\n");
    return 0;
}
if (header[5] & 0x80)
{
    printf("ID3v2.3 unsynchronisation is not supported\n");
    return 0;
}

    return 1;
}

/* Function 3: Calculate ID3 tag size */

uint32_t calculate_tag_size(unsigned char *header)
{
    uint32_t tag_size;

    tag_size = ((uint32_t)(header[6] & 0x7F) << 21) |
               ((uint32_t)(header[7] & 0x7F) << 14) |
               ((uint32_t)(header[8] & 0x7F) << 7) |
               (uint32_t)(header[9] & 0x7F);

    return tag_size;
}

void extract_metadata(unsigned char *frame_header,
                      unsigned char *frame_data,
                      uint32_t frame_size)
{
    if (memcmp(frame_header, "TIT2", 4) == 0)
    {
        printf("Song Title: ");
        print_text_data(frame_data, frame_size);
        printf("\n");
    }
    else if (memcmp(frame_header, "TPE1", 4) == 0)
    {
        printf("Artist: ");
        print_text_data(frame_data, frame_size);
        printf("\n");
    }
    else if (memcmp(frame_header, "TALB", 4) == 0)
    {
        printf("Album: ");
        print_text_data(frame_data, frame_size);
        printf("\n");
    }
    else if (memcmp(frame_header, "TYER", 4) == 0)
    {
        printf("Year: ");
        print_text_data(frame_data, frame_size);
        printf("\n");
    }
    else if (memcmp(frame_header, "TCON", 4) == 0)
    {
        printf("Genre: ");
        print_text_data(frame_data, frame_size);
        printf("\n");
    }
    else if (memcmp(frame_header, "TRCK", 4) == 0)
    {
        printf("Track Number: ");
        print_text_data(frame_data, frame_size);
        printf("\n");
    }
}

void read_frames(FILE *fp, uint32_t tag_size)
{
    unsigned char frame_header[10];
    unsigned char *frame_data;

    uint32_t frame_size;
    uint32_t remaining = tag_size;

    while (remaining >= 10)
    {
        size_t bytes_read = fread(frame_header, 1, 10, fp);
        
        if (bytes_read != 10)
        {
            if (ferror(fp))
                printf("File reading error while reading frame header\n");
            else if (feof(fp))
                printf("Unexpected end of file while reading frame header\n");
            else
                printf("Incomplete frame header\n");
            break;
        }

        remaining -= 10;

        if (frame_header[0] == 0)
            break;

        printf("\nFrame ID: %.4s\n", frame_header);

        frame_size = ((uint32_t)frame_header[4] << 24) |
                     ((uint32_t)frame_header[5] << 16) |
                     ((uint32_t)frame_header[6] << 8) |
                     (uint32_t)frame_header[7];

        printf("Frame Size: %u bytes\n", frame_size);

        if (frame_size == 0)
{
    printf("Invalid frame size: Zero-sized frame\n");
    break;
}

if (frame_size > remaining)
{
    printf("Invalid frame size: Exceeds remaining tag size\n");
    break;
}


        if (memcmp(frame_header, "APIC", 4) == 0)
{
    printf("Skipping album artwork\n");

    if (fseek(fp, frame_size, SEEK_CUR) != 0)
    {
        printf("Unable to skip frame\n");
        break;
    }

    remaining -= frame_size;
    continue;
}

        frame_data = malloc(frame_size + 1);

        if (frame_data == NULL)
        {
            printf("Memory allocation failed\n");
            break;
        }

        size_t data_read = fread(frame_data, 1, frame_size, fp);

if (data_read != frame_size)
{
    if (ferror(fp))
        printf("File reading error while reading frame data\n");
    else if (feof(fp))
        printf("Unexpected end of file while reading frame data\n");
    else
        printf("Incomplete frame data\n");

    free(frame_data);
    break;
}
        frame_data[frame_size] = '\0';

        remaining -= frame_size;

        if (frame_size >= 1)
            extract_metadata(frame_header, frame_data, frame_size);

        free(frame_data);
    }
}
void print_utf8(unsigned int codepoint)
{
    if (codepoint <= 0x7F)
    {
        putchar(codepoint);
    }
    else if (codepoint <= 0x7FF)
    {
        putchar(0xC0 | (codepoint >> 6));
        putchar(0x80 | (codepoint & 0x3F));
    }
    else if (codepoint <= 0xFFFF)
    {
        putchar(0xE0 | (codepoint >> 12));
        putchar(0x80 | ((codepoint >> 6) & 0x3F));
        putchar(0x80 | (codepoint & 0x3F));
    }
    else if (codepoint <= 0x10FFFF)
    {
        putchar(0xF0 | (codepoint >> 18));
        putchar(0x80 | ((codepoint >> 12) & 0x3F));
        putchar(0x80 | ((codepoint >> 6) & 0x3F));
        putchar(0x80 | (codepoint & 0x3F));
    }
}

void print_utf16(unsigned char *data, unsigned int length,
                 unsigned char encoding)
{
    unsigned int i = 0;
    unsigned int codepoint;
    unsigned int high, low;
    int little_endian = 0;

    if (encoding == 1)
    {
        if (length < 2)
            return;

        if (data[0] == 0xFF && data[1] == 0xFE)
            little_endian = 1;
        else if (data[0] != 0xFE || data[1] != 0xFF)
            return;

        i = 2;
    }

    while (i + 1 < length)
    {
        if (little_endian)
            codepoint = data[i] | ((unsigned int)data[i + 1] << 8);
        else
            codepoint = ((unsigned int)data[i] << 8) | data[i + 1];

        i += 2;

        if (codepoint == 0)
            break;

        if (codepoint >= 0xD800 && codepoint <= 0xDBFF)
        {
            if (i + 1 >= length)
                break;

            if (little_endian)
                low = data[i] | ((unsigned int)data[i + 1] << 8);
            else
                low = ((unsigned int)data[i] << 8) | data[i + 1];

            if (low < 0xDC00 || low > 0xDFFF)
                continue;

            i += 2;

            high = codepoint;
            codepoint = 0x10000 +
                        ((high - 0xD800) << 10) +
                        (low - 0xDC00);
        }
        else if (codepoint >= 0xDC00 && codepoint <= 0xDFFF)
        {
            continue;
        }

        print_utf8(codepoint);
    }
}
void print_text_data(unsigned char *data, uint32_t frame_size)
{
    unsigned char encoding;

    if (frame_size < 1)
        return;

    encoding = data[0];

    if (encoding == 0 || encoding == 3)
    {
        fwrite(data + 1, 1, frame_size - 1, stdout);
    }
    else if (encoding == 1 || encoding == 2)
    {
        print_utf16(data + 1, frame_size - 1, encoding);
    }
    else
    {
        printf("Unsupported text encoding");
    }
}

void trim_spaces(char *str)
{
    int i = strlen(str) - 1;

    while (i >= 0 && str[i] == ' ')
    {
        str[i] = '\0';
        i--;
    }
}

void read_id3v1(FILE *fp)
{
    unsigned char tag[128];
    char title[31];
    char artist[31];
    char album[31];
    char year[5];
    char comment[31];

    long file_size;

    /* Find file size */

    if (fseek(fp, 0, SEEK_END) != 0)
    {
        printf("Unable to seek file\n");
        return;
    }

    file_size = ftell(fp);

if (file_size == -1L)
{
    printf("Unable to determine file size\n");
    return;
}

if (file_size < 128)
{
    printf("\nNo ID3v1 tag found\n");
    return;
}


    /* Move to last 128 bytes */

    if (fseek(fp, -128, SEEK_END) != 0)
    {
        printf("Unable to locate ID3v1 tag\n");
        return;
    }

    /* Read ID3v1 tag */

    if (fread(tag, 1, 128, fp) != 128)
    {
        printf("Unable to read ID3v1 tag\n");
        return;
    }

    /* Check TAG signature */

    if (memcmp(tag, "TAG", 3) != 0)
    {
        printf("\nNo ID3v1 tag found\n");
        return;
    }

    /* Extract fields */

    memcpy(title, tag + 3, 30);
    title[30] = '\0';

    memcpy(artist, tag + 33, 30);
    artist[30] = '\0';

    memcpy(album, tag + 63, 30);
    album[30] = '\0';

    memcpy(year, tag + 93, 4);
    year[4] = '\0';

    memcpy(comment, tag + 97, 30);
    comment[30] = '\0';

    trim_spaces(title);
    trim_spaces(artist);
    trim_spaces(album);
    trim_spaces(comment);

    printf("\n----- ID3v1 METADATA -----\n");

    printf("Title: %.30s\n", title);
    printf("Artist: %.30s\n", artist);
    printf("Album: %.30s\n", album);
    printf("Year: %.4s\n", year);

    /* Check ID3v1.1 track number */

    if (tag[125] == 0 && tag[126] != 0)
    {
        comment[28] = '\0';
        printf("Comment: %.28s\n", comment);
        printf("Track Number: %u\n", tag[126]);
    }
    else
    {
        printf("Comment: %.30s\n", comment);
    }

    printf("Genre: %s\n", get_genre_name(tag[127]));
}

const char *get_genre_name(unsigned char genre_id)
{
    static const char *genres[] =
    {
        "Blues", "Classic Rock", "Country", "Dance",
        "Disco", "Funk", "Grunge", "Hip-Hop",
        "Jazz", "Metal", "New Age", "Oldies",
        "Other", "Pop", "R&B", "Rap",
        "Reggae", "Rock", "Techno", "Industrial"
    };

    if (genre_id < sizeof(genres) / sizeof(genres[0]))
    {
        return genres[genre_id];
    }

    return "Unknown";
}


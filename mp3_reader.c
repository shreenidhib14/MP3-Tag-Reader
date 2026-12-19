#include "mp3_reader.h"

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>

/* -------------------------------------------------------
   Constants
   ------------------------------------------------------- */

#define ID3_HEADER_SIZE 10
#define MAX_FRAME_ID 5

/* -------------------------------------------------------
   Helper functions
   ------------------------------------------------------- */

static uint32_t decode_synchsafe(const unsigned char *p)
{
    return ((uint32_t)(p[0] & 0x7F) << 21) |
           ((uint32_t)(p[1] & 0x7F) << 14) |
           ((uint32_t)(p[2] & 0x7F) << 7) |
           (uint32_t)(p[3] & 0x7F);
}

static void encode_synchsafe(unsigned char *p, uint32_t value)
{
    p[0] = (unsigned char)((value >> 21) & 0x7F);
    p[1] = (unsigned char)((value >> 14) & 0x7F);
    p[2] = (unsigned char)((value >> 7) & 0x7F);
    p[3] = (unsigned char)(value & 0x7F);
}

static uint32_t decode_be32(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24) |
           ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) |
           (uint32_t)p[3];
}

static void encode_be32(unsigned char *p, uint32_t value)
{
    p[0] = (unsigned char)(value >> 24);
    p[1] = (unsigned char)(value >> 16);
    p[2] = (unsigned char)(value >> 8);
    p[3] = (unsigned char)value;
}

static int valid_synchsafe(const unsigned char *p)
{
    return !(p[0] & 0x80) &&
           !(p[1] & 0x80) &&
           !(p[2] & 0x80) &&
           !(p[3] & 0x80);
}

static int is_valid_frame_id(const unsigned char *id, int length)
{
    int i;

    for (i = 0; i < length; i++)
    {
        if (!isalnum((unsigned char)id[i]))
            return 0;
    }

    return 1;
}



/* -------------------------------------------------------
   File handling
   ------------------------------------------------------- */

FILE *open_mp3_file(const char *filename)
{
    FILE *fp = fopen(filename, "rb");

    if (fp == NULL)
    {
        printf("Unable to open file: %s\n", filename);
        perror("Error");
    }

    return fp;
}

/* -------------------------------------------------------
   ID3 header handling
   ------------------------------------------------------- */

int read_id3_header(FILE *fp, unsigned char *header)
{
    if (fseek(fp, 0, SEEK_SET) != 0)
    {
        printf("Unable to seek to file start\n");
        return 0;
    }

    if (fread(header, 1, ID3_HEADER_SIZE, fp) != ID3_HEADER_SIZE)
    {
        printf("No valid ID3v2 header found\n");
        return 0;
    }

    if (memcmp(header, "ID3", 3) != 0)
    {
        printf("No ID3v2 tag found\n");
        return 0;
    }

    if (header[3] < 2 || header[3] > 4 || header[4] != 0)
    {
        printf("Unsupported ID3 version\n");
        return 0;
    }

    if (!valid_synchsafe(header + 6))
    {
        printf("Invalid synchsafe tag size\n");
        return 0;
    }

    if (header[3] == 2 && (header[5] & 0x3F))
    {
        printf("Invalid ID3v2.2 header flags\n");
        return 0;
    }

    if (header[3] == 3 && (header[5] & 0x1F))
    {
        printf("Invalid ID3v2.3 header flags\n");
        return 0;
    }

    if (header[3] == 4 && (header[5] & 0x0F))
    {
        printf("Invalid ID3v2.4 header flags\n");
        return 0;
    }

    if (header[3] == 2 && (header[5] & 0x40))
    {
        printf("Compressed ID3v2.2 tags are not supported\n");
        return 0;
    }

    return 1;
}

int calculate_tag_size(unsigned char *header, uint32_t *tag_size)
{
    if (!valid_synchsafe(header + 6))
    {
        printf("Invalid synchsafe tag size\n");
        return 0;
    }

    *tag_size = decode_synchsafe(header + 6);
    return 1;
}

/* -------------------------------------------------------
   UTF-8 output
   ------------------------------------------------------- */

void print_utf8(unsigned int codepoint)
{
    if (codepoint <= 0x7F)
    {
        putchar((int)codepoint);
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

void print_utf16(unsigned char *data,
                 unsigned int length,
                 unsigned char encoding)
{
    unsigned int i = 0;
    int little_endian = 0;

    if (encoding == 1 && length >= 2)
    {
        if (data[0] == 0xFF && data[1] == 0xFE)
            little_endian = 1;
        else if (data[0] == 0xFE && data[1] == 0xFF)
            little_endian = 0;
        else
        {
            printf("[Invalid UTF-16 BOM]");
            return;
        }

        i = 2;
    }

    while (i + 1 < length)
    {
        unsigned int first;
        unsigned int second;
        unsigned int codepoint;

        if (little_endian)
            first = data[i] | ((unsigned int)data[i + 1] << 8);
        else
            first = ((unsigned int)data[i] << 8) | data[i + 1];

        i += 2;

        if (first == 0)
            break;

        if (first >= 0xD800 && first <= 0xDBFF)
        {
            if (i + 1 >= length)
            {
                print_utf8(0xFFFD);
                break;
            }

            if (little_endian)
                second = data[i] | ((unsigned int)data[i + 1] << 8);
            else
                second = ((unsigned int)data[i] << 8) | data[i + 1];

            if (second < 0xDC00 || second > 0xDFFF)
            {
                print_utf8(0xFFFD);
                continue;
            }

            i += 2;

            codepoint = 0x10000 +
                        (((first - 0xD800) << 10) |
                         (second - 0xDC00));

            print_utf8(codepoint);
        }
        else if (first >= 0xDC00 && first <= 0xDFFF)
        {
            print_utf8(0xFFFD);
        }
        else
        {
            print_utf8(first);
        }
    }
}

/* -------------------------------------------------------
   Text handling
   ------------------------------------------------------- */

void print_text_data(unsigned char *data, uint32_t frame_size)
{
    unsigned int i;
    unsigned char encoding;

    if (frame_size == 0)
        return;

    encoding = data[0];

    if (encoding == 0 || encoding == 3)
    {
        for (i = 1; i < frame_size && data[i] != 0; i++)
            putchar(data[i]);
    }
    else if (encoding == 1 || encoding == 2)
    {
        print_utf16(data + 1, frame_size - 1, encoding);
    }
    else
    {
        printf("[Unknown text encoding]");
    }
}

void trim_spaces(char *str)
{
    size_t length;

    if (str == NULL)
        return;

    length = strlen(str);

    while (length > 0 &&
           (str[length - 1] == ' ' ||
            str[length - 1] == '\0'))
    {
        str[length - 1] = '\0';
        length--;
    }
}

/* -------------------------------------------------------
   Genre names
   ------------------------------------------------------- */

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
        return genres[genre_id];

    return "Unknown";
}

/* -------------------------------------------------------
   Frame metadata extraction
   ------------------------------------------------------- */

void extract_metadata(unsigned char *frame_header,
                      unsigned char *frame_data,
                      uint32_t frame_size)
{
    char frame_id[5] = {0};

    memcpy(frame_id, frame_header, 4);

    if (strcmp(frame_id, "TIT2") == 0 ||
        strcmp(frame_id, "TT2") == 0)
        printf("Song Title: ");

    else if (strcmp(frame_id, "TPE1") == 0 ||
             strcmp(frame_id, "TP1") == 0)
        printf("Artist: ");

    else if (strcmp(frame_id, "TALB") == 0 ||
             strcmp(frame_id, "TAL") == 0)
        printf("Album: ");

    else if (strcmp(frame_id, "TYER") == 0 ||
             strcmp(frame_id, "TYE") == 0 ||
             strcmp(frame_id, "TDRC") == 0)
        printf("Year: ");

    else if (strcmp(frame_id, "TRCK") == 0 ||
             strcmp(frame_id, "TRK") == 0)
        printf("Track: ");

    else if (strcmp(frame_id, "TCON") == 0 ||
             strcmp(frame_id, "TCO") == 0)
        printf("Genre: ");

        else if (strcmp(frame_id, "COMM") == 0 ||
             strcmp(frame_id, "COM") == 0)
    {
        unsigned int i;
        unsigned char encoding;

        printf("Comment: ");

        if (frame_size < 5)
        {
            putchar('\n');
            return;
        }

        encoding = frame_data[0];

        /* Skip encoding byte and 3-byte language */
        i = 4;

        /* Skip description until its terminator */
        if (encoding == 1 || encoding == 2)
        {
            while (i + 1 < frame_size)
            {
                if (frame_data[i] == 0 &&
                    frame_data[i + 1] == 0)
                    break;

                i += 2;
            }

            if (i + 1 < frame_size)
                i += 2;
        }
        else
        {
            while (i < frame_size && frame_data[i] != 0)
                i++;

            if (i < frame_size)
                i++;
        }

        /* Print comment text */
        if (i < frame_size)
        {
            if (encoding == 0 || encoding == 3)
            {
                fwrite(frame_data + i, 1, frame_size - i, stdout);
            }
            else
            {
                print_utf16(frame_data + i,
                            frame_size - i,
                            encoding);
            }
        }

        putchar('\n');
        return;
    }
    else
    {
        return;
    }

    print_text_data(frame_data, frame_size);
    putchar('\n');
}

/* -------------------------------------------------------
   Album artwork extraction
   ------------------------------------------------------- */

static int extract_picture(unsigned char *data,
                           uint32_t size,
                           int version)
{
    unsigned int position = 1;
    unsigned int description_length = 0;
    unsigned char encoding;
    unsigned char picture_type;
    const char *extension = "bin";
    char filename[64];
    FILE *image_file;

    if (size < 5)
        return 0;

    encoding = data[0];

    if (version == 2)
    {
        if (size < 6)
            return 0;

        position = 4;
    }
    else
    {
        while (position < size && data[position] != 0)
            position++;

        if (position >= size)
            return 0;

        position++;
    }

    if (position >= size)
        return 0;

    picture_type = data[position++];

    if (encoding == 0 || encoding == 3)
    {
        while (position < size && data[position] != 0)
            position++;

        if (position >= size)
            return 0;

        position++;
    }
    else if (encoding == 1 || encoding == 2)
    {
        while (position + 1 < size &&
               !(data[position] == 0 && data[position + 1] == 0))
            position++;

        if (position + 1 >= size)
            return 0;

        position += 2;
    }
    else
    {
        return 0;
    }

    if (position >= size)
        return 0;

    description_length = position;

    if (version == 2)
    {
        if (data[1] == 'P' && data[2] == 'N' && data[3] == 'G')
            extension = "png";
        else if (data[1] == 'G' && data[2] == 'I' && data[3] == 'F')
            extension = "gif";
        else
            extension = "jpg";
    }
    else
    {
        if (strstr((char *)data + 1, "png") != NULL ||
            strstr((char *)data + 1, "PNG") != NULL)
            extension = "png";
        else if (strstr((char *)data + 1, "gif") != NULL)
            extension = "gif";
        else
            extension = "jpg";
    }

    snprintf(filename, sizeof(filename),
             "album_art_%u.%s", picture_type, extension);

    image_file = fopen(filename, "wb");

    if (image_file == NULL)
    {
        perror("Unable to create artwork file");
        return 0;
    }

    if (fwrite(data + description_length, 1,
               size - description_length, image_file) !=
        size - description_length)
    {
        fclose(image_file);
        printf("Error writing artwork file\n");
        return 0;
    }

    fclose(image_file);

    printf("Album artwork extracted: %s\n", filename);
    printf("Picture type: %u\n", picture_type);
    printf("Image size: %u bytes\n", size - description_length);

    return 1;
}

/* -------------------------------------------------------
   ID3v2 frame reader
   ------------------------------------------------------- */

void read_frames(FILE *fp, uint32_t tag_size, unsigned char version)
{
    unsigned char frame_header[10];
    unsigned char *frame_data;
    uint32_t frame_size;
    uint32_t remaining = tag_size;
    int header_length = (version == 2) ? 6 : 10;
    int frame_id_length = (version == 2) ? 3 : 4;

    while (remaining >= (uint32_t)header_length)
    {
        memset(frame_header, 0, sizeof(frame_header));

        if (fread(frame_header, 1, header_length, fp) !=
            (size_t)header_length)
        {
            printf("Truncated frame header\n");
            return;
        }

        remaining -= header_length;

        if (frame_header[0] == 0)
            break;

        if (!is_valid_frame_id(frame_header, frame_id_length))
        {
            printf("Invalid frame identifier\n");
            return;
        }

        if (version == 2)
        {
            frame_size = ((uint32_t)frame_header[3] << 16) |
                         ((uint32_t)frame_header[4] << 8) |
                         frame_header[5];
        }
        else if (version == 4)
        {
            if (!valid_synchsafe(frame_header + 4))
            {
                printf("Invalid ID3v2.4 frame size\n");
                return;
            }

            frame_size = decode_synchsafe(frame_header + 4);
        }
        else
        {
            frame_size = decode_be32(frame_header + 4);
        }

        if (frame_size == 0)
            continue;

        if (frame_size > remaining)
        {
            printf("Invalid frame size or truncated frame\n");
            return;
        }

        frame_data = malloc(frame_size);

        if (frame_data == NULL)
        {
            printf("Memory allocation failed\n");
            return;
        }

        if (fread(frame_data, 1, frame_size, fp) != frame_size)
        {
            printf("Unable to read frame data\n");
            free(frame_data);
            return;
        }

        remaining -= frame_size;

        if ((version == 2 &&
             memcmp(frame_header, "PIC", 3) == 0) ||
            (version != 2 &&
             memcmp(frame_header, "APIC", 4) == 0))
        {
            printf("\nAlbum artwork found\n");
            extract_picture(frame_data, frame_size, version);
        }
        else
        {
            extract_metadata(frame_header, frame_data, frame_size);
        }

        free(frame_data);
    }
}

/* -------------------------------------------------------
   ID3v1 reader
   ------------------------------------------------------- */

void read_id3v1(FILE *fp)
{
    unsigned char tag[128];

    if (fseek(fp, -128, SEEK_END) != 0)
    {
        printf("\nNo ID3v1 tag found\n");
        return;
    }

    if (fread(tag, 1, 128, fp) != 128 ||
        memcmp(tag, "TAG", 3) != 0)
    {
        printf("\nNo ID3v1 tag found\n");
        return;
    }

    printf("\n----- ID3v1 METADATA -----\n");

    printf("Title: %.30s\n", tag + 3);
    printf("Artist: %.30s\n", tag + 33);
    printf("Album: %.30s\n", tag + 63);
    printf("Year: %.4s\n", tag + 93);
    printf("Comment: %.28s\n", tag + 97);

    if (tag[125] == 0)
        printf("Track Number: %u\n", tag[126]);

    printf("Genre: %s\n", get_genre_name(tag[127]));
}

/* -------------------------------------------------------
   Tag rewriting helper
   ------------------------------------------------------- */
static int rewrite_tag(const char *filename,
                       const char *target_id,
                       const char *value,
                       int delete_all)
{
    FILE *source = NULL;
    FILE *temporary = NULL;

    unsigned char header[10];

    unsigned char *tag_data = NULL;
    unsigned char *new_tag = NULL;
    unsigned char *new_frame = NULL;

    uint32_t tag_size;
    uint32_t position = 0;
    uint32_t output_size = 0;
    uint32_t header_length;
    uint32_t remaining;
    uint32_t payload_size = 0;
    uint32_t new_frame_size = 0;

    int version;
    int found = 0;
    int success = 0;

    char temp_name[PATH_MAX];

    long file_size;
    long audio_start;
    long audio_end;

    source = fopen(filename, "rb");

    if (source == NULL)
    {
        perror("Unable to open MP3");
        goto cleanup;
    }

    if (fread(header, 1, 10, source) != 10 ||
        memcmp(header, "ID3", 3) != 0)
    {
        printf("A valid ID3v2 tag is required\n");
        goto cleanup;
    }

    version = header[3];

    if (version < 2 || version > 4 ||
        header[4] != 0 ||
        !valid_synchsafe(header + 6))
    {
        printf("Unsupported or invalid ID3 header\n");
        goto cleanup;
    }

    if (header[5] & 0xC0)
    {
        printf("Editing tags with unsynchronisation or extended headers is not supported\n");
        goto cleanup;
    }

    tag_size = decode_synchsafe(header + 6);

    if (tag_size > 16 * 1024 * 1024)
    {
        printf("Tag is too large\n");
        goto cleanup;
    }

    header_length = (version == 2) ? 6 : 10;

    tag_data = malloc(tag_size ? tag_size : 1);

    if (tag_data == NULL)
    {
        printf("Memory allocation failed\n");
        goto cleanup;
    }

    if (fread(tag_data, 1, tag_size, source) != tag_size)
    {
        printf("Truncated tag data\n");
        goto cleanup;
    }

    if (!delete_all && version == 2)
    {
        printf("Editing ID3v2.2 tags is not supported\n");
        goto cleanup;
    }

    /* Create the replacement frame */

    if (!delete_all && value != NULL)
{
    size_t value_length;

           if (target_id == NULL)
        {
            goto cleanup;
        }

        value_length = strlen(value);

        if (value_length > UINT32_MAX - 15)
        {
            printf("Tag value is too large\n");
            goto cleanup;
        }

        if (strcmp(target_id, "COMM") == 0)
            payload_size = (uint32_t)value_length + 5;
        else
            payload_size = (uint32_t)value_length + 1;

        new_frame_size = 10 + payload_size;

        new_frame = calloc(1, new_frame_size);

        if (new_frame == NULL)
        {
            printf("Memory allocation failed\n");
            goto cleanup;
        }

        memcpy(new_frame, target_id, 4);

        if (version == 4)
            encode_synchsafe(new_frame + 4, payload_size);
        else
            encode_be32(new_frame + 4, payload_size);

        new_frame[8] = 0;
        new_frame[9] = 0;

        if (strcmp(target_id, "COMM") == 0)
        {
            new_frame[10] = 0;
            memcpy(new_frame + 11, "eng", 3);
            new_frame[14] = 0;
            memcpy(new_frame + 15, value, value_length);
        }
        else
        {
            new_frame[10] = 0;
            memcpy(new_frame + 11, value, value_length);
        }
    }

    /* Allocate space for the rewritten tag */

    if ((uint64_t)tag_size + new_frame_size > UINT32_MAX)
    {
        printf("Rewritten tag is too large\n");
        goto cleanup;
    }

    new_tag = malloc((size_t)tag_size + new_frame_size + 1);

    if (new_tag == NULL)
    {
        printf("Memory allocation failed\n");
        goto cleanup;
    }

    /* Preserve existing frames except the selected frame */

    remaining = tag_size;

    while (remaining >= header_length)
    {
        uint32_t current_frame_size;
        uint32_t current_frame_total;
        int id_length = (version == 2) ? 3 : 4;

        if (tag_data[position] == 0)
            break;

        if (version == 2)
        {
            current_frame_size =
                ((uint32_t)tag_data[position + 3] << 16) |
                ((uint32_t)tag_data[position + 4] << 8) |
                tag_data[position + 5];
        }
        else if (version == 4)
        {
            if (!valid_synchsafe(tag_data + position + 4))
            {
                printf("Invalid frame size\n");
                goto cleanup;
            }

            current_frame_size =
                decode_synchsafe(tag_data + position + 4);
        }
        else
        {
            current_frame_size =
                decode_be32(tag_data + position + 4);
        }

        if (current_frame_size > remaining - header_length)
        {
            printf("Invalid frame size in tag\n");
            goto cleanup;
        }

        current_frame_total = header_length + current_frame_size;

        if (!is_valid_frame_id(tag_data + position, id_length))
        {
            printf("Invalid frame identifier\n");
            goto cleanup;
        }

        if (!delete_all &&
            memcmp(tag_data + position, target_id, 4) == 0)
        {
            found = 1;
        }
        else
        {
            memcpy(new_tag + output_size,
                   tag_data + position,
                   current_frame_total);

            output_size += current_frame_total;
        }

        position += current_frame_total;
        remaining -= current_frame_total;
    }

    /* Append replacement frame */

        /* Append replacement frame */

    if (!delete_all && value != NULL)
    {
        memcpy(new_tag + output_size,
               new_frame,
               new_frame_size);

        output_size += new_frame_size;
    }


    /* Prepare temporary output filename */

    if (snprintf(temp_name, sizeof(temp_name),
                 "%s.mp3tmp", filename) >= (int)sizeof(temp_name))
    {
        printf("Temporary filename is too long\n");
        goto cleanup;
    }

    temporary = fopen(temp_name, "wb");

    if (temporary == NULL)
    {
        perror("Unable to create temporary MP3");
        goto cleanup;
    }

    /* Write updated ID3v2 tag, unless deleting all tags */

    if (!delete_all)
    {
        memcpy(header + 6, "\0\0\0\0", 4);
        encode_synchsafe(header + 6, output_size);

        if (fwrite(header, 1, 10, temporary) != 10)
            goto cleanup;

        if (fwrite(new_tag, 1, output_size, temporary) != output_size)
            goto cleanup;
    }

    /* Determine the remaining audio data */

    if (fseek(source, 0, SEEK_END) != 0)
        goto cleanup;

    file_size = ftell(source);

    if (file_size < 0)
        goto cleanup;

    audio_start = 10 + (long)tag_size;
    audio_end = file_size;

    /* Remove ID3v1 tag when deleting all tags */

    if (delete_all && file_size >= 128)
    {
        unsigned char id3v1_header[3];

        if (fseek(source, file_size - 128, SEEK_SET) != 0)
            goto cleanup;

        if (fread(id3v1_header, 1, 3, source) != 3)
            goto cleanup;

        if (memcmp(id3v1_header, "TAG", 3) == 0)
            audio_end -= 128;
    }

    if (audio_start > audio_end)
    {
        printf("Invalid MP3 file size\n");
        goto cleanup;
    }

    if (fseek(source, audio_start, SEEK_SET) != 0)
        goto cleanup;

    /* Copy audio data */

    {
        unsigned char buffer[8192];
        long bytes_remaining = audio_end - audio_start;

        while (bytes_remaining > 0)
        {
            size_t bytes_to_read =
                (bytes_remaining > (long)sizeof(buffer))
                ? sizeof(buffer)
                : (size_t)bytes_remaining;

            size_t bytes_read =
                fread(buffer, 1, bytes_to_read, source);

            if (bytes_read != bytes_to_read)
                goto cleanup;

            if (fwrite(buffer, 1, bytes_read, temporary) != bytes_read)
                goto cleanup;

            bytes_remaining -= (long)bytes_read;
        }
    }

    if (fflush(temporary) != 0)
        goto cleanup;

    if (fclose(temporary) != 0)
    {
        temporary = NULL;
        goto cleanup;
    }

    temporary = NULL;

    fclose(source);
    source = NULL;

    if (rename(temp_name, filename) != 0)
    {
        perror("Unable to replace original MP3");
        goto cleanup;
    }

    if (delete_all)
        printf("All ID3 tags deleted successfully\n");
    else if (found)
        printf("Tag updated successfully\n");
    else
        printf("Tag did not previously exist; a new frame was added\n");

    success = 1;

cleanup:

    if (source != NULL)
        fclose(source);

    if (temporary != NULL)
        fclose(temporary);

    if (!success && temp_name[0] != '\0')
        remove(temp_name);

    free(tag_data);
    free(new_tag);
    free(new_frame);


    return success;
}
/* -------------------------------------------------------
   Tag editing
   ------------------------------------------------------- */

int edit_tag(const char *filename,
             const char *option,
             const char *value)
{
    const char *frame_id = NULL;
    FILE *fp;
    unsigned char header[10];
    int version;

    fp = fopen(filename, "rb");

    if (fp == NULL)
    {
        perror("Unable to open MP3");
        return 0;
    }

    if (fread(header, 1, 10, fp) != 10 ||
        memcmp(header, "ID3", 3) != 0)
    {
        printf("Invalid ID3v2 header\n");
        fclose(fp);
        return 0;
    }

    version = header[3];
    fclose(fp);

    if (strcmp(option, "-t") == 0)
        frame_id = "TIT2";
    else if (strcmp(option, "-a") == 0)
        frame_id = "TPE1";
    else if (strcmp(option, "-A") == 0)
        frame_id = "TALB";
    else if (strcmp(option, "-y") == 0)
        frame_id = (version == 4) ? "TDRC" : "TYER";
    else if (strcmp(option, "-T") == 0)
        frame_id = "TRCK";
    else if (strcmp(option, "-g") == 0)
        frame_id = "TCON";
    else if (strcmp(option, "-c") == 0)
        frame_id = "COMM";
    else
    {
        printf("Unknown editing option\n");
        return 0;
    }

    if (value == NULL || strlen(value) == 0)
    {
        printf("Tag value cannot be empty\n");
        return 0;
    }

    return rewrite_tag(filename, frame_id, value, 0);
}

/* -------------------------------------------------------
   Artwork extraction
   ------------------------------------------------------- */

int extract_album_art(const char *filename)
{
    FILE *fp;
    unsigned char header[10];
    uint32_t tag_size;

    fp = open_mp3_file(filename);

    if (fp == NULL)
        return 0;

    if (!read_id3_header(fp, header) ||
        !calculate_tag_size(header, &tag_size))
    {
        fclose(fp);
        return 0;
    }

    if (header[5] & 0x40)
    {
        printf("Extended headers are not supported for artwork extraction\n");
        fclose(fp);
        return 0;
    }

    if (fseek(fp, 10, SEEK_SET) != 0)
    {
        fclose(fp);
        return 0;
    }

    read_frames(fp, tag_size, header[3]);

    fclose(fp);
    return 1;
}

/* -------------------------------------------------------
   Tag deletion
   ------------------------------------------------------- */

int delete_selected_tag(const char *filename,
                        const char *frame_id)
{
    if (frame_id == NULL || strlen(frame_id) != 4)
    {
        printf("Use a four-character ID3v2.3/v2.4 frame ID\n");
        return 0;
    }

    return rewrite_tag(filename, frame_id, NULL, 0);
}

int delete_all_tags(const char *filename)
{
    return rewrite_tag(filename, NULL, NULL, 1);
}

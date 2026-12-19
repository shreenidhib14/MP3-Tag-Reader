#include "mp3_reader.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static void display_help(void)
{
    printf("\n----- MP3 TAG READER -----\n");
    printf("Usage:\n");
    printf("  ./mp3_reader <file.mp3>\n");
    printf("  ./mp3_reader -t \"value\" <file.mp3>\n");
    printf("  ./mp3_reader -T \"value\" <file.mp3>\n");
    printf("  ./mp3_reader -a \"value\" <file.mp3>\n");
    printf("  ./mp3_reader -A \"value\" <file.mp3>\n");
    printf("  ./mp3_reader -y \"value\" <file.mp3>\n");
    printf("  ./mp3_reader -c \"value\" <file.mp3>\n");
    printf("  ./mp3_reader -g \"value\" <file.mp3>\n");
    printf("  ./mp3_reader -e <file.mp3>\n");
    printf("  ./mp3_reader -d FRAME <file.mp3>\n");
    printf("  ./mp3_reader -D <file.mp3>\n");
    printf("  ./mp3_reader -h\n");
    printf("  ./mp3_reader -v\n");

    printf("\nOptions:\n");
    printf("  -t  Modify Title\n");
    printf("  -T  Modify Track\n");
    printf("  -a  Modify Artist\n");
    printf("  -A  Modify Album\n");
    printf("  -y  Modify Year\n");
    printf("  -c  Modify Comment\n");
    printf("  -g  Modify Genre\n");
    printf("  -e  Extract album artwork\n");
    printf("  -d  Delete selected ID3v2 frame\n");
    printf("  -D  Delete all ID3v2 tags\n");
    printf("  -h  Display help\n");
    printf("  -v  Display version\n");
}

int main(int argc, char *argv[])
{
    FILE *fp;
    unsigned char header[10];
    uint32_t tag_size;

    if (argc == 2 && strcmp(argv[1], "-h") == 0)
    {
        display_help();
        return 0;
    }

    if (argc == 2 && strcmp(argv[1], "-v") == 0)
    {
        printf("MP3 Tag Reader Version 1.0\n");
        return 0;
    }

    /* Edit metadata */
    if (argc == 4 &&
        (strcmp(argv[1], "-t") == 0 ||
         strcmp(argv[1], "-T") == 0 ||
         strcmp(argv[1], "-a") == 0 ||
         strcmp(argv[1], "-A") == 0 ||
         strcmp(argv[1], "-y") == 0 ||
         strcmp(argv[1], "-c") == 0 ||
         strcmp(argv[1], "-g") == 0))
    {
        if (edit_tag(argv[3], argv[1], argv[2]))
        {
            printf("Tag updated successfully\n");
            return 0;
        }

        printf("Tag update failed\n");
        return 1;
    }

    /* Extract album artwork */
    if (argc == 3 && strcmp(argv[1], "-e") == 0)
    {
        if (extract_album_art(argv[2]))
            return 0;

        printf("Artwork extraction failed\n");
        return 1;
    }

    /* Delete selected frame */
    if (argc == 4 && strcmp(argv[1], "-d") == 0)
    {
        if (delete_selected_tag(argv[3], argv[2]))
        {
            printf("Selected tag deleted successfully\n");
            return 0;
        }

        printf("Selected tag deletion failed\n");
        return 1;
    }

    /* Delete all ID3v2 tags */
    if (argc == 3 && strcmp(argv[1], "-D") == 0)
    {
        if (delete_all_tags(argv[2]))
        {
            printf("All ID3v2 tags deleted successfully\n");
            return 0;
        }

        printf("Tag deletion failed\n");
        return 1;
    }

    /* Display metadata */
    if (argc != 2)
    {
        display_help();
        return 1;
    }

    fp = open_mp3_file(argv[1]);

    if (fp == NULL)
        return 1;

    printf("\n----- MP3 TAG READER -----\n");

    /* Read ID3 header */
    if (!read_id3_header(fp, header))
    {
        fclose(fp);
        return 1;
    }

    printf("ID3 Version: 2.%d.%d\n", header[3], header[4]);

    /* Calculate tag size */
    if (!calculate_tag_size(header, &tag_size))
    {
        fclose(fp);
        return 1;
    }

    printf("ID3 Tag Size: %u bytes\n", tag_size);

    /* Validate file size */
    if (fseek(fp, 0, SEEK_END) != 0)
    {
        printf("Unable to determine file size\n");
        fclose(fp);
        return 1;
    }

    long file_size = ftell(fp);

    if (file_size < 0 ||
        file_size < 10 ||
        (long)tag_size > file_size - 10)
    {
        printf("Invalid ID3 tag size\n");
        fclose(fp);
        return 1;
    }

    /* Position at first frame */
    if (fseek(fp, 10, SEEK_SET) != 0)
    {
        printf("Unable to seek to ID3 frames\n");
        fclose(fp);
        return 1;
    }

    /* Read ID3v2 frames */
    read_frames(fp, tag_size, header[3]);

    /* Read ID3v1 metadata */
    read_id3v1(fp);

    fclose(fp);

    return 0;
}

#include "mp3_reader.h"
#include <string.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    FILE *fp;
    unsigned char header[10];
    uint32_t tag_size;

    if (argc != 2)
    {
        printf("Usage: ./mp3_reader <file.mp3>\n");
        return 1;
    }

    /* Open MP3 file */

    fp = open_mp3_file(argv[1]);

    if (fp == NULL)
    {
        return 1;
    }

    printf("\n----- MP3 TAG READER -----\n");

    /* Read and validate ID3 header */

    if (!read_id3_header(fp, header))
    {
        fclose(fp);
        return 1;
    }

    printf("ID3 Version: 2.%d.%d\n", header[3], header[4]);

    /* Calculate tag size */

    tag_size = calculate_tag_size(header);

    printf("ID3 Tag Size: %u bytes\n", tag_size);

    long file_size;

if (fseek(fp, 0, SEEK_END) != 0)
{
    printf("Unable to determine file size\n");
    fclose(fp);
    return 1;
}

file_size = ftell(fp);

if (file_size == -1L)
{
    printf("Unable to determine file size\n");
    fclose(fp);
    return 1;
}
if (file_size < 10 || (long)tag_size > file_size - 10)
{
    printf("Invalid ID3 tag size\n");
    fclose(fp);
    return 1;
}

if (fseek(fp, 10, SEEK_SET) != 0)
{
    printf("Unable to seek to ID3 frames\n");
    fclose(fp);
    return 1;
}
   
    /* Read and extract ID3v2 frames */

    read_frames(fp, tag_size);

   /* Read ID3v1 metadata */

    read_id3v1(fp);

    fclose(fp);

    return 0;

}


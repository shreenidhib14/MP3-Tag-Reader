# MP3 Tag Reader

A command-line MP3 Tag Reader and Editor developed in C to read, display, modify and delete audio metadata stored in ID3 tags.

## Features

- Supports ID3v2.2, ID3v2.3 and ID3v2.4 tag reading.
- Extracts song title, artist, album, year, genre and track number.
- Supports ID3v1 and ID3v1.1 metadata extraction.
- Handles UTF-8 and UTF-16 text encodings.
- Parses ID3 frames and handles unknown frames safely.
- Supports metadata editing, including title, artist, album, year, track, genre and comments.
- Supports selected ID3v2 frame deletion.
- Supports deletion of all ID3 tags.
- Extracts embedded album artwork (APIC frames).
- Validates tag headers, frame identifiers and frame sizes.
- Handles invalid and truncated MP3 files.
- Rejects unsupported extended-header and unsynchronisation flags.

## Technologies Used

- Language: C
- Compiler: GCC
- Platform: Linux / Ubuntu
- Development environment: WSL Ubuntu
- Memory testing: AddressSanitizer

## Project Structure

```text
MP3-Tag-Reader/
├── main.c
├── mp3_reader.c
├── mp3_reader.h
├── README.md
└── .gitignore
```

## Compilation

```bash
gcc -Wall -Wextra -Wpedantic -g main.c mp3_reader.c -o mp3_reader
```

## Execution

Read metadata:

```bash
./mp3_reader sample.mp3
```

## Metadata Editing

| Option | Operation |
|---|---|
| `-t` | Modify song title |
| `-T` | Modify track number |
| `-a` | Modify artist |
| `-A` | Modify album |
| `-y` | Modify year |
| `-c` | Modify comment |
| `-g` | Modify genre |

Example:

```bash
./mp3_reader -t "New Song Title" sample.mp3
```

## Tag Deletion

Delete a selected ID3v2 frame:

```bash
./mp3_reader -d TIT2 sample.mp3
```

Delete all ID3 tags:

```bash
./mp3_reader -D sample.mp3
```

## Album Artwork Extraction

Extract embedded album artwork:

```bash
./mp3_reader -e sample.mp3
```

## Memory Safety Testing

Compile with AddressSanitizer:

```bash
gcc -Wall -Wextra -Wpedantic -g -fsanitize=address -fno-omit-frame-pointer main.c mp3_reader.c -o mp3_reader_asan
```

Run:

```bash
ASAN_OPTIONS=detect_leaks=1 ./mp3_reader_asan sample.mp3
```

## Supported Formats

- ID3v2.2
- ID3v2.3
- ID3v2.4
- ID3v1
- ID3v1.1

## Error Handling and Testing

Tested with:

- Valid MP3 files
- ID3v2.2, ID3v2.3 and ID3v2.4 files
- Metadata editing and comment editing
- Selected-frame deletion
- Complete ID3 tag deletion
- Album artwork extraction
- Missing and invalid input files
- Invalid header and frame sizes
- Unsupported extended headers
- Unsupported unsynchronisation flags
- Zero-sized frames
- Truncated ID3 tags

AddressSanitizer was also used to check memory handling with valid and malformed test files.

## Author
Shreenidhi Budihal


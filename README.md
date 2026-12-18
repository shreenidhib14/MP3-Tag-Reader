# MP3 Tag Reader

A command-line MP3 metadata reader developed in C that extracts and displays audio metadata from ID3 tags.

## Features

- Reads and validates ID3v2.3.0 headers.
- Extracts metadata such as song title, artist, album, year, genre and track number.
- Supports ID3v1 metadata extraction, including ID3v1.1 track numbers.
- Handles UTF-8 and UTF-16 text encodings.
- Parses ID3v2 frames.
- Skips album artwork (APIC frames) without loading image data into memory.
- Handles unknown frames safely.
- Validates tag sizes and frame sizes.
- Rejects unsupported extended-header and unsynchronisation flags.
- Handles invalid and truncated MP3 files.

## Technologies Used

- Language: C
- Compiler: GCC
- Platform: Linux / Ubuntu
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

Compile the source files using GCC:

```bash
gcc -Wall -Wextra -Wpedantic main.c mp3_reader.c -o mp3_reader
```

## Execution

Run the program with an MP3 file:

```bash
./mp3_reader sample.mp3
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

- ID3v2.3.0
- ID3v1 / ID3v1.1

ID3v2.4 and unsupported ID3v2.3 features are not currently implemented.

## Error Handling and Testing

Tested with:

- Valid MP3 files
- Missing and invalid input files
- Invalid header flags
- Unsupported extended headers
- Unsupported unsynchronisation
- Zero-sized frames
- Oversized frames
- Truncated ID3 tags

AddressSanitizer was used to check memory handling with valid and malformed test files.

## Author

Shreenidhi Budihal

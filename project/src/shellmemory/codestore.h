#pragma once
#include "../log/log.h"
#include <stdio.h>

#ifndef FRAMESIZE
#define FRAMESIZE 1002 // always multiple of 3
#endif

#define RAM_SIZE FRAMESIZE // Total number of lines in RAM
#define MAX_LINE_NUMBERS                                                       \
  1002 // Maximum number of lines of code to be stored in disk image
#define MAX_LINE_LENGTH 100 // Maximum length of each line of code

/**
 * CodeBlock contains the line range of a block of code stored in the code
 * store. start_line: the starting line number of the code block. end_line: the
 * ending line number of the code block. length: the number of lines.
 */
typedef struct CodeBlock {
  int start_line;
  int end_line;
  int length;
  int next_line; // next line to be loaded into RAM
                 // update this paramter to select the next line to load into
                 // RAM
} CodeBlock;

// Loads a script from the given file pointer into the code storage.
// Returns a pointer to a CodeBlock representing the loaded code's line range.
// On failure, returns NULL.
CodeBlock *load_script(FILE *script);

// Fetches a line of code from the code store by its line number.
// Returns a pointer to that line. On failure (invalid line number), returns
// NULL.
char *disk_fetch_line(int line_number);

// Logs (ERROR) the base and bounds of the given code block.
void display_code_range(CodeBlock *cb);

// Resets the code store.
void reset_code_store();

// Writes a line of code into RAM at the specified line number.
void write_ram_line(int line_number, char *line);

// Fetches a line of code from RAM at the specified line number into the
// provided buffer.
void get_ram_line(int line_number, char *buffer);
/**
 * codestore.c implements a simple code storage system for the shell.
 * Code from all processes are stored in a global 2D array, with each row
 * representing a line of code.
 * A naive unprotected base and bounds system is used to manage the code blocks,
 * where each CodeBlock struct contains the starting and ending line numbers of
 * the code. Old code is not deleted when individual PCBBs are freed for
 * simplicity, so the size of memory used is strictly increasing. However, a
 * free_code_store function is provided to reset the code store when needed
 * (such as after all processes have finished executing for a certain scheduling
 * event). The load_script function loads code from a file into the code storage
 * and returns a CodeBlock representing the line range of the loaded code.
 */
#include "codestore.h"
#include "../log/log.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAG &CODESTORE // for logging

/**
 * 2D array of characters (1D array of "strings") to store lines of code.
 * Each row represents a line of code, and each column represents a character
 * in that line.
 * Scripts will be first completely loaded into this disk_image so we do not
 * need to work with file descriptors after this. The disk image is not the RAM
 * and will not be used to execute code directly, but rather used to contain the
 * scripts.
 */
char disk_image[MAX_LINE_NUMBERS][MAX_LINE_LENGTH];
/**
 * LEGACY NOTE for A2, ignore for A3:
 * Note: disk_image is the renamed code_lines from A2.
 * The current implementation does not support dynamic memory allocation because
 * the intent is to simulate a hardware-limited memory environment where the
 * total memory available is fixed and known in advance. While it is possible to
 * implement the code store using malloc and realloc to achieve dynamic sizing
 * and ensuring that we "never run out of memory", the team decided against it
 * for the following reasons:
 * 1. Not aligned with real OS memory management: Real operating systems are
 * built on hardware with fixed memory limits. Simulating this constraint
 * provides a more accurate representation of how code would be managed in a
 * real system.
 * 2. Originality: Using malloc and realloc relies almost entirely on the
 * underlying system's memory management, which is not implemented from scratch.
 * So we felt like using them are "cheating".
 * 3. Complexity and robustness: Dynamic memory management introduces complexity
 * and potential failure points (e.g., memory leaks, fragmentation). A fixed
 * size array simplifies the implementation and reduces the risk of such issues,
 * making the code store more robust.
 */

/**
 * Similarly to disk_image, RAM is a 2D array of characters representing the
 * lines of CODE currently loaded into RAM for execution. Each row represents a
 * line of code, and each column represents a character in that line.
 */
char RAM[RAM_SIZE][MAX_LINE_LENGTH];

/**
 * Next free line number to store new code inside of the disk image.
 * This will be a strictly increasing number as new lines are added.
 * This simple approach does not handle memory deletions or reuse of freed
 * memory for simpler implementation.
 */
int next_free_line = 0;

// forward declarations
bool load_lines(FILE *script);

/**
 * Loads a script from the given file pointer into the code store.
 * Returns a pointer to a CodeBlock representing the loaded code's line range
 * and other metadata. On failure, returns NULL.
 * In A3, load_script instead loads script into the disk image for future paging
 * into RAM.
 */
CodeBlock *load_script(FILE *script) {
  logd(TAG, INFO, "LOADING SCRIPT INTO DISK IMAGE\n");
  if (script == NULL) {
    logd(TAG, INFO, "Failed to load from script, null file pointer\n");
    return NULL;
  }

  // for debug purposes
  if (script == stdin) {
    logd(TAG, ERROR, "Loading script from stdin\n");
  } else {
    logd(TAG, ERROR, "Loading script from file\n");
  }

  // Allocate memory for CodeBlock
  CodeBlock *codeBlock = malloc(sizeof(CodeBlock));
  if (codeBlock == NULL) {
    logd(TAG, INFO, "Failed to allocate memory for CodeBlock\n");
    return NULL;
  }

  codeBlock->next_line =
      0; // initialize next_line to 0 (not yet loaded into RAM)
  codeBlock->start_line = next_free_line;
  // load lines into memory
  if (!load_lines(script)) {
    free(codeBlock);
    return NULL;
  }
  codeBlock->end_line = next_free_line - 1;
  // length is the number of lines of code
  codeBlock->length = codeBlock->end_line - codeBlock->start_line + 1;

  logd(TAG, ERROR, "CodeBlock created, base: %d, bound: %d\n",
       codeBlock->start_line, codeBlock->end_line);
  return codeBlock;
}

/**
 * Loads all lines from the given script file into the code store.
 * Returns true on success, false on failure.
 */
bool load_lines(FILE *script) {
  char line[MAX_LINE_LENGTH];
  while (true) {
    if (fgets(line, sizeof(line), script) != NULL) {
      // good read, store the line
      logd(TAG, ERROR, "Loading line into disk image: %s\n", line);
      if (next_free_line >= MAX_LINE_NUMBERS) {
        // no more space to store lines
        logd(TAG, INFO,
             "FATAL MEMORY OVERFLOW: load_lines attempts to store "
             "more lines than available space\n");
        exit(1); // exit immediately
      }
      strcpy(disk_image[next_free_line], line);
      next_free_line++;
    } else {
      // fgets failed
      if (feof(script)) { // End of file reached
        break;
      } else { // Error occurred
        logd(TAG, INFO, "Error reading line from script\n");
        return false;
      }
    }
  }
  return true;
}

/**
 * Fetches the line of code at the given line number from the code store.
 * Returns a pointer to the line of code, or NULL if the line number is
 * invalid.
 */
char *disk_fetch_line(int line_number) {
  if (line_number < 0 || line_number >= next_free_line) {
    logd(TAG, INFO, "Invalid line number requested: %d\n", line_number);
    return NULL;
  }
  return disk_image[line_number];
}

/**
 * displayes the base and bounds for the specified codeblock
 */
void display_code_range(CodeBlock *cb) {
  logd(TAG, ERROR, "Base: %d. Bounds: %d\n", cb->start_line, cb->end_line);
}

/**
 * Note: The current code store API does not support freeing individual code
 * blocks. This design decision was made for simplicity as well as better
 * readability and robustness of the code store management. However, a
 * reset_code_store function is provided to reset the code store when needed
 * (such as after all processes have finished executing for a certain scheduling
 * event). This function resets the next free line index to zero, effectively
 * "freeing" all code stored. Technically, this could lead to memory overflow if
 * the code store is filled up completely during one scheduling event, but this
 * is unlikely in practical usage and not aligned with the functionality
 * expected from this simple shell environment.
 */

/**
 * Resets the code store by resetting the next free line index to zero.
 * This method acts as a simple way to "free" all code stored, allowing new
 * code to be loaded from the start of the code store overwriting the old code.
 * This should be called when a scheduling event is completed and cleanup is
 * needed.
 */
void reset_code_store() { next_free_line = 0; }

/**
 * Writes a line of code into RAM at the specified line number.
 */
void write_ram_line(int line_number, char *line) {
  if (line_number < 0 || line_number >= RAM_SIZE) {
    logd(TAG, INFO, "Invalid RAM line number provided: %d\n", line_number);
    return;
  }
  strcpy(RAM[line_number], line);
}

/**
 * Fetches a line of code from RAM at the specified line number into the
 * provided buffer.
 */
void get_ram_line(int line_number, char *buffer) {
  logd(TAG, ERROR, "Fetching RAM line number %d\n", line_number);
  if (line_number < 0 || line_number >= RAM_SIZE) {
    logd(TAG, INFO, "Invalid RAM line number provided: %d\n", line_number);
    return;
  }
  strcpy(buffer, RAM[line_number]);
  logd(TAG, ERROR, "Fetched line: %s\n", buffer);
}
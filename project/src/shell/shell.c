/**
 * shell.c implements the top-level shell loop and input parsing.
 *
 * It reads commands from stdin, splits semicolon-separated commands, tokenizes
 * each command, and dispatches the result to the interpreter.
 */
#include "shell.h"
#include "../interpreter/interpreter.h"
#include "../log/log.h"
#include "../shellmemory/codestore.h"
#include "../shellmemory/page.h"
#include "../shellmemory/shellmemory.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h> // for batch mode detection isatty()

#define TAG &SHELL // for logging

// initializes the global shell state
shell_state global_shell_state = {false, NULL};

// Parses user input and executes commands.
int parseInput(char ui[]);
int wordEnding(char c);

// Start of everything
int shell_exec() {
  printf("Frame Store Size = %d; Variable Store Size = %d\n", FRAMESIZE,
         VARMEMSIZE);

  logd(TAG, INFO, "Starting shell\n");

  char prompt = '$';              // Shell prompt
  char userInput[MAX_USER_INPUT]; // user's input stored here
  int errorCode = 0;              // zero means no error, default

  // init user input
  for (int i = 0; i < MAX_USER_INPUT; i++) {
    userInput[i] = '\0';
  }

  // check if stdin is a terminal
  bool isInteractiveMode =
      isatty(fileno(stdin)); // isatty returns 1 if stdin is terminal

  // init shell memory
  mem_init();

  // main shell loop
  while (true) {
    if (isInteractiveMode) { // only print $ in interactive mode
      printf("%c ", prompt);
      fflush(stdout);
    }
    if (fgets(userInput, MAX_USER_INPUT - 1, stdin) == NULL && feof(stdin)) {
      // if EOF is read, fgets returns NULL, confirm with feof
      logd(TAG, INFO, "EOF read, exiting shell\n");
      exit(0);
    }
    logd(TAG, INFO, "User input: %s\n", userInput);
    errorCode = parseInput(userInput);
    if (errorCode == -1)
      exit(99); // fatal interpreter error
    memset(userInput, 0, sizeof(userInput));
  }

  return 0;
}

int parseInput(char inp[]) {
  bool end;      // indicates the last command
  int wordlen;   // length of the current word
  int errorCode; // error code from interpreter
  char tmp[200], *words[100];
  int ix = 0, w = 0; // ix is index in inp, w is word count

  // skip white spaces in the start
  for (ix = 0; inp[ix] == ' ' && ix < 1000; ix++)
    ;

  // parsing and executing sub commands one by one untill the end of input
  while (true) {
    int w = 0; // reset word count for each sub command

    // parsing a sub command until newline, null terminator, or semicolon
    while (inp[ix] != '\n' && inp[ix] != '\0' && inp[ix] != ';' && ix < 1000) {
      // extract a word
      logd(TAG, ERROR, "Building word: ");
      for (wordlen = 0; !wordEnding(inp[ix]) && ix < 1000; ix++, wordlen++) {
        tmp[wordlen] = inp[ix];
        logd_plain(TAG, ERROR, "%c", inp[ix]);
      }
      logd_plain(TAG, ERROR, "\n");

      // inp[ix] is now a word ending character
      tmp[wordlen] = '\0'; // null terminate the word
      // allocate memory and copy the word to words array
      words[w] = strdup(tmp);

      if (inp[ix] == ';') { // semicolon indicates end of sub command
        w++;
        ix++;  // skip over the word ending character
        break; // parsing of current sub command done
      }
      if (inp[ix] == '\n' ||
          inp[ix] ==
              '\0') { // newline or null terminator indicates end of input
        end = true;   // indicate this is the last command
        w++;          // increment word count
        break;        // parsing of current sub command done
      }
      w++;
      ix++;
      char tmp[200]; // reset tmp for each word
    }
    char *msg = concat(words, w, MAX_USER_INPUT);
    logd(TAG, INFO, "Executing sub command: %s\n", msg);
    free(msg);
    errorCode = interpreter(words, w);
    if (errorCode == -1) {
      exit(99); // kill if interpreter returns -1
    }
    if (inp[ix] == '\0' || inp[ix] == '\n') { // end of input
      break;
    }
    // skip white spaces after semicolon
    for (ix; inp[ix] == ' ' && ix < 1000; ix++)
      ;
    char *words[100]; // reset words array for next command
  }
  return errorCode;
}

/**
 * wordEnding returns true if character c is a word ending character
 * Word ending characters are space, newline, null terminator, and semicolon
 * Used in parseInput to identify word boundaries
 */
int wordEnding(char c) {
  return c == '\0' || c == '\n' || c == ' ' || c == ';';
}

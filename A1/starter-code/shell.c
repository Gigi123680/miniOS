#include "shell.h"
#include "interpreter.h"
#include "log.h"
#include "shellmemory.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h> // for batch mode detection isatty()

#define TAG &SHELL

int parseInput(char ui[]);
char *concat(char *words[], int len);

// Start of everything
int shell_exec() {

  printf("Shell version 1.4 created December 2024\n");

  logd(TAG, INFO, "Starting shell");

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
  while (1) {
    if (isInteractiveMode) { // only print $ in interactive mode
      printf("%c ", prompt);
    }
    if (fgets(userInput, MAX_USER_INPUT - 1, stdin) == NULL) {
      // fgets returns NULL if EOF
      exit(0); // if EOF, exit
    }
    logd(TAG, INFO, "User input: %s", userInput);
    // printf("You entered: %s", userInput); // echo the input back to the user
    errorCode = parseInput(userInput);
    if (errorCode == -1)
      exit(99); // ignore all other errors
    memset(userInput, 0, sizeof(userInput));
  }

  return 0;
}

int wordEnding(char c) {
  return c == '\0' || c == '\n' || c == ' ' || c == ';';
}

int parseInput(char inp[]) {
  bool end;
  int wordlen;
  int errorCode;
  char tmp[200], *words[100];
  int ix = 0, w = 0;
  for (ix = 0; inp[ix] == ' ' && ix < 1000; ix++)
    ; // skip white spaces in the start
  while (true) {
    int w = 0;
    //
    while (inp[ix] != '\n' && inp[ix] != '\0' && inp[ix] != ';' && ix < 1000) {
      // extract a word
      char tmp[200]; // reset tmp for each word
      for (wordlen = 0; !wordEnding(inp[ix]) && ix < 1000; ix++, wordlen++) {
        tmp[wordlen] = inp[ix];
        logd(TAG, ERROR, "Building word: %c", inp[ix]);
      }
      // inp[ix] is now a word ending character
      tmp[wordlen] = '\0'; // null terminate the word
      words[w] =
          strdup(tmp); // allocate memory and copy the word to words array
      logd(TAG, INFO, "Completed word: %s", words[w]);
      if (inp[ix] == ';') {
        w++;   // increment word count
        ix++;  // skip over the word ending character
        break; // current sub command done
      }
      if (inp[ix] == '\n' || inp[ix] == '\0') {
        end = true; // indicate this is the last command
        w++;        // increment word count
        break;      // current sub command done
      }
      w++;
      ix++;
    }
    char *w = concat(words, w);
    logd(TAG, "Executing sub command: %s", w);
    free(w);
    errorCode = interpreter(words, w);
    if (errorCode == -1) {
      exit(99); // kill if interpreter returns -1
    }
    if (inp[ix] == '\0' || inp[ix] == '\n') {
      break;
    }
    for (ix; inp[ix] == ' ' && ix < 1000; ix++)
      ;               // skip white spaces after semicolon
    char *words[100]; // reset words array for next command
  }
  return errorCode;
}

char *concat(char *words[], int len) {
  if (len == 0)
    return NULL;
  char *res = malloc(sizeof(char) *
                     MAX_USER_INPUT); // allocate memory for result string
  strcpy(res, words[0]);
  for (int i = 1; i < len; i++) {
    strcat(res, " ");
    strcat(res, words[i]);
  }
  return res;
}

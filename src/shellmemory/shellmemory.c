/**
 * shellmemory.c implements the shell variable store.
 *
 * Variables are kept in a fixed-size array of name/value pairs. Commands such
 * as set, print, echo, and my_mkdir use this module to persist and retrieve
 * shell variables during a session.
 */
#include "shellmemory.h"
#include "../log/log.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ERROR_MSG_VAR_NOT_FOUND "Variable does not exist"

struct memory_struct {
  char *var;   // variable name
  char *value; // value associated with variable
};

// creates an array of size MEM_SIZE with elements of type struct memory_struct
struct memory_struct shellmemory[MEM_SIZE];

// Helper functions
int match(char *model, char *var) {
  int i, len = strlen(var), matchCount = 0;
  for (i = 0; i < len; i++) {
    if (model[i] == var[i])
      matchCount++;
  }
  if (matchCount == len) {
    return 1;
  } else
    return 0;
}

// Shell memory functions

void mem_init() {
  int i;
  for (i = 0; i < MEM_SIZE; i++) {
    shellmemory[i].var = "none";
    shellmemory[i].value = "none";
  }
}

// Set key value pair
void mem_set_value(char *var_in, char *value_in) {
  int i;

  for (i = 0; i < MEM_SIZE; i++) {
    if (strcmp(shellmemory[i].var, var_in) == 0) {
      shellmemory[i].value = strdup(value_in);
      return;
    }
  }

  // Value does not exist, need to find a free spot.
  for (i = 0; i < MEM_SIZE; i++) {
    if (strcmp(shellmemory[i].var, "none") == 0) {
      shellmemory[i].var = strdup(var_in);
      shellmemory[i].value = strdup(value_in);
      return;
    }
  }

  return;
}

/**
 * mem_get_value modified to return struct response_struct
 * Searches for var in shellmemory, if found return its value and exists=true
 * If not found, return exists=false and value="Variable does not exist"
 */
struct response_struct mem_get_value(char *var_in) {
  struct response_struct response;
  int i;

  for (i = 0; i < MEM_SIZE; i++) {
    if (strcmp(shellmemory[i].var, var_in) == 0) {
      response.exists = true;
      response.value = shellmemory[i].value;
      return response;
    }
  }
  response.exists = false;
  response.value = ERROR_MSG_VAR_NOT_FOUND;
  return response;
}

void get_shellmemory_stats(memory_stats *stats) {
  if (stats == NULL) {
    return;
  }

  int used = 0;
  for (int i = 0; i < MEM_SIZE; i++) {
    if (strcmp(shellmemory[i].var, "none") != 0) {
      used++;
    }
  }

  stats->variables_used = used;
  stats->variables_total = MEM_SIZE;
}

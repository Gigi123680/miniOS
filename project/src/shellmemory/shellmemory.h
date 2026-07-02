#pragma once
#include <stdbool.h>
#include "../stats/stats.h"

#ifndef VARMEMSIZE
#define VARMEMSIZE 1000
#endif

#define MEM_SIZE VARMEMSIZE

/**
 * Response struct for mem_get_value, indicate if variable exists and its value
 */
struct response_struct {
  bool exists;
  char *value;
};

// Shell variable store API.
#ifdef __cplusplus
extern "C" {
#endif

struct response_struct mem_get_value(char *var);
void mem_set_value(char *var, char *value);
void mem_init();
void get_shellmemory_stats(memory_stats *stats);

#ifdef __cplusplus
}
#endif

#pragma once

#ifndef VARMEMSIZE
#define VARMEMSIZE 1000
#endif

#define MEM_SIZE VARMEMSIZE
#define bool int
#define true 1
#define false 0

/**
 * Response struct for mem_get_value, indicate if variable exists and its value
 */
struct response_struct {
  bool exists;
  char *value;
};

// Stater code functions, mem_get_value modified to return struct
// response_struct
struct response_struct mem_get_value(char *var);
void mem_set_value(char *var, char *value);
void mem_init();

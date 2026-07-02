#pragma once
#include <stdbool.h>

typedef struct paging_stats {
  int page_hits;
  int page_faults;
  int frames_used;
  int frames_total;
} paging_stats;

typedef struct memory_stats {
  int variables_used;
  int variables_total;
  int code_lines_used;
  int code_lines_total;
} memory_stats;

#ifdef __cplusplus
extern "C" {
#endif

void stats_print_once(void);

void stats_set_enabled(bool enabled);

bool stats_is_enabled(void);

void stats_periodic_print_if_enabled(void);

#ifdef __cplusplus
}
#endif

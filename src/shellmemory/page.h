#pragma once
#include "../log/log.h"
#include "codestore.h"
#include "shellmemory.h"
#include "../stats/stats.h"
#include <stdbool.h>

#define PAGE_SIZE 3                    // Number of lines per page
#define FRAME_SIZE PAGE_SIZE           // Number of lines per frame
#define NUM_PAGES RAM_SIZE / PAGE_SIZE // total number of pages in RAM

// Forward declarations
struct PCB;
typedef struct PCB PCB;
typedef int PC;

/**
 * frame descriptor struct representing unique frames in memory.
 * Contains frame_number, indicating which frame in RAM this frame maps to.
 * And occupied, indicating whether this frame is currently allocated.
 * start_line_number indicates the starting line number of this frame in RAM.
 * The size of the ram is PAGE_SIZE lines.
 */
typedef struct Frame {
  int start_line_number; // starting line number of this frame in RAM
  bool occupied;         // whether this frame is occupied
  PCB *owners[100];      // processes that uses this frame, null terminated
                         // 100 is arbitrary large number, we wont have more
                         // than 100 processes using the same frame
  long long last_access_time; // for LRU policy

} Frame;

typedef enum { RANDOM, LRU } EVICTION_POLICIES;

typedef enum { PAGE_FAULT, PAGE_HIT, PAGE_ERR } PAGE_STATUS;

// Initializes the paging system by setting up the frames table.
#ifdef __cplusplus
extern "C" {
#endif

void init_paging();

// lazy loads the first two pages of the given CodeBlock into RAM
void lazy_load_page(CodeBlock *CB, PCB *pcb[]);

// Handles a page fault for the given PCB and faulting page number.
void page_fault_handler(PCB *pcb, int faulting_page_number);

// Increments the global time counter for LRU policy.
void incr_time();

// Logs the page table of a specific PCB, showing each page as valid or invalid.
void log_page_table(PCB *pcb);

// Fetches the line corresponding to the given PC from RAM for the given PCB.
PAGE_STATUS page_fetch_line(PCB *pcb, PC pc, char *line);

void get_paging_stats(paging_stats *stats);

#ifdef __cplusplus
}
#endif

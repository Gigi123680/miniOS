#pragma once
#include "../shellmemory/codestore.h"
#include "../shellmemory/page.h"

// process ID
typedef int PID;

// program counter: offset within the code block
typedef int PC;

/**
 * Process control block structure.
 * Contains the process relevant information.
 * process ID, pointer to code block, program counter, length of code, and score
 * for AGING scheduling.
 */
typedef struct PCB {
  PID pid;
  CodeBlock *code_block;
  PC pc; // program counter
  int length;
  int score;
  PCB *brother_pcbs[100]; // null terminated array of brother PCBs (sharing
                          // frames). 100 is arbitrary large number, we wont
                          // have more than 100 brother processes.
  Frame *page_table[NUM_PAGES +
                    1]; // page table mapping pages to frame descriptors
  // Note that the page table size is fixed to NUM_PAGES for simplicity. Each
  // entry corresponds to a page number. If the page is not loaded in RAM, the
  // entry is NULL.
} PCB;

// Creates a new PCB with a unique PID and the given code block.
// The program counter is initialized to 0.
// Returns a pointer to the newly created PCB. Returns NULL on failure.
PCB *new_pcb(CodeBlock *code_block);

// Frees the memory allocated for the given PCB.
void free_pcb(PCB *pcb);
/**
 * pcb.c implements a simple process control block (PCB) system for the shell.
 * Each PCB contains a unique process ID (PID), a pointer to a CodeBlock
 * that represents the code associated with the process, a program counter (PC),
 * the length of the code, and a score used for AGING scheduling.
 */
#include "pcb.h"
#include "../log/log.h"
#include "../shellmemory/codestore.h"
#include <stdio.h>
#include <stdlib.h>

#define TAG &PCB_TAG // for logging

/**
 * Next available PID
 * PID is an increasing non negative int counter.
 * PIDs are assigned sequentially starting from 0.
 * Technically this could overflow, but in practice we won't have that many
 * processes.
 */
PID next_pid = 0;

/**
 * Creates a new PCB with a unique PID and the given code block.
 * The program counter is initialized to 0. Other metadatas are initialized
 * accordingly. Returns a pointer to the newly created PCB.
 */
PCB *new_pcb(CodeBlock *code_block) {
  PCB *pcb = malloc(sizeof(PCB));
  if (pcb == NULL) {
    logd(&SHELLMEMORY, INFO, "Failed to allocate memory for new PCB\n");
    return NULL;
  }

  pcb->pid = next_pid++;
  pcb->code_block = code_block;
  pcb->pc = 0;
  pcb->length = code_block->length;
  pcb->score = pcb->length; // initial score is length
  // init page table entries to NULL
  for (int i = 0; i <= NUM_PAGES; i++) {
    pcb->page_table[i] = NULL;
  }
  // init brother_pcbs array to NULL
  for (int i = 0; i < 100; i++) {
    pcb->brother_pcbs[i] = NULL;
  }

  logd(TAG, ERROR, "PCB created, PID: %d\n", pcb->pid);
  return pcb;
}
/**
 * Sets the brother_pcbs array for the given PCB.
 * The input is a null-terminated array of PCB pointers representing
 * the brother PCBs (sharing frames).
 */
void set_brother_pcbs(PCB *pcb, PCB *brother_pcbs[]) {
  if (pcb == NULL || brother_pcbs == NULL) {
    logd(TAG, INFO, "NULL inputs provided to set_brother_pcbs\n");
    return;
  }
  for (int i = 0; i < 100; i++) {
    if (brother_pcbs[i] == NULL) {
      pcb->brother_pcbs[i] = NULL;
      break;
    }
    pcb->brother_pcbs[i] = brother_pcbs[i];
  }
}

/**
 * Clears the page table of the given PCB by setting all entries to NULL.
 */
void clear_page_table(PCB *pcb) {
  if (pcb == NULL) {
    logd(TAG, INFO, "NULL PCB provided to clear_page_table\n");
    return;
  }
  for (int i = 0; i <= NUM_PAGES && pcb->page_table[i] != NULL; i++) {
    pcb->page_table[i] = NULL;
  }
}

/**
 * Frees the memory allocated for the given PCB.
 */
void free_pcb(PCB *pcb) {
  if (pcb != NULL) {
    free(pcb);
    pcb = NULL; // prevent double-free
  }
}
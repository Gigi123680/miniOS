/**
 * page.c implements the shell's simulated paging subsystem.
 * RAM is defined and declared in codestore.c as an array of Frames.
 * This module adds an additional layer of abstraction by introducing
 * Frame descriptors to represent pages in memory.
 * This module implements:
 * 1. Frame descriptor struct to represent a page in memory. Page tables entries
 * will be pointer to a frame descriptor belonging to that page. This will
 * greatly simplify page table management during context switching, page faults.
 * We will only need to update the frame descriptor, and since the page table
 * entries are pointers to the frame descriptors, they will automatically
 * reflect the changes.
 * 2. To support 1, an array of frame descriptors is created to represent all
 * pages in RAM. Each frame descriptor will contain all the metadata needed for
 * that page. (Another level of abstraction over frames in RAM).
 * 3. Page allocation and deallocation functions to manage paging in RAM.
 */
#include "page.h"
#include "../log/log.h"
#include "../scheduler/pcb.h"
#include <stdio.h>
#include <stdlib.h>

#define TAG &PAGE // for logging
#define logi(MSG) logd(TAG, INFO, MSG)
#define loge(MSG) logd(TAG, ERROR, MSG)

#define policy LRU // page eviction policy

long long current_time = 0; // global timer for LRU

/**
 * Array of Page descriptors parallel to RAM frames.
 * Each Page descriptor corresponds to a frame in RAM.
 * Note that this FRAMES array is a complete abstraction over RAM in
 * codestore.c. All page management operations should be done through this
 * array.
 */
Frame FRAMES[NUM_PAGES];

// paging stats tracking
static int page_hits = 0;
static int page_faults = 0;

// forward declarations
void RAM_write_frame(Frame *frame, CodeBlock *cb, PCB *pcb[]);
void random_eviction(PCB *pcb, int faulting_page_number);
void lru_eviction(PCB *pcb, int faulting_page_number);
void print_victim_frame_content(Frame *frame);
void log_pid(PCB *pcb[]);

/**
 * init_paging initializes the frames table by setting all frames as free
 * and setting their start and end line numbers.
 * Also acts as a reset function.
 */
void init_paging() {
  for (int i = 0; i < NUM_PAGES; i++) {
    FRAMES[i].occupied = false;
    // set the corresponsonding line numbers in RAM
    FRAMES[i].start_line_number = i * PAGE_SIZE;
    for (int j = 0; j < 100; j++) {
      FRAMES[i].owners[j] = NULL;
    }
    FRAMES[i].last_access_time = 0;
  }
  current_time = 0; // reset global timer
  // reset paging stats
  page_hits = 0;
  page_faults = 0;
}

/**
 * lazy_load_page lazily loads the first two pages from the given CodeBlock into
 * RAM. Updating each PCB's page table accordingly. Performs a linear search for
 * free frames in RAM.
 */
void lazy_load_page(CodeBlock *CB, PCB *pcb[]) {
  logi("Start lazy loading pages\n");
  // sanity checks
  if (CB == NULL || pcb == NULL) {
    logi("NULL CodeBlock or PCB array\n");
    return;
  }
  if (CB->length <= 0 || CB->next_line != 0 || CB->next_line >= CB->length) {
    logi("FATAL: CodeBlock initialization errors. Exiting...\n");
    exit(1);
  }

  // load first two pages into RAM
  for (int i = 0; i < 2; i++) {
    // find free frame in RAM
    int free_frame_index = -1;
    for (int i = 0; i < NUM_PAGES; i++) {
      if (!FRAMES[i].occupied) {
        free_frame_index = i;
        break;
      }
    }
    if (free_frame_index == -1) {
      logi("No free frame found during lazy loading. Using page replacement.\n");
      page_fault_handler(pcb[0], i);
      continue;
    }

    // write one frame into RAM and update page tables
    RAM_write_frame(&FRAMES[free_frame_index], CB, pcb);
  }
  logi("Finished lazy loading pages\n");
}

/**
 * page_fault_handler handles a page fault for a running process. Depending on
 * the configured eviction policy, it either loads the missing page into a free
 * frame or evicts a victim frame first. All relevant page tables are updated.
 */
void page_fault_handler(PCB *pcb, int faulting_page_number) {
  printf("Page fault!");
  page_faults++;

  // sanity
  if (pcb == NULL) {
    logi("NULL PCB provided to page_fault_handler\n");
    return;
  }

  // check for end of script. Since virtual memory is contiguous and
  // disk images are also contiguous, if the faulting line number exceeds
  // the code block length, then we have reached the end of the script.
  if (faulting_page_number * PAGE_SIZE >= pcb->code_block->length) {
    logi("End of script reached, no more pages to load.\n");
    return;
  }

  // attempt to find a free frame in RAM
  for (int i = 0; i < NUM_PAGES; i++) {
    if (!FRAMES[i].occupied) {
      // free frame found, load the page into RAM and update page tables
      pcb->code_block->next_line = faulting_page_number * PAGE_SIZE;
      RAM_write_frame(&FRAMES[i], pcb->code_block, pcb->brother_pcbs);
      printf("\n");
      return;
    }
  }

  logd(TAG, INFO,
       "No free frame found in RAM during page fault handling for PID %d. "
       "Moving on to eviction.\n",
       pcb->pid);

  // find a victim frame to evict based on policy
  switch (policy) {
  case RANDOM:
    random_eviction(pcb, faulting_page_number);
    break;
  case LRU:
    lru_eviction(pcb, faulting_page_number);
    break;
  default:
    logi("FATAL: Unknown eviction policy in page_fault_handler. Exiting...\n");
    exit(1);
  }
}

/**
 * Randomly select a frame to evict from RAM.
 * Loads the new page into the freed frame.
 * Updates all relevant page tables accordingly.
 */
void random_eviction(PCB *pcb, int faulting_page_number) {
  logi("Performing random eviction\n");
  int victim_index = rand() % NUM_PAGES;
  Frame *victim_frame = &FRAMES[victim_index];

  // free the victim frame
  victim_frame->occupied = false;
  print_victim_frame_content(victim_frame);
  // update all PCBs that own this frame
  for (int i = 0; victim_frame->owners[i] != NULL; i++) {
    PCB *owner_pcb = victim_frame->owners[i];
    // find the page table entry that maps to this frame and set it to NULL
    for (int j = 0; j < NUM_PAGES; j++) {
      if (owner_pcb->page_table[j] == victim_frame) {
        owner_pcb->page_table[j] = NULL;
        break;
      }
    }
  }

  // update the code block's next_line to the correct offset
  pcb->code_block->next_line = faulting_page_number * PAGE_SIZE;
  // write new page into RAM and update all relevant page tables
  RAM_write_frame(victim_frame, pcb->code_block, pcb->brother_pcbs);
}

/**
 * Select the least recently used frame to evict from RAM.
 * Loads the new page into the freed frame.
 * Updates all relevant page tables accordingly.
 */
void lru_eviction(PCB *pcb, int faulting_page_number) {
  logi("Performing LRU eviction\n");
  // find the least recently used frame (tie breaker: first found)
  long long min_time = __LONG_LONG_MAX__;
  int victim_index = -1;
  for (int i = 0; i < NUM_PAGES; i++) {
    logd(TAG, ERROR, "Checking frame #%d with last access time %lld\n", i,
         FRAMES[i].last_access_time);
    if (FRAMES[i].last_access_time < min_time) {
      min_time = FRAMES[i].last_access_time;
      victim_index = i;
    }
  }
  logd(TAG, ERROR,
       "Selected victim frame #%d for eviction, last accessed time: %lld\n",
       victim_index, min_time);
  Frame *victim_frame = &FRAMES[victim_index];
  // free the victim frame
  victim_frame->occupied = false;
  print_victim_frame_content(victim_frame);
  // update all PCBs that own this frame
  for (int i = 0; victim_frame->owners[i] != NULL; i++) {
    PCB *owner_pcb = victim_frame->owners[i];
    // find the page table entry that maps to this frame and set it to NULL
    for (int j = 0; j < NUM_PAGES; j++) {
      if (owner_pcb->page_table[j] == victim_frame) {
        owner_pcb->page_table[j] = NULL;
        break;
      }
    }
  }

  // update the code block's next_line to the correct offset
  pcb->code_block->next_line = faulting_page_number * PAGE_SIZE;
  // write new page into RAM and update all relevant page tables
  RAM_write_frame(victim_frame, pcb->code_block, pcb->brother_pcbs);
  // exit(1);
}

/**
 * RAM_write_frame writes one frame of code into RAM and updates the
 * page table for all given PCBs. pcb[] is a null-terminated array of PCB
 * pointers. The content of the frame depends on the code block's next_line
 * parameter, which indicates the first line to be loaded into RAM from the code
 * block. The next (PAGE_SIZE-1) lines are also loaded into RAM to fill the
 * frame if available.
 */
void RAM_write_frame(Frame *frame, CodeBlock *cb, PCB *pcb[]) {
  logd(TAG, ERROR, "Writing frame #%d into RAM\n",
       frame->start_line_number / PAGE_SIZE);
  // sanity
  if (frame == NULL || cb == NULL || pcb == NULL) {
    logi("NULL inputs provided to RAM_write_frame\n");
    return;
  }

  bool written = false;
  int initial_next_line = cb->next_line;

  // write the next frame from code block into RAM
  int ram_start_line = frame->start_line_number;
  int disk_start_line = cb->start_line + cb->next_line;
  for (int i = 0; i < PAGE_SIZE; i++) {
    logd(TAG, ERROR, "Current code block offset: %d\n", cb->next_line);
    int ram_line_number = ram_start_line + i;
    int disk_line_number = disk_start_line + i;
    // check if we have reached the end of the code block
    if (disk_line_number >= cb->start_line + cb->length) {
      logi("End of script reached.\n");
      cb->next_line = cb->length; // update next line to length
      break;
    }
    // fetch line from disk and write into RAM
    char *line = disk_fetch_line(disk_line_number);
    if (ram_line_number >= RAM_SIZE) {
      loge("FATAL: Attempt to write beyond RAM size in RAM_write_frame\n");
      exit(1);
    }
    logd(TAG, ERROR, "Writing to RAM line %d: %s\n", ram_line_number, line);
    write_ram_line(ram_line_number, line);
    written = true;
    // update code block's next_line
    cb->next_line++;
  }

  if (!written) {
    logi("No lines were written into RAM in RAM_write_frame.\n");
    return;
  }

  // update Frame owners
  logd(TAG, ERROR, "Updating frame owners PID: ");
  log_pid(pcb);
  for (int i = 0; pcb[i] != NULL; i++) {
    PCB *cur = pcb[i];
    frame->owners[i] = cur;
  }
  // update frame occupancy
  frame->occupied = true;

  // update each PCB's page table
  logd(TAG, ERROR, "Updating page tables for PID: ");
  log_pid(pcb);
  // find the correct page number to update
  int starting_disk_line_offset = initial_next_line;
  int page_number = starting_disk_line_offset / PAGE_SIZE;
  logd(TAG, ERROR, "Updating page number #%d to frame #%d\n", page_number,
       frame->start_line_number / PAGE_SIZE);
  for (int i = 0; pcb[i] != NULL; i++) {
    PCB *cur = pcb[i];
    if (cur->page_table[page_number] != NULL) { // sanity
      logi("FATAL: Page table entry already occupied prior to RAM_write_frame. "
           "Exiting...");
      exit(1);
    }
    cur->page_table[page_number] = frame;
  }
  logd(TAG, ERROR, "Frame written into RAM successfully.\n");
  frame->last_access_time = current_time;
  incr_time();
}

/**
 * Logs the PIDs of the given array of PCBs.
 */
void log_pid(PCB *pcb[]) {
  for (int i = 0; pcb[i] != NULL; i++) {
    logd_plain(TAG, ERROR, "%d, ", pcb[i]->pid);
  }
  logd_plain(TAG, ERROR, "\n");
}

/**
 * Increments the global time counter for LRU policy.
 */
void incr_time() {
  current_time++;
}

/**
 * Logs the page table of a specific PCB, showing each page as valid or invalid.
 * Only prints the relevant page entries based on the code block's length and
 * frame size.
 */
void log_page_table(PCB *pcb) {
  if (pcb == NULL || pcb->code_block == NULL) {
    loge("NULL PCB or CodeBlock provided to log_page_table\n");
    return;
  }

  loge("Logging page table for PCB with PID:");
  logd_plain(TAG, ERROR, "%d\n", pcb->pid);

  // Calculate the number of relevant pages
  int num_pages =
      (pcb->code_block->length + PAGE_SIZE - 1) / PAGE_SIZE; // Round up

  loge("Page Table:\n");
  for (int i = 0; i < num_pages; i++) {
    if (pcb->page_table[i] != NULL) {
      logd_plain(TAG, ERROR, "    Page %d: VALID\n", i);
    } else {
      logd_plain(TAG, ERROR, "    Page %d: INVALID\n", i);
    }
  }
}

/**
 * Fetches the line corresponding to the given PC from RAM for the given PCB.
 * If the page containing the line is not in RAM, returns PAGE_FAULT.
 * If the line is successfully fetched, returns PAGE_HIT and the line is copied
 * into the provided buffer.
 * For all other errors, returns ERR.
 */
PAGE_STATUS page_fetch_line(PCB *pcb, PC pc, char *line) {
  // sanity
  if (pcb == NULL || pcb->code_block == NULL) {
    logi("NULL inputs provided to page_fetch_line\n");
    return PAGE_ERR;
  }
  // fetch the page table entry for the given PC
  int page_number = pc / PAGE_SIZE;
  int frame_offset = pc % PAGE_SIZE;
  logd(TAG, ERROR,
       "Fetching page number %d, page offset %d for PCB with PID %d\n",
       page_number, frame_offset, pcb->pid);
  Frame *frame = pcb->page_table[page_number];
  if (frame == NULL) { // page fault
    logi("Page fault occurred in page_fetch_line\n");
    return PAGE_FAULT;
  }
  logd(TAG, ERROR, "Page hit for PCB with PID %d\n", pcb->pid);
  page_hits++;

  // copy the line from RAM to the provided buffer
  int ram_line_number = frame->start_line_number + frame_offset;
  get_ram_line(ram_line_number, line);
  // update frame's last access time for LRU
  frame->last_access_time = current_time;
  incr_time();
  return PAGE_HIT;
}

void print_victim_frame_content(Frame *frame) {
  if (frame == NULL) {
    logi("NULL frame provided to print_frame_content\n");
    return;
  }
  logd(TAG, INFO, "Frame starting at line %d.\n", frame->start_line_number);
  printf("Victime page contents:\n");
  for (int i = 0; i < PAGE_SIZE; i++) {
    int ram_line_number = frame->start_line_number + i;
    char line[MAX_LINE_LENGTH];
    get_ram_line(ram_line_number, line);
    printf("%s\n", line);
  }
  printf("End of victim page contents.\n");
}

void get_paging_stats(paging_stats *stats) {
  if (stats == NULL) {
    return;
  }

  int used = 0;
  for (int i = 0; i < NUM_PAGES; i++) {
    if (FRAMES[i].occupied) {
      used++;
    }
  }

  stats->page_hits = page_hits;
  stats->page_faults = page_faults;
  stats->frames_used = used;
  stats->frames_total = NUM_PAGES;
}

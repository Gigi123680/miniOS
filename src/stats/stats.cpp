#include "stats.h"
#include "../shell/shell.hpp"
#include "../shellmemory/codestore.h"
#include "../shellmemory/page.h"
#include "../shellmemory/shellmemory.h"

#include <iomanip>
#include <iostream>
#include <string>

bool periodic_stats_is_enabled = false;

void stats_set_enabled(bool enabled) {
  periodic_stats_is_enabled = enabled;
}

bool stats_is_enabled(void) {
  return periodic_stats_is_enabled;
}

void stats_print_once(void) {
  paging_stats paging_stats;
  memory_stats memory_stats = {0, 0, 0, 0};

  get_paging_stats(&paging_stats);
  get_shellmemory_stats(&memory_stats);
  get_codestore_stats(&memory_stats);

  int page_accesses = paging_stats.page_hits + paging_stats.page_faults;
  double fault_rate = 0.0;
  if (page_accesses > 0) {
    fault_rate =
        (static_cast<double>(paging_stats.page_faults) / page_accesses) * 100.0;
  }

  std::cout << "========== Stats ==========\n";
  std::cout << "Memory\n";
  std::cout << "  Variables: " << memory_stats.variables_used << " / "
            << memory_stats.variables_total << "\n";
  std::cout << "  Code store: " << memory_stats.code_lines_used << " / "
            << memory_stats.code_lines_total << " lines\n";
  std::cout << "  Frames: " << paging_stats.frames_used << " / "
            << paging_stats.frames_total << "\n\n";

  std::cout << "Paging\n";
  std::cout << "  Page hits: " << paging_stats.page_hits << "\n";
  std::cout << "  Page faults: " << paging_stats.page_faults << "\n";
  std::cout << "  Fault rate: " << std::fixed << std::setprecision(2)
            << fault_rate << "%\n";
  std::cout << "===========================\n";
}

void stats_periodic_print_if_enabled(void) {
  if (periodic_stats_is_enabled) {
    stats_print_once();
  }
}

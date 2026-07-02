#pragma once
#include "../scheduler/scheduler.h"

#include <ostream>
#include <string>
/**
 * Shell class contains the state of the shell `Shell::inInteractiveMode_` and
 * the main shell operations `Shell::run()` and `Shell::parseInput()`.
 */
class Shell {
public:
  Shell();

  int run();
  int parseInput(std::string userInput);
  void clearScreen() const;
  bool inBackgroundExec() const;
  void enterBackgroundExec(scheduler *sched);
  scheduler *activeScheduler() const;

  friend std::ostream &operator<<(std::ostream &out, const Shell &shell);

private:
  std::string prompt_;
  bool isInteractiveMode_;
  bool backgroundExec_;
  scheduler *scheduler_;
};

extern Shell shell;

std::ostream &operator<<(std::ostream &out, const Shell &shell);

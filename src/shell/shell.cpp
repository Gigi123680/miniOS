/**
 * shell.cpp implements the top-level shell loop and input parsing.
 *
 * It reads commands from stdin, splits semicolon-separated commands, tokenizes
 * each command, and dispatches the result to the interpreter.
 */

#include "shell.hpp"
#include "shell.h"
#include "../interpreter/interpreter.h"
#include "../log/log.h"
#include "../shellmemory/codestore.h"
#include "../shellmemory/page.h"
#include "../shellmemory/shellmemory.h"

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <unistd.h> // for batch mode detection isatty()

#define TAG &SHELL

Shell shell;

/**
 * Shell() constructor automatically detects if the shell is running in
 * batch mode or interactive mode and sets the Shell::isInteractiveMode_ flag
 * accordingly.
 */
Shell::Shell()
    : prompt_("$ "), isInteractiveMode_(isatty(STDIN_FILENO) == 1),
      backgroundExec_(false), scheduler_(nullptr) {}

/**
 * Prints shell prompt and reads user input in a loop when in interactive mode.
 */
int Shell::run() {
  if (isInteractiveMode_) {
    clearScreen();
  }

  std::cout << "Frame Store Size = " << FRAMESIZE
            << "; Variable Store Size = " << VARMEMSIZE << std::endl;

  logd(TAG, INFO, "Starting shell\n");
  mem_init();

  std::string userInput;
  int errorCode = 0;

  // main shell loop
  while (true) {
    if (isInteractiveMode_) {
      // print $ only in interactive mode
      std::cout << prompt_;
      std::cout.flush();
    }

    if (!std::getline(std::cin, userInput)) {
      // if EOF is read, cin evaluates to false
      logd(TAG, INFO, "EOF read, exiting shell\n");
      exit(0);
    }

    // limit user input length for later processing
    if (userInput.length() >= MAX_USER_INPUT) {
      std::cerr << "Input exceeds maximum length of " << MAX_USER_INPUT
                << " characters. Please try again." << std::endl;
      continue; // skip this input and prompt again
    }

    logd(TAG, ERROR, "User input: %s\n", userInput.c_str());
    errorCode = parseInput(userInput);
    if (errorCode == -1) {
      exit(99); // fatal interpreter error
    }
  }

  return 0;
}

/**
 * Parse the user input string and pass result to interpreter.
 */
int Shell::parseInput(std::string userInput) {
  std::istringstream inputStream(userInput);
  int errorCode = 0;
  std::string command;

  // leading white spaces skipped by stream
  // parse and exec each sub command separated by semicolon
  while (std::getline(inputStream, command, ';')) {
    std::istringstream commandStream(command);
    std::vector<char *> words;
    std::string word;

    // read until ' ' or '\n' or '\0'
    while (commandStream >> word) {
      words.push_back(strdup(word.c_str()));
      logd(TAG, ERROR, "Parsed word: %s\n", word.c_str());
    }
    logd(TAG, ERROR, "Parsed command: %s\n", command.c_str());

    errorCode = interpreter(words.data(), static_cast<int>(words.size()));
    if (errorCode == -1) {
      exit(99);
    }
    for (char *w : words) {
      free(w);
    }
    words.clear();
  }
  return errorCode;
}

void Shell::clearScreen() const {
  std::cout << "\033[2J\033[H";
  std::cout.flush();
}

bool Shell::inBackgroundExec() const {
  return backgroundExec_;
}

void Shell::enterBackgroundExec(scheduler *sched) {
  backgroundExec_ = true;
  scheduler_ = sched;
}

scheduler *Shell::activeScheduler() const {
  return scheduler_;
}

std::ostream &operator<<(std::ostream &out, const Shell &shell) {
  out << "Shell State: "
      << (shell.isInteractiveMode_ ? "Interactive Mode" : "Batch Mode");
  return out;
}

extern "C" int parseInput(char inp[]) {
  return shell.parseInput(std::string(inp));
}

extern "C" int shell_exec(void) {
  return shell.run();
}

extern "C" bool shell_in_background_exec(void) {
  return shell.inBackgroundExec();
}

extern "C" void shell_enter_background_exec(scheduler *sched) {
  shell.enterBackgroundExec(sched);
}

extern "C" scheduler *shell_active_scheduler(void) {
  return shell.activeScheduler();
}

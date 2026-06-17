/**
 * shell.c implements the top-level shell loop and input parsing.
 *
 * It reads commands from stdin, splits semicolon-separated commands, tokenizes
 * each command, and dispatches the result to the interpreter.
 */

#include "shell.hpp"
#include "../interpreter/interpreter.h"
#include "../log/log.h"
#include "../shellmemory/codestore.h"
#include "../shellmemory/page.h"
#include "../shellmemory/shellmemory.h"

#include <iostream>
#include <string>

#define TAG &SHELL
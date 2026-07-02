# MiniOS

MiniOS is a simulated operating-system shell written in C and C++. It is a compact
model of OS abstractions: command interpretation, process control blocks, 
ready queues, scheduling policies, paged memory, page replacement, and bounded 
stores for code and variables.

For runnable examples, jump to [Playing With It](#playing-with-it).

## System Shape

The shell frontend is implemented in C++ while the simulator core remains C.
The C++ side owns session-level shell state and exposes a narrow C API for the
interpreter and scheduler.

```text
main.cpp
  |
  v
Shell::run()
  |
  v
Shell::parseInput()
  | (C from this point on)
  v
interpreter(command_args)
  |
  +--> shell memory commands
  +--> filesystem commands
  +--> run/source/exec
          |
          v
       scheduler
          |
          v
       PCB + ready queue + paged memory
```

## Command Execution Pipeline

Input is split into semicolon-separated commands and whitespace-separated
tokens. Each command is passed into the C interpreter as:

```c
int interpreter(char *command_args[], int args_size);
```

From there, commands divide into three categories:

```text
Shell state:
  help, quit, set, print, echo, stats

Host filesystem/processes:
  my_ls, my_cd, my_mkdir, my_touch, run

Simulated process execution:
  source, exec
```

`run` uses the host operating system through `fork()` and `execvp()`. By
contrast, `source` and `exec` create simulated processes inside MiniOS Lab.
Those simulated processes are represented by PCBs and scheduled by the internal
scheduler.

## Process Representation

Each simulated process is represented by a `PCB`:

```c
typedef struct PCB {
  PID pid;
  CodeBlock *code_block;
  PC pc;
  int length;
  int score;
  PCB *brother_pcbs[100];
  Frame *page_table[NUM_PAGES + 1];
} PCB;
```

The `pc` is a virtual instruction offset within the process's `CodeBlock`, not
a physical RAM address. Address translation is:

```text
virtual page number = pc / PAGE_SIZE
page offset         = pc % PAGE_SIZE
physical frame      = pcb->page_table[virtual page number]
RAM line            = frame->start_line_number + page offset
```

`brother_pcbs` models processes that share the same loaded script. When one
shared page is loaded or evicted, all relevant page tables can be updated
together.

## Memory Model

The simulator separates memory into three stores.

### Variable Store

`shellmemory.c` owns the shell variable store. It is a fixed-size array of
name/value pairs:

```text
shellmemory[VARMEMSIZE]
```

This store backs commands such as `set`, `print`, and `$VAR` expansion.
Variables are bounded by `VARMEMSIZE`, making capacity visible instead of
silently relying on unbounded host memory.

### Code Store

`codestore.c` owns the simulated backing store for script text:

```text
disk_image[MAX_LINE_NUMBERS][MAX_LINE_LENGTH]
```

When a script is loaded, its lines are copied into `disk_image`, and the script
is represented by a `CodeBlock`:

```c
typedef struct CodeBlock {
  int start_line;
  int end_line;
  int length;
  int next_line;
} CodeBlock;
```

The code store currently uses monotonic allocation: `next_free_line` advances
as scripts are loaded. Individual code blocks are not reclaimed during a
scheduling event. This is a deliberate simplification: it keeps code-block
ownership simple and avoids invalidating active PCBs. The store can be reset
after scheduling completes.

### Simulated RAM

RAM is also modeled in `codestore.c`:

```text
RAM[RAM_SIZE][MAX_LINE_LENGTH]
```

Paging metadata is owned by `page.c` through a parallel frame table:

```c
typedef struct Frame {
  int start_line_number;
  bool occupied;
  PCB *owners[100];
  long long last_access_time;
} Frame;
```

The frame table is the authoritative metadata layer over raw RAM lines. Page
tables point to `Frame` descriptors rather than directly to string storage.
That makes page replacement easier: eviction updates frame ownership and page
table entries without exposing RAM layout to the scheduler.

## Paging And Replacement

Scripts are lazily loaded. Initial process creation loads the first two pages
when possible. During execution, instruction fetches go through:

```c
PAGE_STATUS page_fetch_line(PCB *pcb, PC pc, char *line);
```

If the virtual page is missing from the PCB page table, the scheduler calls:

```c
page_fault_handler(pcb, pcb->pc / PAGE_SIZE);
```

The page fault handler either finds a free frame or evicts a victim frame using
the configured replacement policy. The project supports random eviction and
LRU. LRU uses a simple global logical clock:

```text
frame->last_access_time = current_time
current_time++
```

This is not a hardware-accurate MMU. It is a software model designed to make
the translation path and replacement decisions inspectable.

## Scheduling Model

The scheduler supports:

```text
FCFS
SJF
RR
AGING
RR30
```

Scheduling is driven by a `scheduler` object:

```c
typedef struct scheduler {
  ready_queue *rq;
  POLICIES policy;
  quantum_t quantum;
} scheduler;
```

The ready queue can act as FIFO or as a priority queue:

```c
typedef struct ready_queue {
  PCB **queue;
  QueueType type;
  Comparator comparator;
  int size;
  int capacity;
} ready_queue;
```

The queue expands dynamically, but it still centralizes ownership of scheduled
PCBs. Policies are mapped to queue behavior:

```text
FCFS, RR, RR30 -> FIFO
SJF            -> priority by script length
AGING          -> priority by mutable score
```

`exec SCRIPT... POLICY [#]` creates PCBs, loads pages, enqueues processes, and
runs the scheduler. The optional `#` flag enables background exec mode for
batch input: the remaining stdin is loaded as a scheduled process, and nested
`exec` commands reuse the active scheduler queue instead of creating a new
scheduler.

## Observability

The `stats` module aggregates data without owning the underlying resources.
Each subsystem reports a snapshot:

```text
page.c         -> page hits, page faults, frames used
shellmemory.c  -> variables used
codestore.c    -> code-store lines used
```

The shell command:

```text
stats
stats on
stats off
```

prints memory and paging counters. Periodic stats are triggered from the
scheduler every three executed instructions. This treats scheduled execution as
the closest available model of CPU time while keeping stats reporting outside
the ready queue itself.

## Build Note

The project builds from `project/src`:

```sh
make
./mysh
```

Object files are emitted under `project/src/build/`. The C modules are compiled
with `gcc`, C++ modules with `g++`, and final linking is done with `g++` so the
C++ shell and stats modules link correctly.

## Playing With It

The `project/demos` directory contains a few small batch inputs for quickly
exercising the shell without typing commands manually.

From `project/demos`, run:

```sh
../src/mysh < simple_shell.txt
../src/mysh < simple_exec.txt
../src/mysh < stats_showcase.txt
```

`simple_shell.txt` demonstrates basic shell memory and one-shot stats.
`simple_exec.txt` schedules two short scripts with round-robin execution.
`stats_showcase.txt` enables periodic stats, schedules three longer scripts,
and triggers paging activity after the initially lazy-loaded pages.

Interactive mode is also available:

```sh
cd project/src
./mysh
```

Useful commands to try interactively:

```text
help
help exec
stats
stats on
exec ../demos/prog_long_a ../demos/prog_long_b RR
stats off
quit
```

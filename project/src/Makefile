CC=gcc
CXX=g++
framesize ?= 333
varmemsize ?= 1000
CFLAGS+= -DFRAMESIZE=$(framesize)
CFLAGS+= -DVARMEMSIZE=$(varmemsize)
CXXFLAGS+= -std=c++17 $(CFLAGS)
FMT=indent
BUILD_DIR=build

# Object files
OBJS = $(BUILD_DIR)/main.o \
	$(BUILD_DIR)/shell/shell.o \
	$(BUILD_DIR)/interpreter/interpreter.o \
	$(BUILD_DIR)/interpreter/interpreter_legacy_functions.o \
	$(BUILD_DIR)/stats/stats.o \
	$(BUILD_DIR)/shellmemory/shellmemory.o \
	$(BUILD_DIR)/log/log.o \
	$(BUILD_DIR)/scheduler/scheduler.o \
	$(BUILD_DIR)/scheduler/ready_queue.o \
	$(BUILD_DIR)/scheduler/pcb.o \
	$(BUILD_DIR)/shellmemory/codestore.o \
	$(BUILD_DIR)/shellmemory/page.o

# Header dependencies
DEPS = shell/shell.h shell/shell.hpp interpreter/interpreter.h interpreter/interpreter_legacy_functions.h stats/stats.h shellmemory/shellmemory.h shellmemory/codestore.h log/log.h scheduler/scheduler.h scheduler/ready_queue.h scheduler/pcb.h shellmemory/page.h

mysh: $(OBJS)
	$(CXX) $(CXXFLAGS) -o mysh $(OBJS)

$(BUILD_DIR)/main.o: main.cpp $(DEPS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c main.cpp -o $@

$(BUILD_DIR)/shell/shell.o: shell/shell.cpp $(DEPS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c shell/shell.cpp -o $@

$(BUILD_DIR)/interpreter/interpreter.o: interpreter/interpreter.c $(DEPS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c interpreter/interpreter.c -o $@

$(BUILD_DIR)/interpreter/interpreter_legacy_functions.o: interpreter/interpreter_legacy_functions.c $(DEPS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c interpreter/interpreter_legacy_functions.c -o $@

$(BUILD_DIR)/stats/stats.o: stats/stats.cpp $(DEPS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c stats/stats.cpp -o $@

$(BUILD_DIR)/shellmemory/shellmemory.o: shellmemory/shellmemory.c $(DEPS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c shellmemory/shellmemory.c -o $@

$(BUILD_DIR)/shellmemory/codestore.o: shellmemory/codestore.c shellmemory/codestore.h log/log.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c shellmemory/codestore.c -o $@

$(BUILD_DIR)/shellmemory/page.o: shellmemory/page.c shellmemory/page.h log/log.h scheduler/pcb.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c shellmemory/page.c -o $@

$(BUILD_DIR)/log/log.o: log/log.c log/log.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c log/log.c -o $@

$(BUILD_DIR)/scheduler/scheduler.o: scheduler/scheduler.c scheduler/scheduler.h scheduler/ready_queue.h scheduler/pcb.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c scheduler/scheduler.c -o $@

$(BUILD_DIR)/scheduler/ready_queue.o: scheduler/ready_queue.c scheduler/ready_queue.h scheduler/pcb.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c scheduler/ready_queue.c -o $@

$(BUILD_DIR)/scheduler/pcb.o: scheduler/pcb.c scheduler/pcb.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c scheduler/pcb.c -o $@

style:
	$(FMT) shell/shell.h interpreter/interpreter.c interpreter/interpreter.h interpreter/interpreter_legacy_functions.c interpreter/interpreter_legacy_functions.h stats/stats.h shellmemory/shellmemory.c shellmemory/shellmemory.h shellmemory/codestore.c shellmemory/codestore.h log/log.c log/log.h scheduler/scheduler.c scheduler/scheduler.h scheduler/ready_queue.c scheduler/ready_queue.h scheduler/pcb.c scheduler/pcb.h main.cpp shellmemory/page.c shellmemory/page.h shellmemory/page.c

clean: 
	$(RM) -r mysh $(BUILD_DIR) *~ *.o shell/*.o interpreter/*.o shellmemory/*.o log/*.o scheduler/*.o

CC=gcc
framesize ?= 333
varmemsize ?= 1000
CFLAGS+= -DFRAMESIZE=$(framesize)
CFLAGS+= -DVARMEMSIZE=$(varmemsize)
FMT=indent

# Object files
# Object files
OBJS = main.o shell/shell.o interpreter/interpreter.o shellmemory/shellmemory.o log/log.o scheduler/scheduler.o scheduler/ready_queue.o scheduler/pcb.o shellmemory/codestore.o shellmemory/page.o

# Header dependencies
DEPS = shell/shell.h interpreter/interpreter.h shellmemory/shellmemory.h shellmemory/codestore.h log/log.h scheduler/scheduler.h scheduler/ready_queue.h scheduler/pcb.h shellmemory/page.h

mysh: $(OBJS)
	$(CC) $(CFLAGS) -o mysh $(OBJS)

main.o: main.c $(DEPS)
	$(CC) $(CFLAGS) -c main.c

shell/shell.o: shell/shell.c $(DEPS)
	$(CC) $(CFLAGS) -c shell/shell.c -o shell/shell.o

interpreter/interpreter.o: interpreter/interpreter.c $(DEPS)
	$(CC) $(CFLAGS) -c interpreter/interpreter.c -o interpreter/interpreter.o

shellmemory/shellmemory.o: shellmemory/shellmemory.c $(DEPS)
	$(CC) $(CFLAGS) -c shellmemory/shellmemory.c -o shellmemory/shellmemory.o

shellmemory/codestore.o: shellmemory/codestore.c shellmemory/codestore.h log/log.h
	$(CC) $(CFLAGS) -c shellmemory/codestore.c -o shellmemory/codestore.o

shellmemory/page.o: shellmemory/page.c shellmemory/page.h log/log.h scheduler/pcb.h
	$(CC) $(CFLAGS) -c shellmemory/page.c -o shellmemory/page.o

log/log.o: log/log.c log/log.h
	$(CC) $(CFLAGS) -c log/log.c -o log/log.o

scheduler/scheduler.o: scheduler/scheduler.c scheduler/scheduler.h scheduler/ready_queue.h scheduler/pcb.h
	$(CC) $(CFLAGS) -c scheduler/scheduler.c -o scheduler/scheduler.o

scheduler/ready_queue.o: scheduler/ready_queue.c scheduler/ready_queue.h scheduler/pcb.h
	$(CC) $(CFLAGS) -c scheduler/ready_queue.c -o scheduler/ready_queue.o

scheduler/pcb.o: scheduler/pcb.c scheduler/pcb.h
	$(CC) $(CFLAGS) -c scheduler/pcb.c -o scheduler/pcb.o

style:
	$(FMT) shell/shell.c shell/shell.h interpreter/interpreter.c interpreter/interpreter.h shellmemory/shellmemory.c shellmemory/shellmemory.h shellmemory/codestore.c shellmemory/codestore.h log/log.c log/log.h scheduler/scheduler.c scheduler/scheduler.h scheduler/ready_queue.c scheduler/ready_queue.h scheduler/pcb.c scheduler/pcb.h main.c shellmemory/page.c shellmemory/page.h shellmemory/page.c

clean: 
	$(RM) mysh; $(RM) *.o; $(RM) *~ ; $(RM) shell/*.o interpreter/*.o shellmemory/*.o log/*.o scheduler/*.o


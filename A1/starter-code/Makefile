CC=gcc
CFLAGS=
FMT=indent

# Object files
OBJS = main.o shell.o interpreter.o shellmemory.o log.o

# Header dependencies
DEPS = shell.h interpreter.h shellmemory.h log.h

mysh: $(OBJS)
	$(CC) $(CFLAGS) -o mysh $(OBJS)

main.o: main.c $(DEPS)
	$(CC) $(CFLAGS) -c main.c

shell.o: shell.c $(DEPS)
	$(CC) $(CFLAGS) -c shell.c

interpreter.o: interpreter.c $(DEPS)
	$(CC) $(CFLAGS) -c interpreter.c

shellmemory.o: shellmemory.c $(DEPS)
	$(CC) $(CFLAGS) -c shellmemory.c

log.o: log.c log.h
	$(CC) $(CFLAGS) -c log.c

style:
	$(FMT) shell.c shell.h interpreter.c interpreter.h shellmemory.c shellmemory.h log.c log.h main.c

clean: 
	$(RM) mysh; $(RM) *.o; $(RM) *~


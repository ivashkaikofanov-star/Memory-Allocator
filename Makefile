CC = gcc
CFLAGS = -Iheaders -Wall -Wextra -std=c11
LDFLAGS =

MAIN_SRC = src/main.c src/allocator.c src/boundary_tags.c src/list.c
CLI_SRC = src/cli.c src/allocator.c src/boundary_tags.c

.PHONY: all cli run cli_run clean

all: main.exe

cli: cli.exe

main.exe: $(MAIN_SRC)
	$(CC) $(CFLAGS) -o $@ $(MAIN_SRC) $(LDFLAGS)

cli.exe: $(CLI_SRC)
	$(CC) $(CFLAGS) -o $@ $(CLI_SRC) $(LDFLAGS)

run: main.exe
	./main.exe 5000 first commands_sample.txt

cli_run: cli.exe
	./cli.exe

clean:
	del /Q *.exe 2>NUL
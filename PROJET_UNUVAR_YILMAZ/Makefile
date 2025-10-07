# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g

# Shared source files (used by all executables)
SRC = \
  addressing.c \
  cpu.c \
  execution.c \
  hashmap.c \
  memory.c \
  parser.c

OBJ = $(SRC:.c=.o)

# List of all main files
MAINS = \
  main.c \
  main_code.c \
  main_exec_test.c \
  main_find_strategy.c \
  main_instr.c \
  main_parse.c \
  main_resolve.c \
  main4.c

# Create a list of executables from the main file names (e.g. main_exec_test → main_exec_test.out)
EXE = $(MAINS:.c=.out)

# Default target: build all executables
all: $(EXE)

# Pattern rule to build each executable
%.out: %.c $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ 

# Rule to build object files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean rule
clean:
	rm -f *.o *.out

.PHONY: all clean

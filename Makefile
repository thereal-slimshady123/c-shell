# Simple project Makefile for the shell
CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Iinclude

# Source and binary directories
SRCDIR := src
BINDIR := bin

# The name of the final executable
TARGET_NAME := shell

# Get the list of all C source files (excluding test.c)
SRC := $(filter-out $(SRCDIR)/test.c,$(wildcard $(SRCDIR)/*.c))

# Create a corresponding list of object files
OBJ := $(patsubst $(SRCDIR)/%.c,$(BINDIR)/%.o,$(SRC))

# Determine the executable extension based on the OS
UNAME_S := $(shell uname -s 2>/dev/null || echo Unknown)
ifeq ($(OS),Windows_NT)
    EXE := .exe
else
    ifeq ($(findstring MINGW,$(UNAME_S)),MINGW)
        EXE := .exe
    else
        EXE :=
    endif
endif

# The final executable path
TARGET := $(BINDIR)/$(TARGET_NAME)$(EXE)

# Default target: compile and link everything
all: prep $(TARGET)

# Create the bin directory if it doesn't exist
prep:
	@mkdir -p $(BINDIR)

# Rule to compile each C file into an object file
$(BINDIR)/%.o: $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# Rule to link all object files into the final executable
$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $^ -o $@

# Rule to clean up compiled files
clean:
	rm -f $(BINDIR)/*.o $(TARGET)

.PHONY: all prep clean

# Makefile for DFA-based lexical analyzer
# Build with: make
# Test with: make test
# Clean with: make clean

CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -O2
SRCDIR = src
TESTDIR = tests
OUTDIR = out

# Source files
SOURCES = $(SRCDIR)/main.c $(SRCDIR)/lexer.c
HEADERS = $(SRCDIR)/lexer.h
TARGET = lexer

# Test files
TEST_SOURCES = $(wildcard $(TESTDIR)/*.c)
TEST_GOLDS = $(wildcard $(TESTDIR)/*.gold)
TEST_OUTPUTS = $(patsubst $(TESTDIR)/%.c,$(OUTDIR)/%.out,$(TEST_SOURCES))

.PHONY: all test clean

# Default target
all: $(TARGET)

# Build the lexer executable
$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCES)

# Create output directory
$(OUTDIR):
	mkdir -p $(OUTDIR)

# Run tests
test: $(TARGET) $(OUTDIR) $(TEST_OUTPUTS)
	@echo "All tests passed!"

# Pattern rule for running individual tests
$(OUTDIR)/%.out: $(TESTDIR)/%.c $(TESTDIR)/%.gold $(TARGET)
	@echo "Testing $*..."
	./$(TARGET) $< > $@
	@if diff -u $(TESTDIR)/$*.gold $@ > $(OUTDIR)/$*.diff; then \
		echo "  PASS: $*"; \
		rm -f $(OUTDIR)/$*.diff; \
	else \
		echo "  FAIL: $* (see $(OUTDIR)/$*.diff for details)"; \
		cat $(OUTDIR)/$*.diff; \
		exit 1; \
	fi

# Clean build artifacts
clean:
	rm -f $(TARGET)
	rm -rf $(OUTDIR)

# Additional convenience targets
rebuild: clean all

# Show compiler and flags info
info:
	@echo "Compiler: $(CC)"
	@echo "Flags: $(CFLAGS)"
	@echo "Sources: $(SOURCES)"
	@echo "Target: $(TARGET)"
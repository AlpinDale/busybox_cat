# Makefile for standalone busybox cat
#
# This is a self-contained implementation of the BusyBox cat utility.
#
# Usage:
#   make        - Build the cat binary
#   make clean  - Remove build artifacts
#   make install - Install to /usr/local/bin (requires sudo)
#   make test   - Run basic tests

CC ?= gcc
CFLAGS ?= -Wall -Wextra -O2
LDFLAGS ?=

# Source files
SRCDIR = src
SRCS = $(SRCDIR)/cat.c $(SRCDIR)/libbb.c
OBJS = $(SRCS:.c=.o)

# Target binary
TARGET = cat

# Default target
all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

$(SRCDIR)/%.o: $(SRCDIR)/%.c $(SRCDIR)/libbb.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(TARGET) $(OBJS)

install: $(TARGET)
	install -m 755 $(TARGET) /usr/local/bin/busybox-cat

uninstall:
	rm -f /usr/local/bin/busybox-cat

# Run basic tests
test: $(TARGET)
	@echo "=== Running basic tests ==="
	@echo "Test 1: cat --help (should show usage or work)"
	-./$(TARGET) --help 2>&1 || true
	@echo ""
	@echo "Test 2: Echo and pipe through cat"
	@echo "Hello, World!" | ./$(TARGET)
	@echo ""
	@echo "Test 3: cat this Makefile (first 5 lines)"
	@head -5 Makefile | ./$(TARGET)
	@echo ""
	@echo "Test 4: cat -n (numbered lines)"
	@echo -e "line1\nline2\nline3" | ./$(TARGET) -n
	@echo ""
	@echo "Test 5: cat -b (number non-blank lines)"
	@echo -e "line1\n\nline3" | ./$(TARGET) -b
	@echo ""
	@echo "Test 6: cat with non-printable chars (-v)"
	@printf "Hello\tWorld\x01\n" | ./$(TARGET) -v
	@echo ""
	@echo "=== All tests completed ==="

.PHONY: all clean install uninstall test

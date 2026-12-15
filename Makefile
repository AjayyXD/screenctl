# screenctl - Makefile
#
#   make                build to build/screenctl
#   sudo make install   install to /usr/local/bin/screenctl (mode 755)
#   make clean          remove build/
#   sudo make uninstall remove the installed binary
#
# Same result as the old one-liner:
#   gcc -O2 -o screenctl screenctl.c && sudo install -m755 screenctl /usr/local/bin/

CC       ?= gcc
CFLAGS   ?= -O2 -Wall
CPPFLAGS += -Iinclude
LDFLAGS  ?=

PREFIX   ?= /usr/local
BINDIR   ?= $(PREFIX)/bin
DESTDIR  ?=

TARGET   := screenctl
BUILDDIR := build
SRCS     := $(wildcard src/*.c)
OBJS     := $(SRCS:src/%.c=$(BUILDDIR)/%.o)
DEPS     := $(OBJS:.o=.d)

.PHONY: all install uninstall clean

all: $(BUILDDIR)/$(TARGET)

$(BUILDDIR)/$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(OBJS)

# -MMD -MP: header changes trigger a rebuild of the files that include them
$(BUILDDIR)/%.o: src/%.c | $(BUILDDIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c -o $@ $<

$(BUILDDIR):
	mkdir -p $(BUILDDIR)

install: $(BUILDDIR)/$(TARGET)
	install -d $(DESTDIR)$(BINDIR)
	install -m755 $(BUILDDIR)/$(TARGET) $(DESTDIR)$(BINDIR)/$(TARGET)

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/$(TARGET)

clean:
	rm -f $(BUILDDIR)/*.o $(BUILDDIR)/*.d $(BUILDDIR)/$(TARGET)

-include $(DEPS)

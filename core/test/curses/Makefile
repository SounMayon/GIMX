
BINS = curses_test
ifneq ($(OS),Windows_NT)
OUT=$(BINS)
else
OUT=gimx.exe
endif

CFLAGS = -Wall -Wextra -Werror -g -O0
CPPFLAGS = -DSDL_MAIN_HANDLED -I../../../shared -I../..
CPPFLAGS += $(shell sdl2-config --cflags)
CPPFLAGS := $(filter-out -Dmain=SDL_main,$(CPPFLAGS))
ifneq ($(PDCURSES),1)
NCURSES_CFLAGS = $(shell if command -v ncursesw5-config >/dev/null 2>&1; then ncursesw5-config --cflags; elif command -v ncursesw6-config >/dev/null 2>&1; then ncursesw6-config --cflags; else pkg-config --cflags ncursesw; fi)
CPPFLAGS += $(NCURSES_CFLAGS)
endif

LDFLAGS = -L../../../shared/gimxcontroller -L../../../shared/gimxtime -L../../../shared/gimxfile
LDLIBS = -lgimxcontroller -lgimxtime -lgimxfile -lintl

ifneq ($(PDCURSES),1)
LDLIBS += -lncursesw
else
CFLAGS += -DPDCURSES
LDLIBS += -lpdcursesw
endif

OBJECTS = display_test.o stats_test.o

all: $(BINS)

display_test.o: ../../display.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

stats_test.o: ../../stats.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

curses_test: $(OBJECTS)

clean:
	$(RM) $(OBJECTS) $(BINS)

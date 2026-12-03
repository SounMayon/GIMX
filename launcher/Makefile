.DEFAULT_GOAL := all
include ../Makedefs

ifneq ($(OS),Windows_NT)
prefix=$(DESTDIR)/usr
bindir=$(prefix)/bin
endif

NAME=$(shell basename "$(shell pwd)")

ifeq ($(OS),Windows_NT)
LDFLAGS += -mwindows
endif

ifeq ($(OS),Windows_NT)
CPPFLAGS += `sdl2-config --cflags`
endif
CPPFLAGS += $(WX_CXXFLAGS) -Winvalid-pch -include wx_pch.h -DWX_PRECOMP -Wno-cast-function-type -Wno-deprecated-copy -Wno-ignored-qualifiers

LDLIBS += $(WX_LIBS) -lstdc++

LDLIBS += $(GIMXCONFIGEDITOR_LDLIBS) $(GIMXUPDATER_LDLIBS) $(GIMXCONFIGUPDATER_LDLIBS) $(GIMXHID_LDLIBS) $(GIMXGPP_LDLIBS) $(GIMXSERIAL_LDLIBS)

LDFLAGS += $(GIMXCONFIGEDITOR_LDFLAGS) $(GIMXUPDATER_LDFLAGS) $(GIMXCONFIGUPDATER_LDFLAGS) $(GIMXHID_LDFLAGS) $(GIMXGPP_LDFLAGS) $(GIMXSERIAL_LDFLAGS)

ifeq ($(OS),Windows_NT)
LDLIBS += $(GIMXUSB_LDLIBS) -lws2_32 -ldwmapi
LDFLAGS += $(GIMXUSB_LDFLAGS)
endif

OBJECTS := $(patsubst %.cpp,%.o,$(wildcard *.cpp))

THEME_OBJECT = gimx_theme.o
OBJECTS += $(THEME_OBJECT)

gimx_theme.o: ../shared/gimxtheme/gimx_theme.cpp ../shared/gimxtheme/gimx_theme.h
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c ../shared/gimxtheme/gimx_theme.cpp -o $@
THEMED_CHOICE_OBJECT = gimx_themed_choice.o
OBJECTS += $(THEMED_CHOICE_OBJECT)

gimx_themed_choice.o: ../shared/gimxtheme/gimx_themed_choice.cpp ../shared/gimxtheme/gimx_themed_choice.h
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c ../shared/gimxtheme/gimx_themed_choice.cpp -o $@

# THEMED_BUTTON_OBJECT = gimx_themed_button.o
# OBJECTS += $(THEMED_BUTTON_OBJECT)

# gimx_themed_button.o: ../shared/gimxtheme/gimx_themed_button.cpp ../shared/gimxtheme/gimx_themed_button.h
	# $(CXX) $(CPPFLAGS) $(CXXFLAGS) -c ../shared/gimxtheme/gimx_themed_button.cpp -o $@

OUT = gimx-$(NAME)

ifeq ($(OS),Windows_NT)
ifneq ($(wildcard ../../Dependencies/wxWidgets-3.3.4/bin/wx-config-gimx),)
WX_CONFIG ?= ../../Dependencies/wxWidgets-3.3.4/bin/wx-config-gimx
else
WX_CONFIG ?= wx-config
endif
else
WX_CONFIG ?= wx-config
endif

WX_PREFIX := $(shell "$(WX_CONFIG)" --prefix)
WX_CXXFLAGS := $(shell "$(WX_CONFIG)" --cflags)
WX_LIBS := $(shell "$(WX_CONFIG)" --libs)

ifneq ($(OS),Windows_NT)
GTK_CXXFLAGS := $(shell pkg-config --cflags gtk+-3.0)
GTK_LIBS := $(shell pkg-config --libs gtk+-3.0)
CPPFLAGS += $(GTK_CXXFLAGS)
LDLIBS += $(GTK_LIBS)
endif

ifneq ($(OS),Windows_NT)
BINS = $(OUT)
else
OBJECTS += $(NAME)_resources.o
endif

all: $(OUT)

$(OUT): $(OBJECTS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJECTS) $(LDLIBS)

ifeq ($(OS),Windows_NT)

WX_VERSION := $(shell "$(WX_CONFIG)" --version | cut -d. -f1,2)
WX_RC_INCLUDE := $(shell cygpath -u "$(WX_PREFIX)")/include/wx-$(WX_VERSION)

$(NAME).rc: ;

$(NAME)_resources.o: $(NAME).rc
	windres -I"$(WX_RC_INCLUDE)" $< -o $@
	
LDLIBS += -lwx_mswu_adv-$(WX_VERSION)

endif

clean:
	$(RM) $(OBJECTS) $(OUT) $(NAME).rc.o

.PHONY: clean

ifneq ($(OS),Windows_NT)
install: all
	mkdir -p $(prefix)
	mkdir -p $(bindir)
	mkdir -p $(prefix)/share/applications
	mkdir -p $(prefix)/share/pixmaps
	for i in $(BINS); do cp $$i $(bindir)/; done
	cp gimx-$(NAME).desktop $(prefix)/share/applications
	cp gimx-$(NAME).png $(prefix)/share/pixmaps

uninstall:
	-$(RM) $(prefix)/share/pixmaps/gimx-$(NAME).png
	-$(RM) $(prefix)/share/applications/gimx-$(NAME).desktop
	-for i in $(BINS); do $(RM) $(bindir)/$$i; done
	-rmdir $(prefix)/share/pixmaps
	-rmdir $(prefix)/share/applications
	-rmdir $(bindir)
	-rmdir $(prefix)

really-clean: clean uninstall
endif

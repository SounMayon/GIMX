include ../Makedefs
.DEFAULT_GOAL := all

ifneq ($(OS),Windows_NT)
prefix=$(DESTDIR)/usr
bindir=$(prefix)/bin
sharedir=$(prefix)/share
endif

NAME=$(shell basename "$(shell pwd)")

ifeq ($(OS),Windows_NT)
ifneq ($(wildcard ../../Dependencies/wxWidgets-3.3.4/bin/wx-config-gimx),)
WX_CONFIG ?= ../../Dependencies/wxWidgets-3.3.4/bin/wx-config-gimx
else
WX_CONFIG ?= wx-config
endif
else
WX_CONFIG ?= wx-config
endif

WX_CXXFLAGS := $(shell "$(WX_CONFIG)" --cflags)
WX_LIBS := $(shell "$(WX_CONFIG)" --libs)

ifneq ($(OS),Windows_NT)
GTK_CXXFLAGS := $(shell pkg-config --cflags gtk+-3.0)
GTK_LIBS := $(shell pkg-config --libs gtk+-3.0)
CPPFLAGS += $(GTK_CXXFLAGS)
LDLIBS += $(GTK_LIBS)
endif
WX_PREFIX := $(shell "$(WX_CONFIG)" --prefix)
WX_VERSION := $(shell "$(WX_CONFIG)" --version | cut -d. -f1,2)

CPPFLAGS += $(WX_CXXFLAGS) -Winvalid-pch -include wx_pch.h -DWX_PRECOMP -Wno-cast-function-type -Wno-deprecated-copy -Wno-ignored-qualifiers
LDLIBS += $(WX_LIBS) -lstdc++

LDLIBS += $(GIMXTIME_LDLIBS)

LDFLAGS += $(GIMXTIME_LDFLAGS)

OBJECTS := $(patsubst %.cpp,%.o,$(wildcard *.cpp))
OBJECTS += gimx_theme.o gimx_themed_choice.o

gimx_theme.o: ../shared/gimxtheme/gimx_theme.cpp ../shared/gimxtheme/gimx_theme.h
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c ../shared/gimxtheme/gimx_theme.cpp -o $@

gimx_themed_choice.o: ../shared/gimxtheme/gimx_themed_choice.cpp ../shared/gimxtheme/gimx_themed_choice.h
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c ../shared/gimxtheme/gimx_themed_choice.cpp -o $@

OUT = gimx-$(NAME)

BINS = $(OUT)

ifeq ($(OS),Windows_NT)
OBJECTS += $(NAME)_resources.o
WX_VERSION := $(shell "$(WX_CONFIG)" --version | cut -d. -f1,2)
WX_RC_INCLUDE := $(shell cygpath -u "$(WX_PREFIX)")/include/wx-$(WX_VERSION)

$(NAME).rc: ;

$(NAME)_resources.o: $(NAME).rc
	windres -I"$(WX_RC_INCLUDE)" $< -o $@

endif

ifeq ($(OS),Windows_NT)
LDLIBS += -ldwmapi -lwx_mswu_adv-$(WX_VERSION)
endif

all: $(OUT)

$(OUT): $(OBJECTS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJECTS) $(LDLIBS)

clean:
	$(RM) $(OBJECTS) $(OUT) $(NAME)_resources.o

.PHONY: clean

ifneq ($(OS),Windows_NT)
install: all
	mkdir -p $(prefix)
	mkdir -p $(bindir)
	for i in $(BINS); do cp $$i $(bindir)/; done
	mkdir -p $(sharedir)/gimx/firmware
	for i in firmware/*; do cp $$i $(sharedir)/gimx/firmware; done

uninstall:
	-$(RM) $(sharedir)/gimx/firmware/*
	-rmdir $(sharedir)/gimx/firmware
	-rmdir $(sharedir)/gimx
	-rmdir $(sharedir)
	-for i in $(BINS); do $(RM) $(bindir)/$$i; done
	-rmdir $(bindir)
	-rmdir $(prefix)

really-clean: clean uninstall
endif

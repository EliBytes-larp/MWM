CXX := g++
CXXFLAGS ?= -std=c++17 -O2 -fno-exceptions -fno-rtti -Wall -Wextra -pedantic -fno-math-errno -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables
LDFLAGS ?= -Wl,--gc-sections -Wl,--as-needed -s
LDLIBS ?= -lX11 -lXrandr
USE_XFT ?= 1

ifeq ($(USE_XFT),1)
CPPFLAGS += -DUSE_XFT -I/usr/include/freetype2
LDLIBS += -lXft
endif

PREFIX ?= /usr/local
DATADIR ?= $(PREFIX)/share
DESTDIR ?=

TARGET := mwm

.PHONY: all build install uninstall clean

all: $(TARGET)

build: all

$(TARGET): mwm.o
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ mwm.o $(LDLIBS)

mwm.o: mwm.cpp config.hpp
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

install: $(TARGET)
	mkdir -p $(DESTDIR)$(PREFIX)/bin
	install -m755 $(TARGET) $(DESTDIR)$(PREFIX)/bin/mwm
	mkdir -p $(DESTDIR)$(DATADIR)/xsessions
	install -m644 mwm.desktop $(DESTDIR)$(DATADIR)/xsessions/mwm.desktop

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/mwm
	rm -f $(DESTDIR)$(DATADIR)/xsessions/mwm.desktop

clean:
	rm -f mwm.o $(TARGET)

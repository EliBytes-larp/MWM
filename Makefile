CXX      ?= g++
XFT_CFLAGS := $(shell pkg-config --cflags xft 2>/dev/null)
XFT_LIBS   := $(shell pkg-config --libs xft 2>/dev/null)
CXXFLAGS ?= -std=c++17 -Os -fno-exceptions -fno-rtti -Wall -Wextra -pedantic -fno-math-errno -ffunction-sections -fdata-sections -fno-asynchronous-unwind-tables -fno-unwind-tables -static-libgcc -static-libstdc++
CPPFLAGS ?=
CPPFLAGS += $(if $(XFT_CFLAGS),$(XFT_CFLAGS),-I/usr/include/freetype2)
LDLIBS   ?= -lX11 -lXrandr -lXext -Wl,--gc-sections -s -Wl,--as-needed
LDLIBS   += $(if $(XFT_LIBS),$(XFT_LIBS),-lXft)

PREFIX  ?= /usr/local
DESTDIR ?=

TARGET  := mwm
SRCS    := mwm.cpp
OBJS    := $(SRCS:.cpp=.o)
HDRS    := config.hpp

.PHONY: all build install uninstall clean

all: $(TARGET)

build: all

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS) $(LDLIBS)

%.o: %.cpp $(HDRS)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

install: $(TARGET)
	mkdir -p $(DESTDIR)$(PREFIX)/bin
	install -m755 $(TARGET) $(DESTDIR)$(PREFIX)/bin/mwm
	mkdir -p $(DESTDIR)/usr/share/xsessions
	install -m644 mwm.desktop $(DESTDIR)/usr/share/xsessions/mwm.desktop

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/mwm
	rm -f $(DESTDIR)/usr/share/xsessions/mwm.desktop

clean:
	rm -f $(OBJS) $(TARGET)

# Copyright (c) 2026 Hevake Lee <hevake@126.com>
#
# This file is part of washing_machine.
# Use of this source code is governed by the MIT license,
# see the LICENSE file in the project root for full license text.
#

.PHONY: all clean distclean FORCE

CXX = g++

EXE = washing_machine
OBJECTS = apps.o build_time.o
WM_LIB = ./wm/libwm.a

CXXFLAGS := -std=c++17 -I$(HOME)/.tbox/include/ -MMD -MP
LDFLAGS := -L$(HOME)/.tbox/lib/
DEPS = $(OBJECTS:.o=.d)

LIBS := \
	-ltbox_main \
	-ltbox_coroutine \
	-ltbox_terminal \
	-ltbox_network \
	-ltbox_websocket \
	-ltbox_http \
	-ltbox_crypto \
	-ltbox_flow \
	-ltbox_eventx \
	-ltbox_event \
	-ltbox_log \
	-ltbox_trace \
	-ltbox_util \
	-ltbox_base \
	-lz \
	-lpthread \
	-ldl

all: $(EXE)

$(WM_LIB): FORCE
	$(MAKE) -C wm libwm.a

FORCE:

$(EXE) : $(OBJECTS) $(WM_LIB)
	$(CXX) -o $@ $^ $(LDFLAGS) $(LIBS)

%.o : %.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

#! 每次 make 都重新编译，保证 __DATE__/__TIME__ 为真实构建时间
build_time.o : build_time.cpp FORCE
	$(CXX) $(CXXFLAGS) -c -o $@ $<

-include $(DEPS)

clean:
	rm -f $(OBJECTS) $(DEPS)

distclean: clean
	$(MAKE) -C wm distclean
	rm -f $(EXE)
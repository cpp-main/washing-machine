# Copyright (c) 2026 Hevake Lee <hevake@126.com>
#
# This file is part of washing_machine.
# Use of this source code is governed by the MIT license,
# see the LICENSE file in the project root for full license text.
#

.PHONY: clean distclean

CXX ?= g++
AR  ?= ar

LIB_NAME = wm
STATIC_LIB = lib$(LIB_NAME).a

OBJECTS = \
	app.o \
	misc/create.o \
	sub_module.o \
	misc/config_impl.o \
	misc/recorder_impl.o \
	database/database_impl.o \
	database/settings_impl.o \
	http/http_service_impl.o \
	http/home_page.o \
	common/types.o \
	common/fault_code.o \
	common/display_name.o \
	common/util.o \
	hmi/hmi_impl.o \
	hmi/hmi_impl_shell.o \
	hmi/web_page.o \
	spine/spine_impl.o \
	spine/spine_impl_shell.o \
	spine/spine_page.o \
	spine/spine_web.o \
	brain/brain_impl.o \
	brain/brain_impl_event.o \
	brain/brain_impl_sm.o \
	brain/brain_impl_shell.o \
	brain/event_id.o \
	brain/event_action.o \
	brain/actions/step_action.o \
	brain/actions/fill_action.o \
	brain/actions/drain_action.o \
	brain/actions/soak_action.o \
	brain/actions/motor_action.o \
	brain/actions/wash_action.o \
	brain/actions/spin_action.o \
	brain/actions/wash_program_action.o \

CXXFLAGS := -std=c++17 -I. -I$(HOME)/.tbox/include/ -fPIC -MMD -MP -DMODULE_ID='"wash"'
DEPS = $(OBJECTS:.o=.d)

all: $(STATIC_LIB)

$(STATIC_LIB) : $(OBJECTS)
	$(AR) rc $@ $^

%.o : %.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

-include $(DEPS)

clean:
	rm -f $(OBJECTS) $(DEPS)

distclean: clean
	rm -f $(STATIC_LIB)
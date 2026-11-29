# pi-sysmon build
#
#   make              debug build (default)
#   make release      optimized build
#   make run          build and run
#   make clean        remove build output

SRCDIR := src
TARGET   := pi-sysmon
BUILD    ?= debug
BUILDDIR := build/$(BUILD)

CXX      ?= g++
CXXSTD   := -std=c++17
WARNINGS := -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion \
            -Wnull-dereference -Wdouble-promotion -Wformat=2
CXXFLAGS += $(CXXSTD) $(WARNINGS) -MMD -MP

ifeq ($(BUILD),release)
  CXXFLAGS += -O2 -DNDEBUG
else
  CXXFLAGS += -O0 -g3 -fsanitize=address,undefined -fno-omit-frame-pointer
  LDFLAGS  += -fsanitize=address,undefined
endif

SRCS := $(wildcard $(SRCDIR)/*.cpp)
OBJS := $(SRCS:$(SRCDIR)/%.cpp=$(BUILDDIR)/%.o)
DEPS := $(OBJS:.o=.d)
BIN  := $(BUILDDIR)/$(TARGET)

####$(info SRCS=[$(SRCS)] OBJS=[$(OBJS)] DEPS=[$(DEPS)]) 

.PHONY: all debug release run clean

all: $(BIN)

debug:
	$(MAKE) BUILD=debug

release:
	$(MAKE) BUILD=release

run: $(BIN)
	./$(BIN)

$(BIN): $(OBJS)
	$(CXX) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(BUILDDIR)/%.o: $(SRCDIR)/%.cpp | $(BUILDDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILDDIR):
	mkdir -p $@

clean:
	rm -rf build

-include $(DEPS)

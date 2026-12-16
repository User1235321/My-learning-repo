n ?= 1
CXX ?= g++
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
ifneq ($(words $(n)),1)
$(error n = 1..7)
endif
ifeq ($(filter 1 2 3 4 5 6 7,$(n)),)
$(error n = 1..7)
endif
SRC = Lab$(n)/src
OUT = build/Lab$(n)
FILES = $(wildcard $(SRC)/*.cpp $(SRC)/*.hpp)
PLOT_LIBS ?= -lmatplot -L/usr/local/lib/Matplot++ -L/usr/local/lib64/Matplot++ -lnodesoup
ifeq ($(n),6)
LDLIBS += -lnlopt
endif
ifeq ($(plots),1)
CPPFLAGS += -DPLOTS
LDLIBS += $(PLOT_LIBS)
endif

.PHONY: build run plots format check clean
build:
	@mkdir -p $(OUT)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 $(SRC)/*.cpp $(LDFLAGS) $(LDLIBS) -o $(OUT)/main

format:
	clang-format -i $(FILES)

run:
	@if command -v clang-format >/dev/null; then $(MAKE) format; fi
	$(MAKE) build
	@cd $(OUT) && trap 'rm -f main' EXIT && ./main

plots:
	$(MAKE) run plots=1

check:
	clang-format --dry-run --Werror $(FILES)
	$(MAKE) run

clean:
	rm -f build/Lab[1-7]/main

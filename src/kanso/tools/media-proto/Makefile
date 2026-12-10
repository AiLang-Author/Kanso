CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Werror

.PHONY: all clean measure

all: buffer_bench

buffer_bench: buffer_bench.c
	$(CXX) $(CXXFLAGS) -o $@ buffer_bench.c

clean:
	rm -f buffer_bench

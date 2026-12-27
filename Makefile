CXX      ?= g++
CXXFLAGS ?= -O3 -march=native -std=c++17 -Wall -Wextra
SRCS      = $(wildcard *.cpp) $(wildcard uci/*.cpp)

all: engine

engine: $(SRCS) $(wildcard *.h) $(wildcard uci/*.h)
	$(CXX) $(CXXFLAGS) -o $@ $(SRCS) -pthread

# Same engine, but every NNUE eval is checked against a full recompute (slow).
engine-check: $(SRCS) $(wildcard *.h) $(wildcard uci/*.h)
	$(CXX) $(CXXFLAGS) -DNNUE_CHECK -o $@ $(SRCS) -pthread

clean:
	rm -f engine engine-check

.PHONY: all clean

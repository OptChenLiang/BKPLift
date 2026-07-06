# BKPLift — exact sequential lifting on binary knapsack set
CXX = g++
CXXFLAGS = -Wall -Wextra -O2 -std=c++11 -Iinclude -fPIC
LDFLAGS = -shared
LIBS = -lm
RPATH = -Wl,-rpath,'$$ORIGIN'

REDUCTION ?= 1
ifeq ($(REDUCTION),1)
  CXXFLAGS += -DBKPLIFT_ENABLE_REDUCTION
endif

SRC = src/BKPLift.cpp
HDR = include/BKPLift.h
LIB = libbkplift.so
OBJ = BKPLift.o

.PHONY: all test examples example install clean

all: $(LIB)

$(LIB): $(OBJ)
	$(CXX) $(LDFLAGS) -o $@ $^ $(LIBS)

$(OBJ): $(SRC) $(HDR)
	$(CXX) $(CXXFLAGS) -c $(SRC) -o $@

test_bkplift: tests/test_bkplift.cpp $(LIB)
	$(CXX) $(CXXFLAGS) tests/test_bkplift.cpp -L. -lbkplift $(RPATH) -o $@ $(LIBS)

example: examples/example.cpp $(LIB)
	$(CXX) $(CXXFLAGS) examples/example.cpp -L. -lbkplift $(RPATH) -o $@ $(LIBS)

examples: example

test: test_bkplift
	./test_bkplift

install: $(LIB) $(HDR)
	install -d $(DESTDIR)$(PREFIX)/lib $(DESTDIR)$(PREFIX)/include
	install -m 755 $(LIB) $(DESTDIR)$(PREFIX)/lib/
	install -m 644 $(HDR) $(DESTDIR)$(PREFIX)/include/

clean:
	rm -f $(OBJ) $(LIB) test_bkplift example

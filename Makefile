# BKPLift — static library, examples, and tests (no CMake)
CXX = g++
CXXFLAGS = -Wall -Wextra -O2 -std=c++11 -Iinclude
LIBS = -lm

REDUCTION ?= 1
ifeq ($(REDUCTION),1)
  CXXFLAGS += -DBKPLIFT_ENABLE_REDUCTION
endif

SRC = src/BKPLift.cpp
HDR = include/BKPLift.h
LIB = libbkplift.a
OBJ = BKPLift.o

$(LIB): $(OBJ)
	ar rcs $@ $^

$(OBJ): $(SRC) $(HDR)
	$(CXX) $(CXXFLAGS) -c $(SRC) -o $@

test_bkplift: tests/test_bkplift.cpp $(LIB)
	$(CXX) $(CXXFLAGS) tests/test_bkplift.cpp $(LIB) -o $@ $(LIBS)

example: examples/example.cpp $(LIB)
	$(CXX) $(CXXFLAGS) examples/example.cpp $(LIB) -o $@ $(LIBS)

examples: example

test: test_bkplift
	./test_bkplift

install: $(LIB) $(HDR)
	install -d $(DESTDIR)$(PREFIX)/lib $(DESTDIR)$(PREFIX)/include
	install -m 644 $(LIB) $(DESTDIR)$(PREFIX)/lib/
	install -m 644 $(HDR) $(DESTDIR)$(PREFIX)/include/

clean:
	rm -f $(OBJ) $(LIB) test_bkplift example

.PHONY: examples test install clean

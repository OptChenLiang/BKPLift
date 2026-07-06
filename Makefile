# BKPLift — static library, examples, and tests (no CMake)
CXX = g++
CC = gcc
CXXFLAGS = -Wall -Wextra -O2 -std=c++11 -Iinclude
CFLAGS = -Wall -Wextra -O2 -Iinclude
LIBS = -lm

REDUCTION ?= 1
ifeq ($(REDUCTION),1)
  CXXFLAGS += -DBKPLIFT_ENABLE_REDUCTION
  CFLAGS += -DBKPLIFT_ENABLE_REDUCTION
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

example_basic: examples/example_basic.cpp $(LIB)
	$(CXX) $(CXXFLAGS) examples/example_basic.cpp $(LIB) -o $@ $(LIBS)

example_separate: examples/example_separate.cpp $(LIB)
	$(CXX) $(CXXFLAGS) examples/example_separate.cpp $(LIB) -o $@ $(LIBS)

example_c_api: examples/example_c_api.c $(LIB)
	$(CC) $(CFLAGS) examples/example_c_api.c $(LIB) -o $@ $(LIBS) -lstdc++

examples: example_basic example_separate example_c_api

test: test_bkplift
	./test_bkplift

install: $(LIB) $(HDR)
	install -d $(DESTDIR)$(PREFIX)/lib $(DESTDIR)$(PREFIX)/include
	install -m 644 $(LIB) $(DESTDIR)$(PREFIX)/lib/
	install -m 644 $(HDR) $(DESTDIR)$(PREFIX)/include/

clean:
	rm -f $(OBJ) $(LIB) test_bkplift example_basic example_separate example_c_api

.PHONY: examples test install clean

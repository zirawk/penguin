CXX      ?= g++
CC       ?= gcc
CXXFLAGS ?= -std=c++20 -Wall -Wextra -O2
CFLAGS   ?= -O2
LDFLAGS  ?=
TARGET   ?= penguin

SQLITE_SRC  := sqlite/sqlite3.c
SQLITE_OBJ  := sqlite/sqlite3.o
SQLITE_DEFS := -DSQLITE_THREADSAFE=0

SRCS := $(wildcard *.cpp) $(wildcard native/*.cpp)
OBJS := $(SRCS:.cpp=.o)
DEPS := $(OBJS:.o=.d)

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS) $(SQLITE_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(SQLITE_OBJ): $(SQLITE_SRC)
	$(CC) $(CFLAGS) $(SQLITE_DEFS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(DEPS) $(SQLITE_OBJ) $(TARGET)

-include $(DEPS)

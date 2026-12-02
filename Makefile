CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
TARGET   = kamus
SRC      = src/main.cpp
HEADERS  = src/RedBlackTree.hpp src/Kamus.hpp src/Gimmick.hpp

ifeq ($(OS),Windows_NT)
LDLIBS = -lshell32
endif

all: $(TARGET)

$(TARGET): $(SRC) $(HEADERS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC) $(LDLIBS)

run: all
	./$(TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe

.PHONY: all run clean
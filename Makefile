CXX = g++
CXXFLAGS = -std=c++17
CPPFLAGS = -I include

SOURCES = main.cpp $(wildcard src/*.cpp src/Ability/*.cpp src/Status/*.cpp)
HEADERS = $(wildcard include/*.h include/*.tpp include/Ability/*.h include/Status/*.h)

ifeq ($(OS),Windows_NT)
TARGET = game.exe
REMOVE = del /Q
else
TARGET = game
REMOVE = rm -f
endif

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SOURCES) $(LDFLAGS) -o $(TARGET)

clean:
	$(REMOVE) $(TARGET)

.PHONY: all clean

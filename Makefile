CXX = g++
CXXFLAGS = -Wall -std=c++17 -Iinclude -I/opt/homebrew/include
LDFLAGS = -L/opt/homebrew/lib -lraylib

SRC_DIR = src
BIN_DIR = bin

SRCS = $(SRC_DIR)/main.cpp \
       $(SRC_DIR)/simulation/Grid.cpp \
       $(SRC_DIR)/simulation/Elements.cpp \
       $(SRC_DIR)/simulation/Reaction.cpp \
       $(SRC_DIR)/entities/Player.cpp \
       $(SRC_DIR)/entities/Projectile.cpp

OBJ = $(SRCS:.cpp=.o)
TARGET = $(BIN_DIR)/atla_sim

all: $(TARGET)

$(TARGET): $(OBJ)
	@mkdir -p $(BIN_DIR)
	$(CXX) $(OBJ) -o $(TARGET) $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)

run: all
	./$(TARGET)

.PHONY: all clean run

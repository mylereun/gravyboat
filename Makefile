CXX        := g++
CXXSTD     := -std=c++23
COMMON_INC := -Iinclude
WARN_FLAGS := -Wall -Wextra

CXXFLAGS   := $(CXXSTD) -O3 -march=native $(WARN_FLAGS) $(COMMON_INC) -MMD -MP
TEST_FLAGS := $(CXXSTD) $(WARN_FLAGS) -Wpedantic -g $(COMMON_INC)
PERFT_FLAGS := $(CXXSTD) -O2 $(WARN_FLAGS) -Wpedantic -g $(COMMON_INC)

TARGET     := engine
SRCS       := $(wildcard src/*.cpp)
OBJS       := $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $(TARGET)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

test:
	@mkdir -p build
	$(CXX) $(TEST_FLAGS) tests/test_position.cpp src/position.cpp -o build/test_position
	$(CXX) $(TEST_FLAGS) tests/test_attacks.cpp -o build/test_attacks
	$(CXX) $(PERFT_FLAGS) tests/test_perft.cpp src/position.cpp src/movegen.cpp -o build/test_perft
	$(CXX) $(TEST_FLAGS) tests/test_magics.cpp -o build/test_magics
	./build/test_position
	./build/test_attacks
	./build/test_perft
	./build/test_magics

clean:
	rm -f $(OBJS) $(OBJS:.o=.d) $(TARGET)
	rm -rf build

.PHONY: all run test clean

-include $(OBJS:.o=.d)


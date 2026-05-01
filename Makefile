# ============================================================
#  NetScout – Makefile
#  Targets: all, test, clean, format (requires clang-format)
# ============================================================

CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O2 -pthread \
            -Iinclude
LDFLAGS  := -pthread

# Source files (exclude main for test build)
SRCS     := src/Scanner.cpp src/Logger.cpp src/ServiceDB.cpp \
            src/CLI.cpp     src/Formatter.cpp
MAIN_SRC := src/main.cpp
TEST_SRC := tests/test_scanner.cpp

TARGET   := netscout
TEST_BIN := netscout_tests

.PHONY: all test clean format check dirs

all: dirs $(TARGET)

# ---- Main binary ----
$(TARGET): $(SRCS) $(MAIN_SRC)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)
	@echo "  Built: $(TARGET)"

# ---- Test binary ----
$(TEST_BIN): $(SRCS) $(TEST_SRC)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)
	@echo "  Built: $(TEST_BIN)"

test: $(TEST_BIN)
	@echo ""
	./$(TEST_BIN)

# ---- Code formatting ----
format:
	clang-format -i include/*.h src/*.cpp tests/*.cpp

# ---- Static analysis (requires cppcheck) ----
check:
	cppcheck --enable=all --std=c++17 -Iinclude src/ 2>&1

# ---- Ensure log dir exists ----
dirs:
	@mkdir -p logs

clean:
	rm -f $(TARGET) $(TEST_BIN)
	rm -f logs/*.log

# ---- Debug build ----
debug: CXXFLAGS += -g -DDEBUG -O0 -fsanitize=address,undefined
debug: LDFLAGS  += -fsanitize=address,undefined
debug: dirs $(TARGET)

# ---- Show help ----
help:
	@echo ""
	@echo "  make          Build netscout binary"
	@echo "  make test     Build and run test suite"
	@echo "  make debug    Build with AddressSanitizer"
	@echo "  make format   Auto-format source files"
	@echo "  make check    Static analysis via cppcheck"
	@echo "  make clean    Remove binaries and logs"
	@echo ""

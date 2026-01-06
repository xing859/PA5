# Makefile for COOL Code Generator

CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -g -O2

# 源文件
SRCS = cgen.cc cgen_main.cc
OBJS = $(SRCS:.cc=.o)

# 目标程序
TARGET = cgen

# 测试文件
TEST_DIR = tests
TEST_FILES = $(wildcard $(TEST_DIR)/*.cl)
OUTPUT_DIR = output

# 默认目标
all: $(TARGET)

# 链接
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS)

# 编译规则
%.o: %.cc cgen.h emit.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

# 创建输出目录
$(OUTPUT_DIR):
	mkdir -p $(OUTPUT_DIR)

# 运行所有测试
test: $(TARGET) $(OUTPUT_DIR)
	@echo "Running all tests..."
	@for file in $(TEST_FILES); do \
		echo "Testing $$file..."; \
		./$(TARGET) $$file > $(OUTPUT_DIR)/$$(basename $$file .cl).s 2>&1; \
		if [ $$? -eq 0 ]; then \
			echo "  [OK]"; \
		else \
			echo "  [FAILED]"; \
		fi; \
	done
	@echo "All tests completed."

# 运行单个测试
test-hello: $(TARGET) $(OUTPUT_DIR)
	./$(TARGET) $(TEST_DIR)/hello.cl > $(OUTPUT_DIR)/hello.s
	@echo "Output written to $(OUTPUT_DIR)/hello.s"

test-arith: $(TARGET) $(OUTPUT_DIR)
	./$(TARGET) $(TEST_DIR)/arith.cl > $(OUTPUT_DIR)/arith.s
	@echo "Output written to $(OUTPUT_DIR)/arith.s"

test-fib: $(TARGET) $(OUTPUT_DIR)
	./$(TARGET) $(TEST_DIR)/fib.cl > $(OUTPUT_DIR)/fib.s
	@echo "Output written to $(OUTPUT_DIR)/fib.s"

# 使用 SPIM 运行
run-%: $(OUTPUT_DIR)/%.s
	spim -file $<

# 清理
clean:
	rm -f $(OBJS) $(TARGET)
	rm -rf $(OUTPUT_DIR)

# 清理并重新编译
rebuild: clean all

# 调试模式编译
debug: CXXFLAGS += -DDEBUG -g3 -O0
debug: rebuild

# 显示帮助
help:
	@echo "COOL Code Generator Makefile"
	@echo ""
	@echo "Targets:"
	@echo "  all        - Build the code generator (default)"
	@echo "  test       - Run all tests"
	@echo "  test-hello - Run hello world test"
	@echo "  test-arith - Run arithmetic test"
	@echo "  test-fib   - Run fibonacci test"
	@echo "  clean      - Remove build files"
	@echo "  rebuild    - Clean and rebuild"
	@echo "  debug      - Build with debug flags"
	@echo "  help       - Show this help message"
	@echo ""
	@echo "Usage:"
	@echo "  make"
	@echo "  ./cgen input.cl > output.s"
	@echo "  spim -file output.s"

.PHONY: all test clean rebuild debug help test-hello test-arith test-fib
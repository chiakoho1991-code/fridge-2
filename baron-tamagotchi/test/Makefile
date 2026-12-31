# 在電腦上測試 baron/src/core，不需要板子：make -C test
# SCREENS_DIR=<資料夾> make -C test 會另外輸出每個狀態的畫面（.ppm）。
CXXFLAGS ?= -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined
SRCS := $(wildcard ../baron/src/core/*.cpp ../baron/src/art/*.cpp) test_baron.cpp

.PHONY: test clean
test: build/run_tests
	./build/run_tests

build/run_tests: $(SRCS) $(wildcard ../baron/src/core/*.h ../baron/src/art/*.h)
	mkdir -p build
	$(CXX) $(CXXFLAGS) -o $@ $(SRCS)

clean:
	rm -rf build

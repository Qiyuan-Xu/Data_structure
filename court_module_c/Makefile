CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
A_DIR := ../court_module_a
CPPFLAGS += -I. -I$(A_DIR)

SOURCES := CaseSearch.cpp KmpMatcher.cpp CauseTrie.cpp AhoCorasick.cpp AdvancedSearch.cpp $(A_DIR)/CsvLoader.cpp
HEADERS := CaseSearch.h KmpMatcher.h CauseTrie.h AhoCorasick.h AdvancedSearch.h $(A_DIR)/CaseDocument.h $(A_DIR)/CsvLoader.h
SAMPLE := $(A_DIR)/examples/sample.csv
ARGS ?= $(SAMPLE)

.PHONY: all check advanced-check demo validate clean
all: build/module_c_demo build/module_c_tests build/module_c_validate

build/module_c_demo: $(SOURCES) $(HEADERS) examples/Demo.cpp examples/DemoSupport.h
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SOURCES) examples/Demo.cpp -o $@

build/module_c_tests: $(SOURCES) $(HEADERS) tests/TestModuleC.cpp
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SOURCES) tests/TestModuleC.cpp -o $@

build/module_c_validate: $(SOURCES) $(HEADERS) tests/ValidateRealData.cpp examples/DemoSupport.h
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SOURCES) tests/ValidateRealData.cpp -o $@

check: build/module_c_tests build/module_c_advanced_tests
	./build/module_c_tests "$(SAMPLE)"
	./build/module_c_advanced_tests

build/module_c_advanced_tests: $(SOURCES) $(HEADERS) tests/TestAdvanced.cpp
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SOURCES) tests/TestAdvanced.cpp -o $@

advanced-check: build/module_c_advanced_tests
	./build/module_c_advanced_tests

demo: build/module_c_demo
	./build/module_c_demo $(ARGS)

validate: build/module_c_validate
	./build/module_c_validate $(ARGS)

clean:
	rm -f build/module_c_demo build/module_c_tests build/module_c_validate

CXX ?= g++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra -Wpedantic -pthread
CPPFLAGS += -Iinclude
ASAN_OPTIONS ?= detect_leaks=1
CORE = src/sync.cpp src/dates.cpp src/banker.cpp
HEADERS = $(wildcard include/*.h include/primitives/*.h)

.PHONY: all test demo sanitize clean dotnet-build stopwatch benchmark dotnet-test
all: build/lab4 build/liblab4sync.so

build:
	mkdir -p build

build/lab4: $(CORE) src/main.cpp $(HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(CORE) src/main.cpp -o $@

build/liblab4sync.so: src/sync.cpp $(HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -fPIC -shared src/sync.cpp -o $@

build/tests: $(CORE) tests/tests.cpp $(HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(CORE) tests/tests.cpp -o $@

test: all build/tests
	./build/tests

demo: all
	./build/lab4 dates examples/dates.txt 3
	./build/lab4 banker examples/banker.txt

sanitize: | build
	$(CXX) $(CPPFLAGS) -std=c++20 -g -O1 -pthread -fsanitize=address,undefined -fno-omit-frame-pointer $(CORE) tests/tests.cpp -o build/tests_sanitize
	ASAN_OPTIONS=$(ASAN_OPTIONS) ./build/tests_sanitize

dotnet-build: all
	dotnet build dotnet/SyncBenchmarks.csproj -c Release

stopwatch: all
	LAB4_NATIVE_PATH="$(CURDIR)/build/liblab4sync.so" dotnet run --project dotnet/SyncBenchmarks.csproj -c Release -- stopwatch

benchmark: all
	LAB4_NATIVE_PATH="$(CURDIR)/build/liblab4sync.so" dotnet run --project dotnet/SyncBenchmarks.csproj -c Release -- benchmark --filter '*'

dotnet-test: all
	LAB4_NATIVE_PATH="$(CURDIR)/build/liblab4sync.so" dotnet run --project dotnet/SyncBenchmarks.csproj -c Release -- test

clean:
	rm -rf build dotnet/bin dotnet/obj BenchmarkDotNet.Artifacts

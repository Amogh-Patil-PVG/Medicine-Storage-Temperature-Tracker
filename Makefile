CC      = gcc
CXX     = g++
CFLAGS  = -std=c99 -Wall -Wextra -Iinclude
LIB_SRC = src/medicine.c src/storage.c src/report.c

# build and run the program
monitor: src/main.c $(LIB_SRC)
	$(CC) $(CFLAGS) src/main.c $(LIB_SRC) -o monitor

run: monitor
	./monitor

# build and run the gTest tests (C code compiled by gcc, tests by g++)
test: tests/test_medicine.cpp $(LIB_SRC)
	mkdir -p build
	$(CC) $(CFLAGS) -c src/medicine.c -o build/medicine.o
	$(CC) $(CFLAGS) -c src/storage.c  -o build/storage.o
	$(CC) $(CFLAGS) -c src/report.c   -o build/report.o
	$(CXX) -std=c++17 -Wall -Iinclude tests/test_medicine.cpp \
	    build/medicine.o build/storage.o build/report.o \
	    -lgtest -lgtest_main -pthread -o run_tests
	./run_tests

clean:
	rm -rf build monitor monitor.exe run_tests run_tests.exe *.tmp

.PHONY: run test clean

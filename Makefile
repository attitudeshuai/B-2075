CC=gcc
CFLAGS=-std=c11 -O2 -Wall -Wextra -pedantic
LDFLAGS=-lm
TARGET=equation_solver
TEST_TARGET=test_solver

all: $(TARGET)

$(TARGET): main.o solver.o
	$(CC) $(CFLAGS) -o $(TARGET) main.o solver.o $(LDFLAGS)

main.o: main.c solver.h
	$(CC) $(CFLAGS) -c main.c

solver.o: solver.c solver.h
	$(CC) $(CFLAGS) -c solver.c

$(TEST_TARGET): test_solver.o solver.o
	$(CC) $(CFLAGS) -o $(TEST_TARGET) test_solver.o solver.o $(LDFLAGS)

test_solver.o: test_solver.c solver.h
	$(CC) $(CFLAGS) -c test_solver.c

test: $(TEST_TARGET)
	./$(TEST_TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(TEST_TARGET) *.o

CC=gcc
CFLAGS=-std=c11 -O2 -Wall -Wextra -pedantic
LDFLAGS=-lm
TARGET=equation_solver
TEST_TARGET=test_solver

all: $(TARGET)

$(TARGET): main.c
	$(CC) $(CFLAGS) -o $(TARGET) main.c $(LDFLAGS)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

$(TEST_TARGET): test_solver.c main.c
	$(CC) $(CFLAGS) -o $(TEST_TARGET) test_solver.c $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(TEST_TARGET)

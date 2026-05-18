CC=gcc
CFLAGS=-std=c11 -O2 -Wall -Wextra -pedantic
LDFLAGS=-lm
TARGET=equation_solver

all: $(TARGET)

$(TARGET): main.c
	$(CC) $(CFLAGS) -o $(TARGET) main.c $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

TEST_TARGET=test_solver

clean:
	rm -f $(TARGET) $(TEST_TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

$(TEST_TARGET): test_solver.c main.c
	$(CC) $(CFLAGS) -DTEST_MODE -o $(TEST_TARGET) test_solver.c $(LDFLAGS)

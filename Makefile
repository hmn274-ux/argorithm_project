CC = cc
CFLAGS = -std=c17 -O2 -Wall -Wextra -Wpedantic
LDLIBS = -lm
COMMON = solver.c system.c

demo: demo.c $(COMMON) solver.h
	$(CC) $(CFLAGS) -o $@ demo.c $(COMMON) $(LDLIBS)

test_solver: test.c $(COMMON) solver.h
	$(CC) $(CFLAGS) -o $@ test.c $(COMMON) $(LDLIBS)

.PHONY: test clean
test: test_solver
	./test_solver

clean:
	rm -f demo test_solver

CC = cc
CFLAGS = -std=c17 -O2 -Wall -Wextra -Wpedantic
LDLIBS = -lm
COMMON = solver.c system.c

demo: demo.c $(COMMON) solver.h
	$(CC) $(CFLAGS) -o $@ demo.c $(COMMON) $(LDLIBS)

test_solver: test.c $(COMMON) solver.h
	$(CC) $(CFLAGS) -o $@ test.c $(COMMON) $(LDLIBS)

benchmark_runner: benchmark.c $(COMMON) solver.h
	$(CC) $(CFLAGS) -o $@ benchmark.c $(COMMON) $(LDLIBS)

compare_order: compare_order.c $(COMMON) solver.h
	$(CC) $(CFLAGS) -o $@ compare_order.c $(COMMON) $(LDLIBS)

.PHONY: compare-order
compare-order: compare_order
	./compare_order

.PHONY: test clean
test: test_solver benchmark_runner
	./test_solver
	@tmp=$$(mktemp); trap 'rm -f "$$tmp"' EXIT; \
		./benchmark_runner --quick "$$tmp" && test "$$(wc -l < "$$tmp")" -eq 46

benchmark-quick: benchmark_runner
	./benchmark_runner --quick benchmark-quick.csv
	python3 plot_benchmark.py benchmark-quick.csv benchmark-quick.svg

benchmark: benchmark_runner
	mkdir -p results
	./benchmark_runner results/benchmark.csv
	python3 analyze_benchmark.py results/benchmark.csv results

.PHONY: benchmark-report
benchmark-report:
	python3 analyze_benchmark.py results/benchmark.csv results

clean:
	rm -f demo test_solver benchmark_runner compare_order

.PHONY: benchmark benchmark-quick benchmark-report clean test compare-order

#define _POSIX_C_SOURCE 200809L
#include "solver.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { QUICK_N = 50, REPEATS = 3, SEEDS = 5 };
static const size_t sizes[] = {50, 100, 300, 1000};
static const double alphas[] = {1.1, 2.0, 5.0};
static const char *methods[] = {"gaussian", "jacobi", "gauss_seidel"};
static const char *statuses[] = {
    "solved", "zero_pivot", "iteration_limit", "numeric_error", "no_memory"
};

static double elapsed_ms(struct timespec start, struct timespec end) {
    return (end.tv_sec - start.tv_sec) * 1000.0 +
           (end.tv_nsec - start.tv_nsec) / 1000000.0;
}

static int write_measurement(FILE *out, size_t n, double alpha, unsigned seed,
                             size_t repeat, Method method, const double *a,
                             const double *b, const double *expected, double *x) {
    struct timespec start, end;
    if (clock_gettime(CLOCK_MONOTONIC, &start) != 0) {
        perror("clock_gettime");
        return 0;
    }
    Result result = solve(method, n, a, b, x, 1e-8, 10000);
    if (clock_gettime(CLOCK_MONOTONIC, &end) != 0) {
        perror("clock_gettime");
        return 0;
    }
    double error = 0.0, residual = 0.0;
    if (result.status == SOLVED) {
        error = relative_error(n, x, expected);
        residual = relative_residual(n, a, b, x);
    }
    if (fprintf(out, "%zu,%.1f,%u,%zu,%s,%.9f,%s,",
                n, alpha, seed, repeat, methods[method],
                elapsed_ms(start, end), statuses[result.status]) < 0) {
        perror("writing CSV");
        return 0;
    }
    if (method == GAUSSIAN) {
        if (fprintf(out, ",") < 0) {
            perror("writing CSV");
            return 0;
        }
    } else if (fprintf(out, "%zu,", result.iterations) < 0) {
        perror("writing CSV");
        return 0;
    }
    int written = result.status == SOLVED
        ? fprintf(out, "%.17g,%.17g\n", error, residual)
        : fprintf(out, ",\n");
    if (written < 0) perror("writing CSV");
    return written >= 0;
}

static int run_configuration(FILE *out, size_t n, double alpha) {
    double *a = malloc(n * n * sizeof(*a));
    double *b = malloc(n * sizeof(*b));
    double *expected = malloc(n * sizeof(*expected));
    double *x = malloc(n * sizeof(*x));
    if (!a || !b || !expected || !x) {
        fprintf(stderr, "Unable to allocate buffers for n=%zu\n", n);
        free(a);
        free(b);
        free(expected);
        free(x);
        return 0;
    }

    int ok = 1;
    for (unsigned seed = 1; seed <= SEEDS && ok; ++seed) {
        generate_system(n, alpha, seed, a, expected, b);
        for (size_t repeat = 1; repeat <= REPEATS && ok; ++repeat) {
            for (Method method = GAUSSIAN; method <= GAUSS_SEIDEL && ok; ++method) {
                ok = write_measurement(out, n, alpha, seed, repeat, method,
                                       a, b, expected, x);
            }
        }
    }
    free(a);
    free(b);
    free(expected);
    free(x);
    return ok;
}

int main(int argc, char **argv) {
    int quick = argc > 1 && strcmp(argv[1], "--quick") == 0;
    if ((!quick && argc > 2) || (quick && argc > 3)) {
        fprintf(stderr, "Usage: %s [--quick] [output.csv|-]\n", argv[0]);
        return 2;
    }
    const char *path = quick ? (argc == 3 ? argv[2] : "benchmark-quick.csv")
                             : (argc == 2 ? argv[1] : "benchmark.csv");
    FILE *out = strcmp(path, "-") == 0 ? stdout : fopen(path, "w");
    if (!out) {
        perror(path);
        return 1;
    }
    if (fprintf(out, "n,alpha,seed,repeat,method,time_ms,status,iterations,"
                    "relative_error,relative_residual\n") < 0) {
        perror("writing CSV header");
        if (out != stdout) fclose(out);
        return 1;
    }

    int ok = 1;
    if (quick) {
        ok = run_configuration(out, QUICK_N, 2.0);
    } else {
        for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]) && ok; ++i)
            for (size_t j = 0; j < sizeof(alphas) / sizeof(alphas[0]) && ok; ++j)
                ok = run_configuration(out, sizes[i], alphas[j]);
    }
    if (out != stdout && fclose(out) != 0) {
        perror("closing CSV");
        ok = 0;
    }
    if (ok) fprintf(stderr, "%s experiment saved to %s\n",
                    quick ? "Quick" : "Full", path);
    return ok ? 0 : 1;
}

#include "solver.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void check_example(void) {
    const double a[] = {4, 1, 1, 3}, b[] = {6, 7}, expected[] = {1, 2};
    double x[2];
    for (Method m = GAUSSIAN; m <= GAUSS_SEIDEL; ++m) {
        Result result = solve(m, 2, a, b, x, 1e-8, 10000);
        assert(result.status == SOLVED);
        assert(relative_residual(2, a, b, x) <= 1e-8);
        assert(relative_error(2, x, expected) < 2e-8);
    }
    for (Method m = JACOBI; m <= GAUSS_SEIDEL; ++m) {
        Result result = solve(m, 2, a, b, x, 1e-8, 1);
        assert(result.status == ITERATION_LIMIT && result.iterations == 1);
        assert(x[0] == 1.5);
        assert(fabs(x[1] - (m == JACOBI ? 7.0/3 : 5.5/3)) < 1e-14);
    }
}

static void check_edge_cases(void) {
    const double pivot[] = {0, 2, 1, 3}, b[] = {4, 7};
    const double singular[] = {1, 2, 2, 4}, zero[] = {0, 0};
    double x[2];
    assert(solve(GAUSSIAN, 2, pivot, b, x, 1e-8, 1).status == SOLVED);
    assert(x[0] == 1 && x[1] == 2);
    assert(solve(GAUSSIAN, 2, singular, b, x, 1e-8, 1).status == ZERO_PIVOT);
    for (Method m = JACOBI; m <= GAUSS_SEIDEL; ++m) {
        assert(solve(m, 2, pivot, b, x, 1e-8, 5).status == ZERO_PIVOT);
        Result result = solve(m, 2, singular, zero, x, 1e-8, 5);
        assert(result.status == SOLVED && result.iterations == 0);
    }
}

static void check_generated(void) {
    enum { N = 16 };
    double a[N*N], b[N], truth[N], x[N], original[N*N], original_b[N];
    const double strengths[] = {1.1, 2, 5};
    for (size_t k = 0; k < 3; ++k) {
        generate_system(N, strengths[k], 23, a, truth, b);
        memcpy(original, a, sizeof(a));
        memcpy(original_b, b, sizeof(b));
        for (size_t i = 0; i < N; ++i) {
            double sum = 0;
            for (size_t j = 0; j < N; ++j)
                if (j != i) sum += fabs(a[i*N+j]);
            assert(a[i*N+i] == strengths[k] * sum + 1.0);
        }
        for (Method m = GAUSSIAN; m <= GAUSS_SEIDEL; ++m) {
            assert(solve(m, N, a, b, x, 1e-8, 10000).status == SOLVED);
            assert(relative_residual(N, a, b, x) <= 1e-8);
            assert(relative_error(N, x, truth) < 1e-7);
            assert(!memcmp(original, a, sizeof(a)) && !memcmp(original_b, b, sizeof(b)));
        }
    }
}

static void check_row_order(void) {
    const double original_a[] = {4, 1, 1, 3}, original_b[] = {6, 7};
    const double swapped_a[] = {1, 3, 4, 1}, swapped_b[] = {7, 6};
    double x[2];
    for (Method method = GAUSSIAN; method <= GAUSS_SEIDEL; ++method) {
        Result original = solve(method, 2, original_a, original_b, x, 1e-8, 30);
        assert(original.status == SOLVED);
        assert(relative_residual(2, original_a, original_b, x) <= 1e-8);
        if (method == GAUSSIAN) {
            assert(fabs(x[0] - 1.0) < 1e-12 && fabs(x[1] - 2.0) < 1e-12);
        } else {
            assert(original.iterations > 0 && original.iterations < 30);
        }

        Result swapped = solve(method, 2, swapped_a, swapped_b, x, 1e-8, 30);
        if (method == GAUSSIAN) {
            assert(swapped.status == SOLVED);
            assert(fabs(x[0] - 1.0) < 1e-12 && fabs(x[1] - 2.0) < 1e-12);
            assert(relative_residual(2, swapped_a, swapped_b, x) <= 1e-8);
        } else {
            assert(swapped.status == ITERATION_LIMIT && swapped.iterations == 30);
            assert(relative_residual(2, swapped_a, swapped_b, x) > 1e-8);
        }
    }
}

int main(void) {
    check_example();
    check_edge_cases();
    check_generated();
    check_row_order();
    puts("PASS: examples, pivoting, failures, generated inputs and row-order convergence");
    return 0;
}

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

int main(void) {
    check_example();
    check_edge_cases();
    check_generated();
    puts("PASS: example, one-step updates, pivoting, failure states and generated inputs");
    return 0;
}

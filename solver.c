#include "solver.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static void swap_values(double *a, double *b) {
    double temp = *a;
    *a = *b;
    *b = temp;
}

static Status eliminate(size_t n, double *a, double *rhs) {
    for (size_t k = 0; k < n; ++k) {
        size_t pivot = k;
        for (size_t i = k + 1; i < n; ++i)
            if (fabs(a[i*n+k]) > fabs(a[pivot*n+k])) pivot = i;
        if (a[pivot*n+k] == 0.0) return ZERO_PIVOT;
        if (pivot != k) {
            for (size_t j = k; j < n; ++j)
                swap_values(&a[k*n+j], &a[pivot*n+j]);
            swap_values(&rhs[k], &rhs[pivot]);
        }
        for (size_t i = k + 1; i < n; ++i) {
            double factor = a[i*n+k] / a[k*n+k];
            for (size_t j = k + 1; j < n; ++j)
                a[i*n+j] -= factor * a[k*n+j];
            rhs[i] -= factor * rhs[k];
        }
    }
    for (size_t i = n; i-- > 0;) {
        double sum = rhs[i];
        for (size_t j = i + 1; j < n; ++j)
            sum -= a[i*n+j] * rhs[j];
        rhs[i] = sum / a[i*n+i];
        if (!isfinite(rhs[i])) return NUMERIC_ERROR;
    }
    return SOLVED;
}

static Result gaussian(size_t n, const double *a, const double *b, double *x) {
    double *work = malloc(n * n * sizeof(*work));
    if (!work) return (Result){NO_MEMORY, 0};
    memcpy(work, a, n * n * sizeof(*work));
    memcpy(x, b, n * sizeof(*x));
    Status status = eliminate(n, work, x);
    free(work);
    return (Result){status, 0};
}

static Result iterate(Method method, size_t n, const double *a, const double *b,
                      double *x, double tolerance, size_t limit) {
    memset(x, 0, n * sizeof(*x));
    double residual = relative_residual(n, a, b, x);
    if (residual <= tolerance) return (Result){SOLVED, 0};
    for (size_t i = 0; i < n; ++i)
        if (a[i*n+i] == 0.0) return (Result){ZERO_PIVOT, 0};
    double *next = method == JACOBI ? malloc(n * sizeof(*x)) : x;
    if (!next) return (Result){NO_MEMORY, 0};
    Result result = {ITERATION_LIMIT, 0};
    while (result.iterations < limit) {
        for (size_t i = 0; i < n; ++i) {
            double sum = b[i];
            for (size_t j = 0; j < n; ++j)
                if (j != i) sum -= a[i*n+j] * x[j];
            next[i] = sum / a[i*n+i];
        }
        if (method == JACOBI) memcpy(x, next, n * sizeof(*x));
        ++result.iterations;
        residual = relative_residual(n, a, b, x);
        if (!isfinite(residual) || residual <= tolerance) {
            result.status = isfinite(residual) ? SOLVED : NUMERIC_ERROR;
            break;
        }
    }
    if (method == JACOBI) free(next);
    return result;
}

Result solve(Method method, size_t n, const double *a, const double *b,
             double *x, double tolerance, size_t limit) {
    if (n == 0 || n > SIZE_MAX / sizeof(double) / n)
        return (Result){NUMERIC_ERROR, 0};
    if (method == GAUSSIAN) return gaussian(n, a, b, x);
    return iterate(method, n, a, b, x, tolerance, limit);
}

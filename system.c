#include "solver.h"
#include <math.h>
#include <stdint.h>

/* Fixed-width generator keeps a seed reproducible across machines. */
static double sample(uint32_t *state) {
    *state = UINT32_C(1664525) * *state + UINT32_C(1013904223);
    return 2.0 * ((double)*state / UINT32_MAX) - 1.0;
}

void generate_system(size_t n, double alpha, unsigned seed, double *a,
                     double *expected, double *b) {
    uint32_t state = seed;
    for (size_t j = 0; j < n; ++j)
        expected[j] = j % 2 == 0 ? 1.0 : -1.0;
    for (size_t i = 0; i < n; ++i) {
        double sum = 0.0;
        double *row = a + i * n;
        for (size_t j = 0; j < n; ++j) {
            row[j] = i == j ? 0.0 : sample(&state);
            sum += fabs(row[j]);
        }
        row[i] = alpha * sum + 1.0;
        b[i] = 0.0;
        for (size_t j = 0; j < n; ++j)
            b[i] += row[j] * expected[j];
    }
}

static double normalize(double diff, double norm) {
    if (norm == 0.0) return diff == 0.0 ? 0.0 : INFINITY;
    return diff / norm;
}

double relative_residual(size_t n, const double *a, const double *b, const double *x) {
    double diff = 0.0, norm = 0.0;
    for (size_t i = 0; i < n; ++i) {
        double sum = 0.0;
        for (size_t j = 0; j < n; ++j)
            sum += a[i*n+j] * x[j];
        if (!isfinite(sum) || !isfinite(b[i])) return INFINITY;
        diff = fmax(diff, fabs(sum - b[i]));
        norm = fmax(norm, fabs(b[i]));
    }
    return normalize(diff, norm);
}

double relative_error(size_t n, const double *x, const double *expected) {
    double diff = 0.0, norm = 0.0;
    for (size_t i = 0; i < n; ++i) {
        if (!isfinite(x[i]) || !isfinite(expected[i])) return INFINITY;
        diff = fmax(diff, fabs(x[i] - expected[i]));
        norm = fmax(norm, fabs(expected[i]));
    }
    return normalize(diff, norm);
}

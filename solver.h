#ifndef SOLVER_H
#define SOLVER_H

#include <stddef.h>

/* Dense n-by-n matrices use row-major storage. x is the output vector.
   n must be positive and buffers must have the corresponding lengths. */
typedef enum { GAUSSIAN, JACOBI, GAUSS_SEIDEL } Method;
typedef enum { SOLVED, ZERO_PIVOT, ITERATION_LIMIT, NUMERIC_ERROR, NO_MEMORY } Status;
typedef struct {
    Status status;
    size_t iterations;
} Result;

Result solve(Method method, size_t n, const double *a, const double *b,
             double *x, double tolerance, size_t limit);
double relative_residual(size_t n, const double *a, const double *b, const double *x);
double relative_error(size_t n, const double *x, const double *expected);
void generate_system(size_t n, double alpha, unsigned seed, double *a,
                     double *expected, double *b);

#endif

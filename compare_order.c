#include "solver.h"
#include <stdio.h>

static const char *method_names[] = {"gaussian", "jacobi", "gauss_seidel"};
static const char *status_names[] = {
    "solved", "zero_pivot", "iteration_limit", "numeric_error", "no_memory"
};

static void print_order(const char *name, const double *a, const double *b) {
    for (Method method = GAUSSIAN; method <= GAUSS_SEIDEL; ++method) {
        double x[2];
        Result result = solve(method, 2, a, b, x, 1e-8, 30);
        double residual = relative_residual(2, a, b, x);
        printf("%s,%s,%s,", name, method_names[method],
               status_names[result.status]);
        if (method == GAUSSIAN) printf("-,");
        else printf("%zu,", result.iterations);
        printf("%.17g\n", residual);
    }
}

int main(void) {
    const double original_a[] = {4, 1, 1, 3};
    const double original_b[] = {6, 7};
    const double swapped_a[] = {1, 3, 4, 1};
    const double swapped_b[] = {7, 6};
    puts("input_order,method,status,iterations,relative_residual");
    print_order("original", original_a, original_b);
    print_order("swapped", swapped_a, swapped_b);
    return 0;
}

#include "solver.h"
#include <stdio.h>

int main(void) {
    const double a[] = {4, 1, 1, 3}, b[] = {6, 7}, expected[] = {1, 2};
    const char *names[] = {"Gaussian", "Jacobi", "Gauss-Seidel"};
    puts("method          x1           x2           iterations   rel_residual   rel_error");
    for (Method m = GAUSSIAN; m <= GAUSS_SEIDEL; ++m) {
        double x[2];
        Result result = solve(m, 2, a, b, x, 1e-8, 10000);
        if (result.status != SOLVED) return 1;
        printf("%-13s %12.9f %12.9f ", names[m], x[0], x[1]);
        if (m == GAUSSIAN) printf("%12s", "-");
        else printf("%12zu", result.iterations);
        printf("   %12.4g   %9.3g\n", relative_residual(2, a, b, x),
               relative_error(2, x, expected));
    }
    return 0;
}

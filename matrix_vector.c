#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* Function to multiply a matrix by a vector and measure execution time */
void mat_vect_mult(const char *file_A, const char *file_x, const char *file_y) {
    clock_t overall_start = clock();

    FILE *fa = fopen(file_A, "rb");
    FILE *fx = fopen(file_x, "rb");
    FILE *fy = fopen(file_y, "wb");

    if (fa == NULL || fx == NULL || fy == NULL) {
        fprintf(stderr, "Error: Unable to open one of the files\n");
        exit(EXIT_FAILURE);
    }

    int m, n, x_rows, x_cols;
    fread(&m, sizeof(int), 1, fa);
    fread(&n, sizeof(int), 1, fa);
    fread(&x_rows, sizeof(int), 1, fx);
    fread(&x_cols, sizeof(int), 1, fx);

    if (n != x_rows || x_cols != 1) {
        fprintf(stderr, "Error: Matrix-vector size mismatch (A is %dx%d, x is %dx%d)\n", m, n, x_rows, x_cols);
        exit(EXIT_FAILURE);
    }

    double *A = malloc(m * n * sizeof(double));
    double *x = malloc(n * sizeof(double));
    double *y = malloc(m * sizeof(double));

    if (A == NULL || x == NULL || y == NULL) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    fread(A, sizeof(double), m * n, fa);
    fread(x, sizeof(double), n, fx);

    fclose(fa);
    fclose(fx);

    clock_t compute_start = clock();

    for (int i = 0; i < m; i++) {
        y[i] = 0.0;
        for (int j = 0; j < n; j++) {
            y[i] += A[i * n + j] * x[j];
        }
    }

    clock_t compute_end = clock();

    fwrite(&m, sizeof(int), 1, fy);
    int y_cols = 1;
    fwrite(&y_cols, sizeof(int), 1, fy);
    fwrite(y, sizeof(double), m, fy);

    fclose(fy);

    clock_t overall_end = clock();

    printf("\nExecution Time (Serial):\n");
    printf("Overall time (including I/O): %.6f seconds\n",
        (double)(overall_end - overall_start) / CLOCKS_PER_SEC);
    printf("Computation-only time (excluding I/O): %.6f seconds\n",
        (double)(compute_end - compute_start) / CLOCKS_PER_SEC);

    free(A);
    free(x);
    free(y);
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <file_A> <file_x> <file_y>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    mat_vect_mult(argv[1], argv[2], argv[3]);
    return 0;
}

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static void checked_fread(void *ptr, size_t size, size_t count, FILE *stream, const char *msg) {
    if (fread(ptr, size, count, stream) != count) {
        fprintf(stderr, "Error: Failed to read %s\n", msg);
        exit(EXIT_FAILURE);
    }
}

void mat_mat_mult(const char *file_A, const char *file_B, const char *file_C) {
    clock_t overall_start = clock();

    FILE *fa = fopen(file_A, "rb");
    FILE *fb = fopen(file_B, "rb");
    FILE *fc = fopen(file_C, "wb");

    if (fa == NULL || fb == NULL || fc == NULL) {
        fprintf(stderr, "Error: Unable to open one of the files\n");
        exit(EXIT_FAILURE);
    }

    int m, n, p, q;
    checked_fread(&m, sizeof(int), 1, fa, "rows of matrix A");
    checked_fread(&n, sizeof(int), 1, fa, "cols of matrix A");
    checked_fread(&p, sizeof(int), 1, fb, "rows of matrix B");
    checked_fread(&q, sizeof(int), 1, fb, "cols of matrix B");

    if (n != p) {
        fprintf(stderr,
                "Error: Incompatible dimensions for multiplication (A is %dx%d, B is %dx%d)\n",
                m, n, p, q);
        exit(EXIT_FAILURE);
    }

    double *A = malloc(m * n * sizeof(double));
    double *B = malloc(p * q * sizeof(double));
    double *C = malloc(m * q * sizeof(double));

    if (A == NULL || B == NULL || C == NULL) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    checked_fread(A, sizeof(double), m * n, fa, "matrix A data");
    checked_fread(B, sizeof(double), p * q, fb, "matrix B data");

    fclose(fa);
    fclose(fb);

    clock_t compute_start = clock();

    for (int i = 0; i < m; i++) {
        for (int j = 0; j < q; j++) {
            double sum = 0.0;
            for (int k = 0; k < n; k++) {
                sum += A[i * n + k] * B[k * q + j];
            }
            C[i * q + j] = sum;
        }
    }

    clock_t compute_end = clock();

    fwrite(&m, sizeof(int), 1, fc);
    fwrite(&q, sizeof(int), 1, fc);
    fwrite(C, sizeof(double), m * q, fc);
    fclose(fc);

    clock_t overall_end = clock();

    double total = (double)(overall_end - overall_start) / CLOCKS_PER_SEC;
    double work = (double)(compute_end - compute_start) / CLOCKS_PER_SEC;
    double io = total - work;

    printf("TIMING_RESULT Overall %.6f\n", total);
    printf("TIMING_RESULT Work    %.6f\n", work);
    printf("TIMING_RESULT I/O     %.6f\n", io);

    free(A);
    free(B);
    free(C);
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <file_A> <file_B> <file_C>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    mat_mat_mult(argv[1], argv[2], argv[3]);
    return 0;
}

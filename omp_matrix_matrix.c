#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int m, n;
int p, q;
double *A, *B, *C;

static void checked_fread(void *ptr, size_t size, size_t count, FILE *stream, const char *msg) {
    if (fread(ptr, size, count, stream) != count) {
        fprintf(stderr, "Error: Failed to read %s\n", msg);
        exit(EXIT_FAILURE);
    }
}

void Read_matrix_A(const char *file_name);
void Read_matrix_B(const char *file_name);
void Write_matrix(const char *file_name);

int main(int argc, char *argv[]) {
    if (argc != 5) {
        fprintf(stderr, "Usage: %s <file_A> <file_B> <file_C> <thread_count>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int thread_count = atoi(argv[4]);
    if (thread_count <= 0) {
        fprintf(stderr, "Error: Number of threads must be positive\n");
        exit(EXIT_FAILURE);
    }

    clock_t overall_start = clock();

    Read_matrix_A(argv[1]);
    Read_matrix_B(argv[2]);

    if (n != p) {
        fprintf(stderr,
                "Error: Matrix dimensions incompatible (A is %dx%d, B is %dx%d)\n",
                m, n, p, q);
        exit(EXIT_FAILURE);
    }

    C = malloc(m * q * sizeof(double));
    if (C == NULL) {
        fprintf(stderr, "Error: Memory allocation for matrix C failed\n");
        exit(EXIT_FAILURE);
    }

    omp_set_num_threads(thread_count);

    clock_t compute_start = clock();

#pragma omp parallel for schedule(static)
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

    Write_matrix(argv[3]);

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

    return 0;
}

void Read_matrix_A(const char *file_name) {
    FILE *file = fopen(file_name, "rb");
    if (file == NULL) {
        fprintf(stderr, "Error: Cannot open file %s\n", file_name);
        exit(EXIT_FAILURE);
    }

    checked_fread(&m, sizeof(int), 1, file, "rows of matrix A");
    checked_fread(&n, sizeof(int), 1, file, "cols of matrix A");

    A = malloc(m * n * sizeof(double));
    if (A == NULL) {
        fprintf(stderr, "Error: Memory allocation for matrix A failed\n");
        exit(EXIT_FAILURE);
    }

    checked_fread(A, sizeof(double), m * n, file, "matrix A data");
    fclose(file);
}

void Read_matrix_B(const char *file_name) {
    FILE *file = fopen(file_name, "rb");
    if (file == NULL) {
        fprintf(stderr, "Error: Cannot open file %s\n", file_name);
        exit(EXIT_FAILURE);
    }

    checked_fread(&p, sizeof(int), 1, file, "rows of matrix B");
    checked_fread(&q, sizeof(int), 1, file, "cols of matrix B");

    B = malloc(p * q * sizeof(double));
    if (B == NULL) {
        fprintf(stderr, "Error: Memory allocation for matrix B failed\n");
        exit(EXIT_FAILURE);
    }

    checked_fread(B, sizeof(double), p * q, file, "matrix B data");
    fclose(file);
}

void Write_matrix(const char *file_name) {
    FILE *file = fopen(file_name, "wb");
    if (file == NULL) {
        fprintf(stderr, "Error: Cannot open file %s for writing\n", file_name);
        exit(EXIT_FAILURE);
    }

    fwrite(&m, sizeof(int), 1, file);
    fwrite(&q, sizeof(int), 1, file);
    fwrite(C, sizeof(double), m * q, file);
    fclose(file);
}

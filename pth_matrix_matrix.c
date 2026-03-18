#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "quinn_macros.h"

int thread_count;
int m, n;
int p, q;
double *A, *B, *C;

static void checked_fread(void *ptr, size_t size, size_t count, FILE *stream, const char *msg) {
    if (fread(ptr, size, count, stream) != count) {
        fprintf(stderr, "Error: Failed to read %s\n", msg);
        exit(EXIT_FAILURE);
    }
}

void Usage(char *prog_name);
void Read_matrix_A(const char *file_name);
void Read_matrix_B(const char *file_name);
void Write_matrix(const char *file_name);
void *Pth_mat_mult(void *rank);

int main(int argc, char *argv[]) {
    long thread;
    pthread_t *thread_handles;

    if (argc != 5) {
        Usage(argv[0]);
    }

    const char *file_A = argv[1];
    const char *file_B = argv[2];
    const char *file_C = argv[3];
    thread_count = atoi(argv[4]);

    if (thread_count <= 0) {
        fprintf(stderr, "Error: Number of threads must be positive\n");
        exit(EXIT_FAILURE);
    }

    clock_t overall_start = clock();

    thread_handles = malloc(thread_count * sizeof(pthread_t));
    if (thread_handles == NULL) {
        fprintf(stderr, "Error: Memory allocation for thread handles failed\n");
        exit(EXIT_FAILURE);
    }

    Read_matrix_A(file_A);
    Read_matrix_B(file_B);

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

    clock_t compute_start = clock();

    for (thread = 0; thread < thread_count; thread++) {
        pthread_create(&thread_handles[thread], NULL, Pth_mat_mult, (void *)thread);
    }

    for (thread = 0; thread < thread_count; thread++) {
        pthread_join(thread_handles[thread], NULL);
    }

    clock_t compute_end = clock();

    Write_matrix(file_C);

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
    free(thread_handles);

    return 0;
}

void Usage(char *prog_name) {
    fprintf(stderr, "Usage: %s <file_A> <file_B> <file_C> <thread_count>\n", prog_name);
    exit(EXIT_FAILURE);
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

void *Pth_mat_mult(void *rank) {
    long my_rank = (long)rank;
    int my_first_row = BLOCK_LOW(my_rank, thread_count, m);
    int my_last_row = BLOCK_HIGH(my_rank, thread_count, m);

    for (int i = my_first_row; i <= my_last_row; i++) {
        for (int j = 0; j < q; j++) {
            double sum = 0.0;
            for (int k = 0; k < n; k++) {
                sum += A[i * n + k] * B[k * q + j];
            }
            C[i * q + j] = sum;
        }
    }

    return NULL;
}

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include "quinn_macros.h"  

/* Global variables */
int thread_count;
int m, n;
double *A, *x, *y;

/* Function prototypes */
void Usage(char *prog_name);
void Read_matrix(const char *file_name);
void Read_vector(const char *file_name);
void Write_vector(const char *file_name);
void *Pth_mat_vect(void *rank);

/*------------------------------------------------------------------*/
int main(int argc, char *argv[]) {
    long thread;
    pthread_t *thread_handles;

    if (argc != 5) Usage(argv[0]);

    const char *file_A = argv[1];
    const char *file_x = argv[2];
    const char *file_y = argv[3];
    thread_count = atoi(argv[4]);

    if (thread_count <= 0) {
        fprintf(stderr, "Error: Number of threads must be positive\n");
        exit(EXIT_FAILURE);
    }

    clock_t overall_start = clock();

    thread_handles = malloc(thread_count * sizeof(pthread_t));

    Read_matrix(file_A);
    Read_vector(file_x);

    y = malloc(m * sizeof(double));
    if (y == NULL) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    clock_t compute_start = clock();

    for (thread = 0; thread < thread_count; thread++)
        pthread_create(&thread_handles[thread], NULL, Pth_mat_vect, (void *)thread);

    for (thread = 0; thread < thread_count; thread++)
        pthread_join(thread_handles[thread], NULL);

    clock_t compute_end = clock();

    Write_vector(file_y);

    clock_t overall_end = clock();

    printf("\nExecution Time:\n");
    printf("TIMING_RESULT Overall %.6f\n", (double)(overall_end - overall_start) / CLOCKS_PER_SEC);
    printf("TIMING_RESULT Work    %.6f\n", (double)(compute_end - compute_start) / CLOCKS_PER_SEC);

    free(A);
    free(x);
    free(y);
    free(thread_handles);

    return 0;
}

/*------------------------------------------------------------------*/
void Usage(char *prog_name) {
    fprintf(stderr, "Usage: %s <file_A> <file_x> <file_y> <thread_count>\n", prog_name);
    exit(EXIT_FAILURE);
}

/*------------------------------------------------------------------*/
void Read_matrix(const char *file_name) {
    FILE *file = fopen(file_name, "rb");
    if (file == NULL) {
        fprintf(stderr, "Error: Cannot open file %s\n", file_name);
        exit(EXIT_FAILURE);
    }

    fread(&m, sizeof(int), 1, file);
    fread(&n, sizeof(int), 1, file);

    A = malloc(m * n * sizeof(double));
    if (A == NULL) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    fread(A, sizeof(double), m * n, file);
    fclose(file);
}

/*------------------------------------------------------------------*/
void Read_vector(const char *file_name) {
    FILE *file = fopen(file_name, "rb");
    if (file == NULL) {
        fprintf(stderr, "Error: Cannot open file %s\n", file_name);
        exit(EXIT_FAILURE);
    }

    int x_rows, x_cols;
    fread(&x_rows, sizeof(int), 1, file);
    fread(&x_cols, sizeof(int), 1, file);

    if (x_cols != 1 || x_rows != n) {
        fprintf(stderr, "Error: Vector size mismatch (expected %dx1, got %dx%d)\n", n, x_rows, x_cols);
        exit(EXIT_FAILURE);
    }

    x = malloc(n * sizeof(double));
    if (x == NULL) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    fread(x, sizeof(double), n, file);
    fclose(file);
}

/*------------------------------------------------------------------*/
void Write_vector(const char *file_name) {
    FILE *file = fopen(file_name, "wb");
    if (file == NULL) {
        fprintf(stderr, "Error: Cannot open file %s\n", file_name);
        exit(EXIT_FAILURE);
    }

    fwrite(&m, sizeof(int), 1, file);
    int y_cols = 1;
    fwrite(&y_cols, sizeof(int), 1, file);
    fwrite(y, sizeof(double), m, file);

    fclose(file);

    printf("\nResult Vector (Y):\n");
    for (int i = 0; i < m; i++) {
        printf("%6.2f\n", y[i]);
    }
    printf("\n");
}

/*------------------------------------------------------------------*/
void *Pth_mat_vect(void *rank) {
    long my_rank = (long)rank;

    int my_first_row = BLOCK_LOW(my_rank, thread_count, m);
    int my_last_row  = BLOCK_HIGH(my_rank, thread_count, m);

    for (int i = my_first_row; i <= my_last_row; i++) {
        y[i] = 0.0;
        for (int j = 0; j < n; j++) {
            y[i] += A[i * n + j] * x[j];
        }
    }

    return NULL;
}

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

/* Function to create a matrix and store it in a binary file */
void create_matrix(const char *filename, int rows, int cols) {
    FILE *file = fopen(filename, "wb");
    if (file == NULL) {
        fprintf(stderr, "Error: Cannot open file %s for writing\n", filename);
        exit(EXIT_FAILURE);
    }

    fwrite(&rows, sizeof(int), 1, file);
    fwrite(&cols, sizeof(int), 1, file);

    srand(time(NULL) + getpid());

    for (int i = 0; i < rows * cols; i++) {
        double value = (double)rand() / RAND_MAX * 99;
        fwrite(&value, sizeof(double), 1, file);
    }

    fclose(file);
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <file_name> <rows> <cols>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    const char *filename = argv[1];
    int rows = atoi(argv[2]);
    int cols = atoi(argv[3]);

    if (rows <= 0 || cols <= 0) {
        fprintf(stderr, "Error: Rows and columns must be positive integers\n");
        exit(EXIT_FAILURE);
    }

    create_matrix(filename, rows, cols);
    return 0;
}

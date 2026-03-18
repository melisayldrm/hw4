#include <stdio.h>
#include <stdlib.h>

static void checked_fread(void *ptr, size_t size, size_t count, FILE *stream, const char *msg) {
    if (fread(ptr, size, count, stream) != count) {
        fprintf(stderr, "Error: Failed to read %s\n", msg);
        exit(EXIT_FAILURE);
    }
}

/* Function to read and print a matrix from a binary file */
void print_matrix(const char *filename) {
    FILE *file = fopen(filename, "rb");
    if (file == NULL) {
        fprintf(stderr, "Error: Cannot open file %s for reading\n", filename);
        exit(EXIT_FAILURE);
    }

    int rows, cols;
    checked_fread(&rows, sizeof(int), 1, file, "row count");
    checked_fread(&cols, sizeof(int), 1, file, "column count");

    printf("\nMatrix %s (%d x %d):\n", filename, rows, cols);
    double value;

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            checked_fread(&value, sizeof(double), 1, file, "matrix value");
            printf("%.04f  ", value);
        }
        printf("\n");
    }

    fclose(file);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <file_name>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    print_matrix(argv[1]);

    return 0;
}

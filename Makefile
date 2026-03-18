# Compiler
CC = gcc
CFLAGS = -Wall -Wextra -O2

# Executables
BINARIES = make_matrix print_matrix matrix_matrix pth_matrix_matrix omp_matrix_matrix

all: $(BINARIES)

make_matrix: make_matrix.c
	$(CC) $(CFLAGS) -o $@ $<

print_matrix: print_matrix.c
	$(CC) $(CFLAGS) -o $@ $<

matrix_matrix: matrix_matrix.c
	$(CC) $(CFLAGS) -o $@ $<

pth_matrix_matrix: pth_matrix_matrix.c quinn_macros.h
	$(CC) $(CFLAGS) -pthread -o $@ $<

omp_matrix_matrix: omp_matrix_matrix.c
	$(CC) $(CFLAGS) -fopenmp -o $@ $<

clean:
	rm -f $(BINARIES) *.o

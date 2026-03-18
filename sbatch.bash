#!/bin/bash
#SBATCH --job-name="matrix_matrix_experiment"
#SBATCH --output="matrix_matrix_experiment.%j.%N.out"
#SBATCH --partition=compute
#SBATCH --nodes=1
#SBATCH --ntasks-per-node=1
#SBATCH --cpus-per-task=128
#SBATCH --mem=128GB
#SBATCH --account=ccu108
#SBATCH --export=ALL
#SBATCH --time=05:00:00

set -euo pipefail

module purge
module load cpu
module load slurm
module load gcc/10.2.0

echo "Starting Matrix-Matrix Multiplication Experiments"

make clean
make all

RESULTS_FILE="results.csv"
echo "Implementation,N,Threads,Overall_Time,Compute_Time,IO_Time" > "$RESULTS_FILE"

MATRIX_SIZES=(256 512 1024 2048 4096)
THREAD_COUNTS=(1 2 4 8 16 32 64 128)

for N in "${MATRIX_SIZES[@]}"; do
    echo "Generating matrices for N=$N"
    ./make_matrix "A_${N}.bin" "$N" "$N"
    ./make_matrix "B_${N}.bin" "$N" "$N"

    echo "Running serial matrix multiplication for N=$N"
    SERIAL_OUTPUT=$(./matrix_matrix "A_${N}.bin" "B_${N}.bin" "C_serial_${N}.bin")
    serial_overall=$(echo "$SERIAL_OUTPUT" | grep "TIMING_RESULT Overall" | awk '{print $3}')
    serial_compute=$(echo "$SERIAL_OUTPUT" | grep "TIMING_RESULT Work" | awk '{print $3}')
    serial_io=$(echo "$SERIAL_OUTPUT" | grep "TIMING_RESULT I/O" | awk '{print $3}')
    echo "serial,$N,1,$serial_overall,$serial_compute,$serial_io" >> "$RESULTS_FILE"

    for P in "${THREAD_COUNTS[@]}"; do
        echo "Running pthread matrix multiplication for N=$N with P=$P"
        PTH_OUTPUT=$(./pth_matrix_matrix "A_${N}.bin" "B_${N}.bin" "C_pth_${N}_${P}.bin" "$P")
        pth_overall=$(echo "$PTH_OUTPUT" | grep "TIMING_RESULT Overall" | awk '{print $3}')
        pth_compute=$(echo "$PTH_OUTPUT" | grep "TIMING_RESULT Work" | awk '{print $3}')
        pth_io=$(echo "$PTH_OUTPUT" | grep "TIMING_RESULT I/O" | awk '{print $3}')
        echo "threads,$N,$P,$pth_overall,$pth_compute,$pth_io" >> "$RESULTS_FILE"
    done

    for P in "${THREAD_COUNTS[@]}"; do
        echo "Running OpenMP matrix multiplication for N=$N with P=$P"
        OMP_OUTPUT=$(./omp_matrix_matrix "A_${N}.bin" "B_${N}.bin" "C_omp_${N}_${P}.bin" "$P")
        omp_overall=$(echo "$OMP_OUTPUT" | grep "TIMING_RESULT Overall" | awk '{print $3}')
        omp_compute=$(echo "$OMP_OUTPUT" | grep "TIMING_RESULT Work" | awk '{print $3}')
        omp_io=$(echo "$OMP_OUTPUT" | grep "TIMING_RESULT I/O" | awk '{print $3}')
        echo "openmp,$N,$P,$omp_overall,$omp_compute,$omp_io" >> "$RESULTS_FILE"
    done
done

echo "All experiments completed. Results saved in $RESULTS_FILE"
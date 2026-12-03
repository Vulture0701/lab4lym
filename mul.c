/*
 * mul.c - Matrix multiply C = A * B
 *
 * Each multiply function must have a prototype of the form:
 * void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);
 *
 * A multiply function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

/*
 * mul_submit - This is the solution multiply function that you will be
 *     graded on for Part C of the assignment. Do not change the
 *     description string "Multiply submission", as the driver searches
 *     for that string to identify the multiply function to be graded.
 *     C starts out holding garbage, so every element of C must be written.
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int c0, c1, c2, c3, c4, c5, c6, c7, t0;
    for(int i = 0; i < N; i++){
        for(int j = 0; j < N; j++){
            C[i][j] = 0;
        }
    }
    
    for(int i = 0; i < N; i += 8){
        for(int j = 0; j < M; j += 8){
            for(int k = 0; k < N; k += 8){

                for(int p = i; p < i + 8; p++){
                    c0 = C[p][k];
                    c1 = C[p][k + 1];
                    c2 = C[p][k + 2];
                    c3 = C[p][k + 3];
                    c4 = C[p][k + 4];
                    c5 = C[p][k + 5];
                    c6 = C[p][k + 6];
                    c7 = C[p][k + 7];

                    for(int q = j; q < j + 8; q++){
                        t0 = A[p][q];
                        c0 += t0 * B[q][k];
                        c1 += t0 * B[q][k + 1];
                        c2 += t0 * B[q][k + 2];
                        c3 += t0 * B[q][k + 3];
                        c4 += t0 * B[q][k + 4];
                        c5 += t0 * B[q][k + 5];
                        c6 += t0 * B[q][k + 6];
                        c7 += t0 * B[q][k + 7];
                    }
                    C[p][k] = c0;
                    C[p][k + 1] = c1;
                    C[p][k + 2] = c2;
                    C[p][k + 3] = c3;
                    C[p][k + 4] = c4;
                    C[p][k + 5] = c5;
                    C[p][k + 6] = c6;
                    C[p][k + 7] = c7;
                }
            }
        }
    }
}

/*
 * mul - A simple baseline multiply function, not optimized for the cache.
 */
char mul_desc[] = "Simple i-j-k multiply";
void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            tmp = 0;
            for (k = 0; k < M; k++)
                tmp += A[i][k] * B[k][j];
            C[i][j] = tmp;
        }
    }
}

/*
 * registerFunctions - This function registers your multiply functions
 *     with the driver. At runtime, the driver will evaluate each of the
 *     registered functions and summarize their performance. This is a
 *     handy way to experiment with different multiply strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerMulFunction(mul_submit, mul_submit_desc);

    /* Register any additional multiply functions */
    registerMulFunction(mul, mul_desc);
}

/*
 * is_mul - This helper function checks if C is the product of A and B.
 *     You can check the correctness of your multiply by calling it
 *     before returning from the multiply function.
 */
int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, num;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            num = 0;
            for (k = 0; k < M; k++)
                num += A[i][k] * B[k][j];
            if (num != C[i][j])
                return 0;
        }
    }
    return 1;
}

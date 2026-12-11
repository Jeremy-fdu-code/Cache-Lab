/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/*
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded.
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int t[8];  // 32 和 64 两个分支复用这 8 个临时位置

    // 32 x 32。先选 8 x 8 小块，再逐行处理。
    if (M == 32 && N == 32) {
        for (int ii = 0; ii < N; ii += 8) {
            for (int jj = 0; jj < M; jj += 8) {
                // (ii, jj) 是 A 中小块的左上角。r 和 c 从小块内部的 0 开始数。
                for (int r = 0; r < 8; ++r) {
                    // 固定 A 的行号，先横着读完 8 个数。
                    for (int c = 0; c < 8; ++c) {
                        t[c] = A[ii + r][jj + c];
                    }
                    // 固定 B 的列号，再竖着写入这 8 个数。
                    for (int c = 0; c < 8; ++c) {
                        B[jj + c][ii + r] = t[c];
                    }
                }
            }
        }
        return;
    }

    // 64 x 64。相隔 4 行的两段 B 会占用同一个缓存组。
    if (M == 64 && N == 64) {
        for (int ii = 0; ii < N; ii += 8) {
            for (int jj = 0; jj < M; jj += 8) {
                // 第一步，读 A 上面 4 行。B 左上写最终值，B 右上暂存 A 右上的数。
                for (int r = 0; r < 4; ++r) {
                    for (int c = 0; c < 8; ++c) {
                        t[c] = A[ii + r][jj + c];
                    }
                    for (int c = 0; c < 4; ++c) {
                        B[jj + c][ii + r] = t[c];
                        B[jj + c][ii + 4 + r] = t[4 + c];
                    }
                }

                // 第二步，c 每次选中 B 的两行，块内行号为 c 和 c + 4。
                // 以 A[i][j] = 100 * i + j、ii = jj = 0、c = 2 为例。
                for (int c = 0; c < 4; ++c) {
                    // 先保存 B 第 2 行右半段。t[1] 得到 106。
                    for (int r = 0; r < 4; ++r) {
                        t[r] = B[jj + c][ii + 4 + r];
                    }
                    // 读 A 第 2 列下半段。t[5] 得到 502。
                    for (int r = 0; r < 4; ++r) {
                        t[4 + r] = A[ii + 4 + r][jj + c];
                    }
                    // 写完 B 第 2 行。B[2][5] 变成 502，106 仍在 t[1]。
                    for (int r = 0; r < 4; ++r) {
                        B[jj + c][ii + 4 + r] = t[4 + r];
                    }
                    // 再去写 B 第 6 行的左半段。106 到达 B[6][1]。
                    for (int r = 0; r < 4; ++r) {
                        B[jj + 4 + c][ii + r] = t[r];
                    }
                }

                // 第三步，转置右下 4 x 4。行号和列号都从 4 开始。
                for (int r = 4; r < 8; ++r) {
                    for (int c = 4; c < 8; ++c) {
                        t[c] = A[ii + r][jj + c];
                    }
                    for (int c = 4; c < 8; ++c) {
                        B[jj + c][ii + r] = t[c];
                    }
                }
            }
        }
        return;
    }

    // 61 x 67 和其他尺寸。i < N 与 j < M 让最后一块只处理矩阵内的元素。
    for (int jj = 0; jj < M; jj += 16) {
        for (int ii = 0; ii < N; ii += 16) {
            for (int i = ii; i < N && i < ii + 16; ++i) {
                for (int j = jj; j < M && j < jj + 16; ++j) {
                    B[j][i] = A[i][j];
                }
            }
        }
    }
}

/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }

}

/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);

    /* Register any additional transpose functions */
    registerTransFunction(trans, trans_desc);

}

/*
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}


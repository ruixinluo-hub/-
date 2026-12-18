#define _CRT_SECURE_NO_WARNINGS
#include "graph.h"

/* ============================================================
 * Floyd（弗洛伊德）算法：一次求出任意两点之间的最短距离
 * 时间复杂度 O(n^3)，空间复杂度 O(n^2)；可以有向图也可以无向图
 * ============================================================ */

/* 参数：
 *   g    : 图（邻接矩阵）
 *   dist : 输出，n*n 的最短距离矩阵，dist[i*n+j] 表示顶点 i 到 j 的最短距离
 *   next : 输出，n*n 的“后继”矩阵，next[i*n+j] 表示 i 到 j 的最短路径上 i 后面那个顶点；
 *          -1 表示不可达；i==j 时为 i 自己
 * 返回值：GRAPH_OK 或 GRAPH_ERR_NEGCYCLE / GRAPH_ERR_FORMAT
 */
int floydAllPairs(const Graph *g, int *dist, int *next)
{
    int n, i, j, k;

    if (g == NULL || dist == NULL || next == NULL || g->n <= 0) return GRAPH_ERR_FORMAT;
    n = g->n;

    /* 第 1 步：初始化（相当于 D(-1)） */
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            int w = g->w[(size_t)i * n + j];
            if (i == j) {
                dist[(size_t)i * n + j] = 0;      /* 自己到自己距离为 0 */
                next[(size_t)i * n + j] = i;
            } else if (w >= GRAPH_INF) {
                dist[(size_t)i * n + j] = GRAPH_INF;   /* 没有直接的路 */
                next[(size_t)i * n + j] = -1;
            } else {
                dist[(size_t)i * n + j] = w;           /* 有直接的路 */
                next[(size_t)i * n + j] = j;
            }
        }
    }

    /* 第 2 步：以 k 为中转，三重循环。
       k 必须放在最外层：第 k 轮结束后 dist 允许经过的中间点只有 0..k */
    for (k = 0; k < n; k++) {
        for (i = 0; i < n; i++) {
            int dik = dist[(size_t)i * n + k];
            if (dik >= GRAPH_INF) continue;            /* i 到不了 k，没法用 k 中转 */
            for (j = 0; j < n; j++) {
                int dkj = dist[(size_t)k * n + j];
                int sum;
                if (dkj >= GRAPH_INF) continue;        /* k 到不了 j */
                sum = dik + dkj;                       /* INF 取 0x3f3f3f3f，两个相加不会溢出 */
                if (sum < dist[(size_t)i * n + j]) {
                    dist[(size_t)i * n + j] = sum;
                    next[(size_t)i * n + j] = next[(size_t)i * n + k];  /* 记下 i 后面的那一站 */
                }
            }
        }
    }

    /* 第 3 步：检查负权回路（dist[i][i] < 0 说明绕一圈反而更短） */
    for (i = 0; i < n; i++) {
        if (dist[(size_t)i * n + i] < 0) return GRAPH_ERR_NEGCYCLE;
    }
    return GRAPH_OK;
}

/* 根据 next 矩阵还原 s -> t 的最短路径（顶点下标从 0 开始）。
 * path 至少要有 n 个元素；返回路径上的顶点个数；不可达返回 0。 */
int floydPath(const int *next, int n, int s, int t, int *path)
{
    int len = 0, cur = s, guard = 0;

    if (next == NULL || path == NULL || n <= 0) return 0;
    if (s < 0 || t < 0 || s >= n || t >= n) return 0;

    path[len++] = s;                 /* 起点 */
    while (cur != t) {
        int nx = next[(size_t)cur * n + t];
        if (nx < 0) return 0;        /* 不可达 */
        if (++guard > n) return 0;   /* 保险：正常情况下不会绕超过 n 个顶点 */
        path[len++] = nx;
        cur = nx;
    }
    return len;
}

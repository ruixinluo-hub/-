/*
 * E · 胡哲槐：用 Prim 算法求连通无向图的最小生成树。
 * 每次从树内到树外的道路中选最短的一条，让一个新顶点加入。
 * 邻接矩阵实现：时间复杂度 O(n²)，辅助空间 O(n)。
 */
#include <stddef.h>
#include "prim.h"

PrimResult prim(Mat_Graph *G, int start)
{
    PrimResult result = {0};  /* 初始状态 MST_INVALID，选边数和总代价均为 0 */
    int weight[MAXSIZE];      /* 树外顶点到树的最小直接边权，0 表示已在树内 */
    int vex_index[MAXSIZE];   /* 这条最小边在树内的端点下标 */
    int min;                  /* 本轮最小边权 */
    int i, j, k;              /* i 控制轮次，j 扫描顶点，k 是本轮新顶点 */
    int n, root;

    /* 一、检查起点和图的方向。即使单独调用，也要拒绝有向图。 */
    if (G == NULL || G->vertex_num < 1 || G->vertex_num > MAXSIZE)
        return result;
    n = G->vertex_num;
    if (start < 1 || start > n)
        return result;
    root = start - 1;         /* 顶点编号从 1 开始，矩阵下标从 0 开始 */

    for (i = 0; i < n; ++i) {
        for (j = i + 1; j < n; ++j) {
            int a = G->arc[i][j];
            int b = G->arc[j][i];
            if (a < 0 || b < 0)
                return result;
            /* 与 Kruskal 一致，非对角线上的 0 和 20000 都表示无边。 */
            if (a == 0) a = NO_EDGE;
            if (b == 0) b = NO_EDGE;
            if (a != b) {
                result.status = MST_DIRECTED;
                return result;
            }
        }
    }

    /* 二、开始时树里只有起点。没有直达道路的顶点，先保留为 NO_EDGE。 */
    for (i = 0; i < n; ++i) {
        weight[i] = G->arc[root][i];
        if (weight[i] == 0) weight[i] = NO_EDGE;
        vex_index[i] = root;
    }
    weight[root] = 0;

    /* 三、已有一个顶点，还需选 n-1 条边。单顶点图会直接跳过循环。 */
    for (i = 1; i < n; ++i) {
        k = -1;  /* 尚未找到候选顶点 */
        min = NO_EDGE;
        for (j = 0; j < n; ++j) {
            /* 首条有效边直接入选候选，避免把 20000 当作合法距离的上限。
               同权时保留先扫描到的顶点，使演示顺序稳定。 */
            if (weight[j] != 0 && weight[j] != NO_EDGE &&
                (k == -1 || weight[j] < min)) {
                min = weight[j];
                k = j;
            }
        }

        /* 树外仍有顶点，却没有跨出去的边，说明图不连通。 */
        if (k == -1) {
            result = (PrimResult){0};  /* 清除部分结果，防止误报总代价 */
            result.status = MST_DISCONNECTED;
            return result;
        }

        /* 四、先记录选边，再标记 k 已加入。打印时才把下标转回编号。 */
        result.edges[result.count].begin = vex_index[k];
        result.edges[result.count].end = k;
        result.edges[result.count].weight = min;
        ++result.count;
        result.total += min;
        weight[k] = 0;

        /* 五、只需检查新顶点 k 的道路。若能更便宜地接入 j，
           同时更新候选边权和来源。这里比较的是单条边的长度。 */
        for (j = 0; j < n; ++j) {
            if (weight[j] != 0 && G->arc[k][j] != 0 && G->arc[k][j] != NO_EDGE &&
                (weight[j] == NO_EDGE || G->arc[k][j] < weight[j])) {
                weight[j] = G->arc[k][j];
                vex_index[j] = k;
            }
        }
    }

    result.status = MST_OK;
    return result;
}

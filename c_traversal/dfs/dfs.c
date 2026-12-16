#include "dfs.h"

static int visited[MAXSIZE];

static void dfs_visit(const Mat_Graph *G, int i, int order[], int *count)
{
    visited[i] = 1;                /* 标记当前顶点 i 已被访问 */
    order[(*count)++] = G->vertex[i];

    for (int j = 0; j < G->vertex_num; ++j) {
        EdgeType w = G->arc[i][j];

        /*
         * i 和 j 之间有边且 j 未访问时，立即向下递归。
         * j 从 0 递增对应顶点编号从小到大，与课件期望顺序一致。
         */
        if (w != 0 && w != NO_EDGE && visited[j] == 0)
            dfs_visit(G, j, order, count);
    }
}

int dfs(const Mat_Graph *G, int start, int order[])
{
    int count = 0;
    int i;

    if (!G || !order || G->vertex_num < 1 || G->vertex_num > MAXSIZE ||
        start < 1 || start > G->vertex_num)
        return 0;

    for (i = 0; i < G->vertex_num; ++i)
        visited[i] = 0;

    dfs_visit(G, start - 1, order, &count);
    return count;
}

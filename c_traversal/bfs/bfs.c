#include "bfs.h"

static int visited[MAXSIZE];
static int queue[MAXSIZE];

int bfs(const Mat_Graph *G, int start, int order[])
{
    int front = 0;
    int rear = 0;
    int count = 0;
    int i;

    if (!G || !order || G->vertex_num < 1 || G->vertex_num > MAXSIZE ||
        start < 1 || start > G->vertex_num)
        return 0;

    for (i = 0; i < G->vertex_num; ++i)
        visited[i] = 0;

    i = start - 1;                 /* 顶点编号 1..n 转换为矩阵下标 0..n-1 */
    visited[i] = 1;                /* 起点标记已访问 */
    order[count++] = G->vertex[i];
    queue[rear++] = i;             /* 起点入队 */

    while (front < rear) {         /* 队列不为空 */
        i = queue[front++];        /* 取出队头，队头后移 */
        for (int j = 0; j < G->vertex_num; ++j) {
            EdgeType w = G->arc[i][j];

            /*
             * 保留手写稿“按 j 从小到大找邻接点”的结构。
             * 有权矩阵中只要有边且不是 NO_EDGE 就可通行，距离不参与访问顺序。
             */
            if (w != 0 && w != NO_EDGE && visited[j] == 0) {
                visited[j] = 1;    /* 入队时立即标记，避免重复入队 */
                order[count++] = G->vertex[j];
                queue[rear++] = j;
            }
        }
    }

    return count;
}

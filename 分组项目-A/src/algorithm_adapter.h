#ifndef ALGORITHM_ADAPTER_H
#define ALGORITHM_ADAPTER_H

#include "graph.h"

#define ADAPTER_MAX_VERTICES 100

/* 适配层状态：只描述调用结果，不改变各算法内部逻辑。 */
typedef enum {
    ADAPTER_OK = 0,
    ADAPTER_DIRECTED,
    ADAPTER_DISCONNECTED,
    ADAPTER_INVALID
} AdapterStatus;

/* 最小生成树结果，from/to 为界面 g.name 使用的 0 起下标。 */
typedef struct {
    int from[ADAPTER_MAX_VERTICES - 1];
    int to[ADAPTER_MAX_VERTICES - 1];
    int weight[ADAPTER_MAX_VERTICES - 1];
    int count;
    long long total;
} AdapterMstResult;

/* Dijkstra 路径结果：path 为 0 起顶点下标，包含起点和终点。 */
typedef struct {
    int path[ADAPTER_MAX_VERTICES];
    int count;
    int distance;
} AdapterPathResult;

#ifdef __cplusplus
extern "C" {
#endif

int adapter_bfs(const Graph *g, int start, int order[], int *count);
int adapter_dfs(const Graph *g, int start, int order[], int *count);
AdapterStatus adapter_dijkstra(const Graph *g, int start, int target,
                               AdapterPathResult *result);
AdapterStatus adapter_prim(const Graph *g, int start, AdapterMstResult *result);
AdapterStatus adapter_kruskal(const Graph *g, AdapterMstResult *result);
const char *adapter_mst_message(AdapterStatus status);

#ifdef __cplusplus
}
#endif

#endif

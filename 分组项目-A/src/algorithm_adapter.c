#define _CRT_SECURE_NO_WARNINGS
#include "algorithm_adapter.h"
#include "../../f_mst/kruskal.h"
#include "../../e_prim/prim.h"
#include <string.h>

/* C、D 的算法文件直接对外提供以下函数。 */
int bfs(Mat_Graph *G, int start, int order[]);
int dfs(Mat_Graph *G, int start, int order[]);
void dijkstra(Mat_Graph *G, int begin);
extern int distance[MAXSIZE];
extern int path[MAXSIZE];

/* 把界面使用的动态 Graph 完整复制成算法模块使用的 Mat_Graph。 */
static int graph_to_mat(const Graph *g, Mat_Graph *mg)
{
    int i, j;
    if (g == NULL || mg == NULL || g->w == NULL ||
        g->n < 1 || g->n > MAXSIZE)
        return 0;

    memset(mg, 0, sizeof(*mg));
    mg->vertex_num = g->n;
    mg->edge_num = 0;
    for (i = 0; i < g->n; ++i) {
        mg->vertex[i] = i + 1;
        for (j = 0; j < g->n; ++j) {
            int w = g->w[(size_t)i * (size_t)g->n + (size_t)j];
            if (i == j) w = 0;
            else if (w <= 0 || w >= GRAPH_INF) w = NO_EDGE;
            mg->arc[i][j] = w;
            if (i != j && w != NO_EDGE && w != 0) {
                if (g->directed) {
                    ++mg->edge_num;
                } else if (i < j) {
                    ++mg->edge_num;
                }
            }
        }
    }
    return 1;
}

static AdapterStatus map_mst_status(MstStatus status)
{
    switch (status) {
    case MST_OK:           return ADAPTER_OK;
    case MST_DIRECTED:     return ADAPTER_DIRECTED;
    case MST_DISCONNECTED: return ADAPTER_DISCONNECTED;
    default:               return ADAPTER_INVALID;
    }
}

/* BFS：返回的 order[] 是 1 起的顶点编号。 */
int adapter_bfs(const Graph *g, int start, int order[], int *count)
{
    Mat_Graph mg;
    int n;
    if (order == NULL || count == NULL || !graph_to_mat(g, &mg) ||
        start < 1 || start > g->n)
        return 0;
    n = bfs(&mg, start, order);
    *count = n;
    return n > 0;
}

/* DFS：返回的 order[] 是 1 起的顶点编号。 */
int adapter_dfs(const Graph *g, int start, int order[], int *count)
{
    Mat_Graph mg;
    int n;
    if (order == NULL || count == NULL || !graph_to_mat(g, &mg) ||
        start < 1 || start > g->n)
        return 0;
    n = dfs(&mg, start, order);
    *count = n;
    return n > 0;
}

/* Dijkstra：界面传 1 起编号，D 的函数要求 0 起 begin。 */
AdapterStatus adapter_dijkstra(const Graph *g, int start, int target,
                               AdapterPathResult *result)
{
    Mat_Graph mg;
    int reversed[ADAPTER_MAX_VERTICES];
    int len = 0;
    int cur;
    int i;

    if (result == NULL || !graph_to_mat(g, &mg) ||
        start < 1 || start > g->n || target < 1 || target > g->n)
        return ADAPTER_INVALID;
    memset(result, 0, sizeof(*result));
    dijkstra(&mg, start - 1);
    if (distance[target - 1] == 0x7fffffff)
        return ADAPTER_DISCONNECTED;

    cur = target - 1;
    while (cur != -1 && len < ADAPTER_MAX_VERTICES) {
        reversed[len++] = cur;
        if (cur == start - 1) break;
        cur = path[cur];
    }
    if (len == 0 || reversed[len - 1] != start - 1)
        return ADAPTER_DISCONNECTED;

    result->distance = distance[target - 1];
    for (i = len - 1; i >= 0; --i)
        result->path[result->count++] = reversed[i];
    return ADAPTER_OK;
}

/* Prim：直接调用 E 的 prim，按值结果转换成界面结果。 */
AdapterStatus adapter_prim(const Graph *g, int start, AdapterMstResult *result)
{
    Mat_Graph mg;
    PrimResult p;
    int i;
    if (result == NULL || !graph_to_mat(g, &mg) ||
        start < 1 || start > g->n)
        return ADAPTER_INVALID;
    memset(result, 0, sizeof(*result));
    p = prim(&mg, start);
    result->count = p.count;
    result->total = p.total;
    for (i = 0; i < p.count; ++i) {
        result->from[i] = p.edges[i].begin;
        result->to[i] = p.edges[i].end;
        result->weight[i] = p.edges[i].weight;
    }
    return map_mst_status(p.status);
}

/* Kruskal：调用 F 的 kruskal，再从 kruskal_result() 读取本次结果。 */
AdapterStatus adapter_kruskal(const Graph *g, AdapterMstResult *result)
{
    Mat_Graph mg;
    const KruskalResult *r;
    int i;
    if (result == NULL || !graph_to_mat(g, &mg))
        return ADAPTER_INVALID;
    memset(result, 0, sizeof(*result));
    kruskal(&mg);
    r = kruskal_result();
    result->count = r->count;
    result->total = r->total;
    for (i = 0; i < r->count; ++i) {
        result->from[i] = r->edges[i].begin;
        result->to[i] = r->edges[i].end;
        result->weight[i] = r->edges[i].weight;
    }
    return map_mst_status(r->status);
}

const char *adapter_mst_message(AdapterStatus status)
{
    switch (status) {
    case ADAPTER_DIRECTED:
        return "当前所给图是有向图，没有最小生成树";
    case ADAPTER_DISCONNECTED:
        return "该无向图不连通，无法生成覆盖所有顶点的最小生成树";
    case ADAPTER_INVALID:
        return "图数据无效，或顶点数量超过算法模块支持的 100 个";
    default:
        return "";
    }
}

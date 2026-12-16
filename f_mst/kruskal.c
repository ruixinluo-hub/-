#include "kruskal.h"
#include <stdint.h>
#include <stdlib.h>

typedef struct {
    int parent;
    int rank;
} Subset;

/* 路径减半，沿途把节点接到祖父节点上。 */
static int root(Subset *sets, int x)
{
    while (sets[x].parent != x) {
        sets[x].parent = sets[sets[x].parent].parent;
        x = sets[x].parent;
    }
    return x;
}

/* 两个端点已在同一棵树中时，加入该边必然成环。 */
static int merge(Subset *sets, int a, int b)
{
    a = root(sets, a);
    b = root(sets, b);
    if (a == b) return 0;
    if (sets[a].rank < sets[b].rank) {
        sets[a].parent = b;
    } else {
        sets[b].parent = a;
        if (sets[a].rank == sets[b].rank) ++sets[a].rank;
    }
    return 1;
}

/* 同权时按较小端点、较大端点依次比较，使演示顺序可复现。 */
static int compare_edges(const void *left, const void *right)
{
    const MstEdge *a = left, *b = right;
    if (a->weight != b->weight) return a->weight < b->weight ? -1 : 1;
    if (a->u != b->u) return a->u < b->u ? -1 : 1;
    return (a->v > b->v) - (a->v < b->v);
}

MstResult mst_kruskal(const MstGraph *g, MstTrace trace, void *user)
{
    MstResult result = { MST_INVALID, 0, 0, NULL };
    if (!g || g->n < 1 || !g->weight) return result;
    if (g->directed) {
        result.status = MST_DIRECTED;
        return result;
    }

    const size_t n = (size_t)g->n;
    size_t m = 0;
    /* 先检查方向并数边，稀疏图无需分配 n² 条边的空间。 */
    for (int u = 1; u < g->n; ++u) {
        for (size_t v = (size_t)u + 1; v <= n; ++v) {
            int w = g->weight(g->data, u, (int)v);
            if (w != g->weight(g->data, (int)v, u)) {
                result.status = MST_DIRECTED;
                return result;
            }
            if (w != MST_NO_EDGE) {
                if (m == SIZE_MAX / sizeof(MstEdge)) {
                    result.status = MST_NO_MEMORY;
                    return result;
                }
                ++m;
            }
        }
    }
    if (n == 1) {
        result.status = MST_OK;
        return result;
    }
    if (m < n - 1) {
        result.status = MST_DISCONNECTED;
        return result;
    }

    result.status = MST_NO_MEMORY;
    if (n + 1 > SIZE_MAX / sizeof(Subset)) return result;
    Subset *sets = calloc(n + 1, sizeof(*sets));
    MstEdge *sorted = malloc(m * sizeof(*sorted));
    MstEdge *chosen = malloc((n - 1) * sizeof(*chosen));
    if (!sets || !sorted || !chosen) goto cleanup;

    size_t k = 0;
    for (size_t u = 1; u <= n; ++u) {
        sets[u].parent = (int)u;
        for (size_t v = u + 1; v <= n; ++v) {
            int w = g->weight(g->data, (int)u, (int)v);
            if (w != MST_NO_EDGE) {
                if (k == m) { result.status = MST_INVALID; goto cleanup; }
                sorted[k++] = (MstEdge){ (int)u, (int)v, w };
            }
        }
    }
    qsort(sorted, k, sizeof(*sorted), compare_edges);

    int count = 0;
    long long total = 0;
    for (size_t i = 0; i < k && count < g->n - 1; ++i) {
        MstEdge edge = sorted[i];
        int accepted = merge(sets, edge.u, edge.v);
        if (accepted) {
            chosen[count++] = edge;
            total += edge.weight;
        }
        if (trace) trace(user, edge, accepted, total);
    }

    /* 不把非连通图的部分森林当作完整结果交给界面。 */
    if (count == g->n - 1) {
        result = (MstResult){ MST_OK, count, total, chosen };
        chosen = NULL;
    } else {
        result.status = MST_DISCONNECTED;
    }
cleanup:
    free(chosen);
    free(sorted);
    free(sets);
    return result;
}

void mst_release(MstResult *result)
{
    if (result) {
        free(result->edges);
        *result = (MstResult){ MST_INVALID, 0, 0, NULL };
    }
}

const char *mst_message(MstStatus status)
{
    switch (status) {
    case MST_OK: return "最小生成树生成成功";
    case MST_DIRECTED: return "此图为有向图，没有最小生成树";
    case MST_DISCONNECTED: return "该无向图不连通，无法生成覆盖所有顶点的最小生成树";
    case MST_NO_MEMORY: return "内存不足，无法计算最小生成树";
    default: return "图数据无效";
    }
}

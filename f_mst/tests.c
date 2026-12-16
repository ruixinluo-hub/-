#include "kruskal.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 即使在 Release 模式下也执行全部检查。 */
#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr); exit(1); \
} } while (0)

/* 模拟 A 提供的从 1 开始的二维数组。 */
typedef struct { int w[5][5]; } TestMap;

static int lookup(const void *data, int u, int v)
{
    CHECK(u >= 1 && u <= 4 && v >= 1 && v <= 4);
    return ((const TestMap *)data)->w[u][v];
}

static void expect_failure(MstGraph *graph, MstStatus status)
{
    MstResult r = mst_kruskal(graph, NULL, NULL);
    CHECK(r.status == status);
    CHECK(!r.edges && !r.count && !r.total);
    mst_release(&r);
}

static void check_step(void *user, MstEdge edge, int accepted, long long total)
{
    int *step = user;
    const int costs[] = {1, 3, 3, 7};
    CHECK(*step < 4 && edge.weight == *step + 1);
    CHECK(accepted == (*step != 2) && total == costs[*step]);
    if (!accepted) CHECK(edge.u == 1 && edge.v == 3);
    ++*step;
}

static void test_contract(void)
{
    TestMap map = {0};
    MstGraph g = {4, 0, &map, lookup};
    expect_failure(NULL, MST_INVALID);
    g.n = 0;
    expect_failure(&g, MST_INVALID);
    g.n = 4;
    g.directed = 1;
    expect_failure(&g, MST_DIRECTED);
    g.directed = 0;
    map.w[4][3] = 1;
    expect_failure(&g, MST_DIRECTED);
    CHECK(strcmp(mst_message(MST_DIRECTED), "此图为有向图，没有最小生成树") == 0);

    map.w[4][3] = 0;
    MstResult r = mst_kruskal(&g, NULL, NULL);
    CHECK(r.status == MST_OK && r.count == 3 && r.total == 0);
    for (int i = 0; i < 3; ++i)
        CHECK(r.edges[i].u == 1 && r.edges[i].v == i + 2);
    mst_release(&r);
    mst_release(&r);

    map.w[1][2] = map.w[2][1] = 1;
    map.w[2][3] = map.w[3][2] = 2;
    map.w[1][3] = map.w[3][1] = 3;
    map.w[3][4] = map.w[4][3] = 4;
    map.w[1][4] = map.w[4][1] = MST_NO_EDGE;
    map.w[2][4] = map.w[4][2] = MST_NO_EDGE;
    int steps = 0;
    r = mst_kruskal(&g, check_step, &steps);
    CHECK(r.status == MST_OK && r.total == 7 && steps == 4);
    mst_release(&r);

    g.n = 3;
    map.w[1][2] = map.w[2][1] = INT_MAX;
    map.w[2][3] = map.w[3][2] = INT_MAX;
    map.w[1][3] = map.w[3][1] = MST_NO_EDGE;
    r = mst_kruskal(&g, NULL, NULL);
    CHECK(r.status == MST_OK && r.total == 2LL * INT_MAX);
    mst_release(&r);
}

/* 4 个顶点选 3 条边，若从顶点 1 能到达所有点，则构成一棵树。
   用可达性枚举作独立参照，不使用排序或并查集。 */
static int spans(const MstEdge *edges)
{
    int reached[5] = {0, 1};
    for (int pass = 0; pass < 3; ++pass) {
        for (int i = 0; i < 3; ++i) {
            int u = edges[i].u, v = edges[i].v;
            if (reached[u] || reached[v]) reached[u] = reached[v] = 1;
        }
    }
    return reached[2] && reached[3] && reached[4];
}

static void test_small_graphs(void)
{
    const int options[] = {MST_NO_EDGE, 1, 2};
    for (int code = 0; code < 729; ++code) {
        TestMap map = {0};
        MstEdge edges[6];
        int m = 0, digits = code;
        for (int u = 1; u <= 4; ++u) {
            for (int v = u + 1; v <= 4; ++v) {
                int w = options[digits % 3];
                digits /= 3;
                map.w[u][v] = map.w[v][u] = w;
                if (w != MST_NO_EDGE) edges[m++] = (MstEdge){u, v, w};
            }
        }
        int best = INT_MAX;
        for (int i = 0; i < m; ++i)
            for (int j = i + 1; j < m; ++j)
                for (int k = j + 1; k < m; ++k) {
                    MstEdge tree[] = {edges[i], edges[j], edges[k]};
                    int cost = edges[i].weight + edges[j].weight + edges[k].weight;
                    if (spans(tree) && cost < best) best = cost;
                }

        MstGraph g = {4, 0, &map, lookup};
        if (best == INT_MAX) {
            expect_failure(&g, MST_DISCONNECTED);
        } else {
            MstResult r = mst_kruskal(&g, NULL, NULL);
            CHECK(r.status == MST_OK && r.total == best && r.count == 3);
            int sum = 0;
            for (int i = 0; i < r.count; ++i) {
                MstEdge e = r.edges[i];
                CHECK(1 <= e.u && e.u < e.v && e.v <= 4);
                CHECK(map.w[e.u][e.v] == e.weight && e.weight != MST_NO_EDGE);
                sum += e.weight;
            }
            CHECK(sum == best && spans(r.edges));
            mst_release(&r);
        }
    }
}

int main(void)
{
    test_contract();
    test_small_graphs();
    puts("PASS: interface, trace, overflow and 729 four-vertex graphs");
    return 0;
}

/* 独立测试目标才定义 F_MST_TEST，避免主工程出现多个 main。 */
#ifdef F_MST_TEST
#include "kruskal.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 即使在 Release 模式下也执行全部检查。 */
#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr); exit(1); \
} } while (0)

/* 每次换图，包括失败时，都不能留下上一张图的选边和总价。 */
static void expect_failure(Mat_Graph *G, MstStatus status)
{
    kruskal(G);
    const KruskalResult *r = kruskal_result();
    CHECK(r->status == status);
    CHECK(!r->count && !r->total && !r->scanned && !r->scanned_count);
}

static void test_contract(void)
{
    Mat_Graph g = {0};
    expect_failure(NULL, MST_INVALID);
    expect_failure(&g, MST_INVALID);
    g.vertex_num = MAXSIZE + 1;
    expect_failure(&g, MST_INVALID);

    /* 0 和 20000 都表示无路，正反两条道路权值不等则为有向图。 */
    g.vertex_num = 2;
    g.arc[0][1] = NO_EDGE;
    expect_failure(&g, MST_DISCONNECTED);
    g.arc[0][1] = 1;
    g.arc[1][0] = 2;
    expect_failure(&g, MST_DIRECTED);
    CHECK(strcmp(mst_message(MST_DIRECTED), "此图为有向图，没有最小生成树") == 0);
    g.arc[0][1] = g.arc[1][0] = -1;
    expect_failure(&g, MST_INVALID);

    /* 100 个顶点的完全图有 4950 条边。同权时应依次选 (0,1)..(0,99)。 */
    g.vertex_num = MAXSIZE;
    for (int i = 0; i < MAXSIZE; ++i) {
        g.vertex[i] = i + 1;
        for (int j = 0; j < MAXSIZE; ++j)
            g.arc[i][j] = i == j ? 0 : 1;
    }
    kruskal(&g);
    const KruskalResult *r = kruskal_result();
    CHECK(r->status == MST_OK && r->count == MAXSIZE - 1 && r->total == MAXSIZE - 1);
    for (int i = 0; i < r->count; ++i)
        CHECK(r->edges[i].begin == 0 && r->edges[i].end == i + 1);

    /* 第三条边成环，最后一条边上才接入第 4 个顶点。 */
    g.vertex_num = 4;
    g.arc[0][1] = g.arc[1][0] = 1;
    g.arc[1][2] = g.arc[2][1] = 2;
    g.arc[0][2] = g.arc[2][0] = 3;
    g.arc[2][3] = g.arc[3][2] = 4;
    g.arc[0][3] = g.arc[3][0] = NO_EDGE;
    g.arc[1][3] = g.arc[3][1] = NO_EDGE;
    kruskal(&g);
    CHECK(r->status == MST_OK && r->total == 7 && r->scanned_count == 4);
    CHECK(r->scanned[2].weight == 3 && r->edges[2].weight == 4);

    /* 直接距离可超过无边标记，累计值使用 long long。 */
    g.vertex_num = 3;
    g.arc[0][1] = g.arc[1][0] = INT_MAX;
    g.arc[1][2] = g.arc[2][1] = INT_MAX;
    g.arc[0][2] = g.arc[2][0] = NO_EDGE;
    kruskal(&g);
    CHECK(r->status == MST_OK && r->total == 2LL * INT_MAX);
}

/* 4 个顶点选 3 条边，若从顶点 1 能到达所有点，则构成一棵树。
   用可达性枚举作独立参照，不使用排序或并查集。 */
static int spans(const Edge *edges)
{
    int reached[4] = {1};
    for (int pass = 0; pass < 3; ++pass) {
        for (int i = 0; i < 3; ++i) {
            int u = edges[i].begin, v = edges[i].end;
            if (reached[u] || reached[v]) reached[u] = reached[v] = 1;
        }
    }
    return reached[1] && reached[2] && reached[3];
}

static void test_small_graphs(void)
{
    const int options[] = {NO_EDGE, 1, 2};
    for (int code = 0; code < 729; ++code) {
        Mat_Graph g = {0};
        g.vertex_num = 4;
        Edge edges[6];
        int m = 0, digits = code;
        for (int u = 0; u < 4; ++u) {
            for (int v = u + 1; v < 4; ++v) {
                int w = options[digits % 3];
                digits /= 3;
                g.arc[u][v] = g.arc[v][u] = w;
                if (w != NO_EDGE) edges[m++] = (Edge){u, v, w};
            }
        }
        int best = INT_MAX;
        for (int i = 0; i < m; ++i)
            for (int j = i + 1; j < m; ++j)
                for (int k = j + 1; k < m; ++k) {
                    Edge tree[] = {edges[i], edges[j], edges[k]};
                    int cost = edges[i].weight + edges[j].weight + edges[k].weight;
                    if (spans(tree) && cost < best) best = cost;
                }

        if (best == INT_MAX) {
            expect_failure(&g, MST_DISCONNECTED);
        } else {
            kruskal(&g);
            const KruskalResult *r = kruskal_result();
            CHECK(r->status == MST_OK && r->total == best && r->count == 3);
            int sum = 0;
            for (int i = 0; i < r->count; ++i) {
                Edge e = r->edges[i];
                CHECK(0 <= e.begin && e.begin < e.end && e.end < 4);
                CHECK(g.arc[e.begin][e.end] == e.weight && e.weight != NO_EDGE);
                sum += e.weight;
            }
            CHECK(sum == best && spans(r->edges));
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
#endif

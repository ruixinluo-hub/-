/* 仅定义 E_PRIM_TEST 时启用独立测试入口，不影响小组工程。 */
#include "prim.h"
#ifdef E_PRIM_TEST
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #expr); exit(1); \
} } while (0)

/* 每一步必须从树内连到一个新顶点，且边权与原图一致。 */
static void check_tree(Mat_Graph *G, int start, long long expected)
{
    PrimResult p = prim(G, start);
    int used[MAXSIZE] = {0};
    long long sum = 0;
    CHECK(p.status == MST_OK && p.count == G->vertex_num - 1);
    used[start - 1] = 1;
    for (int i = 0; i < p.count; ++i) {
        Edge e = p.edges[i];
        CHECK(e.begin >= 0 && e.begin < G->vertex_num);
        CHECK(e.end >= 0 && e.end < G->vertex_num);
        CHECK(used[e.begin] && !used[e.end]);
        CHECK(e.weight > 0 && e.weight != NO_EDGE);
        CHECK(e.weight == G->arc[e.begin][e.end]);
        used[e.end] = 1;
        sum += e.weight;
    }
    kruskal(G);
    CHECK(kruskal_result()->status == MST_OK);
    CHECK(sum == expected && sum == p.total && sum == kruskal_result()->total);
}

int main(void)
{
    Mat_Graph G = {{1,2,3,4}, {
        {0,40,50,25}, {40,0,NO_EDGE,30},
        {50,NO_EDGE,0,20}, {25,30,20,0}}, 4, 5};
    PrimResult p = prim(&G, 1);
    CHECK(p.status == MST_OK && p.count == 3);
    CHECK(p.edges[0].end == 3 && p.edges[1].end == 2 && p.edges[2].end == 1);
    for (int start = 1; start <= 4; ++start) check_tree(&G, start, 75);
    CHECK(prim(NULL, 1).status == MST_INVALID);
    CHECK(prim(&G, 0).status == MST_INVALID && prim(&G, 5).status == MST_INVALID);
    G.arc[0][1] = 10;
    CHECK(prim(&G, 1).status == MST_DIRECTED);
    G.arc[0][1] = -1;
    CHECK(prim(&G, 1).status == MST_INVALID);
    G.vertex_num = 0;
    CHECK(prim(&G, 1).status == MST_INVALID);
    G.vertex_num = MAXSIZE + 1;
    CHECK(prim(&G, 1).status == MST_INVALID);
    G.vertex_num = 1;
    check_tree(&G, 1, 0);
    G = (Mat_Graph){0};
    G.vertex_num = MAXSIZE;
    for (int i = 1; i < MAXSIZE; ++i)
        G.arc[i-1][i] = G.arc[i][i-1] = INT_MAX;
    G.arc[0][2] = NO_EDGE;
    check_tree(&G, MAXSIZE, (long long)INT_MAX * (MAXSIZE - 1));
    G.arc[5][6] = G.arc[6][5] = NO_EDGE;
    p = prim(&G, 1);
    CHECK(p.status == MST_DISCONNECTED && p.count == 0 && p.total == 0);
    puts("Prim tests passed.");
    return 0;
}
#endif

#include "bfs/bfs.h"
#include "dfs/dfs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr); exit(1); \
} } while (0)

static void expect_order(const char *name, const int got[], int got_count,
                         const int want[], int want_count)
{
    int i;
    if (got_count != want_count) {
        fprintf(stderr, "FAIL %s: count %d, expected %d\n",
                name, got_count, want_count);
        exit(1);
    }
    for (i = 0; i < want_count; ++i) {
        if (got[i] != want[i]) {
            fprintf(stderr, "FAIL %s: position %d is %d, expected %d\n",
                    name, i, got[i], want[i]);
            exit(1);
        }
    }
}

static void load_small_graph(Mat_Graph *G, const EdgeType arc[4][4])
{
    int i;
    int j;
    memset(G, 0, sizeof(*G));
    G->vertex_num = 4;
    for (i = 0; i < G->vertex_num; ++i) {
        G->vertex[i] = i + 1;
        for (j = 0; j < G->vertex_num; ++j)
            G->arc[i][j] = arc[i][j];
    }
}

static void test_builtin_campus_maps(void)
{
    Mat_Graph G;
    int order[MAXSIZE];
    int want[MAXSIZE];
    int start;
    int i;

    create_graph(&G);
    CHECK(G.vertex_num == 7 && G.edge_num == 21);
    for (i = 0; i < G.vertex_num; ++i) CHECK(G.vertex[i] == i + 1);
    CHECK(G.arc[0][2] == 784 && G.arc[2][0] == 784);
    CHECK(G.arc[4][5] == 98 && G.arc[5][4] == 98);

    /*
     * 内置无向表是完全图：每个起点都能直达其余顶点。
     * 两条算法都按小编号优先，因此均先访问起点，再升序访问其余顶点。
     */
    for (start = 1; start <= G.vertex_num; ++start) {
        int n = 0;
        want[n++] = start;
        for (i = 1; i <= G.vertex_num; ++i)
            if (i != start) want[n++] = i;

        i = bfs(&G, start, order);
        CHECK(i == 7);
        expect_order("campus undirected BFS", order, i, want, n);

        i = dfs(&G, start, order);
        CHECK(i == 7);
        expect_order("campus undirected DFS", order, i, want, n);
    }

    create_directed_graph(&G);
    CHECK(G.vertex_num == 7 && G.edge_num == 14);
    CHECK(G.arc[0][5] == 723 && G.arc[5][0] == 723); /* 1 <-> 6 */
    CHECK(G.arc[1][2] == 265 && G.arc[2][1] == 265); /* 2 <-> 3 */
    CHECK(G.arc[0][1] == NO_EDGE && G.arc[1][0] == NO_EDGE);
    CHECK(G.arc[5][0] == 723 && G.arc[5][4] == 98);

    {
        static const int bfs_want[7][7] = {
            {1, 6, 7, 5, 4, 2, 3},
            {2, 3, 6, 7, 1, 5, 4},
            {3, 2, 7, 6, 4, 5, 1},
            {4, 2, 3, 6, 7, 1, 5},
            {5, 1, 4, 6, 7, 2, 3},
            {6, 1, 5, 7, 4, 2, 3},
            {7, 4, 5, 2, 3, 1, 6}
        };
        static const int dfs_want[7][7] = {
            {1, 6, 5, 4, 2, 3, 7},
            {2, 3, 7, 4, 5, 1, 6},
            {3, 2, 6, 1, 7, 4, 5},
            {4, 2, 3, 7, 5, 1, 6},
            {5, 1, 6, 7, 4, 2, 3},
            {6, 1, 7, 4, 2, 3, 5},
            {7, 4, 2, 3, 6, 1, 5}
        };

        for (start = 1; start <= 7; ++start) {
            i = bfs(&G, start, order);
            CHECK(i == 7);
            expect_order("campus directed BFS", order, i,
                         bfs_want[start - 1], 7);

            i = dfs(&G, start, order);
            CHECK(i == 7);
            expect_order("campus directed DFS", order, i,
                         dfs_want[start - 1], 7);
        }
    }
}

static void test_assignment_page34(void)
{
    /* 作业要求第 34 页的无向带权矩阵。 */
    static const EdgeType page34[4][4] = {
        {0, 40, 50, 25},
        {40, 0, NO_EDGE, 30},
        {50, NO_EDGE, 0, 20},
        {25, 30, 20, 0}
    };
    static const int from2_bfs[] = {2, 1, 4, 3};
    static const int from2_dfs[] = {2, 1, 3, 4};
    static const int from1_bfs[] = {1, 2, 3, 4};
    static const int from1_dfs[] = {1, 2, 4, 3};
    Mat_Graph G;
    int order[MAXSIZE];
    int count;

    load_small_graph(&G, page34);

    count = bfs(&G, 2, order);
    expect_order("page34 BFS from 2", order, count, from2_bfs, 4);
    count = dfs(&G, 2, order);
    expect_order("page34 DFS from 2", order, count, from2_dfs, 4);

    count = bfs(&G, 1, order);
    expect_order("page34 BFS from 1", order, count, from1_bfs, 4);
    count = dfs(&G, 1, order);
    expect_order("page34 DFS from 1", order, count, from1_dfs, 4);
}

static void test_assignment_page39(void)
{
    /*
     * 作业要求第 39 页的有向图：
     * 1->2,4；2->1,3；3->1,4；4 无出边。
     * 遍历只判断可达性，用 1 表示有向边即可。
     */
    static const EdgeType page39[4][4] = {
        {0, 1, NO_EDGE, 1},
        {1, 0, 1, NO_EDGE},
        {1, NO_EDGE, 0, 1},
        {NO_EDGE, NO_EDGE, NO_EDGE, 0}
    };
    static const int from2_bfs[] = {2, 1, 3, 4};
    static const int from2_dfs[] = {2, 1, 4, 3};
    static const int from1_bfs[] = {1, 2, 4, 3};
    static const int from1_dfs[] = {1, 2, 3, 4};
    static const int from4[] = {4};
    Mat_Graph G;
    int order[MAXSIZE];
    int count;

    load_small_graph(&G, page39);

    count = bfs(&G, 2, order);
    expect_order("page39 BFS from 2", order, count, from2_bfs, 4);
    count = dfs(&G, 2, order);
    expect_order("page39 DFS from 2", order, count, from2_dfs, 4);

    count = bfs(&G, 1, order);
    expect_order("page39 BFS from 1", order, count, from1_bfs, 4);
    count = dfs(&G, 1, order);
    expect_order("page39 DFS from 1", order, count, from1_dfs, 4);

    /* 顶点 4 没有出边：只访问起点，不能自动从其他顶点重新开始。 */
    count = bfs(&G, 4, order);
    expect_order("page39 BFS from 4", order, count, from4, 1);
    count = dfs(&G, 4, order);
    expect_order("page39 DFS from 4", order, count, from4, 1);
}

static void test_weighted_chain_and_single_vertex(void)
{
    Mat_Graph G;
    int order[MAXSIZE];
    static const int chain[] = {1, 3, 2};
    static const int from2[] = {2};
    static const int alone[] = {1};
    int count;

    /* 有向带权链 1 -> 3 -> 2：权值不是 1，但存在边就必须访问。 */
    memset(&G, 0, sizeof(G));
    G.vertex_num = 3;
    G.edge_num = 2;
    G.vertex[0] = 1;
    G.vertex[1] = 2;
    G.vertex[2] = 3;
    G.arc[0][1] = NO_EDGE;
    G.arc[0][2] = 1234;
    G.arc[1][0] = NO_EDGE;
    G.arc[1][2] = NO_EDGE;
    G.arc[2][0] = NO_EDGE;
    G.arc[2][1] = 567;

    count = bfs(&G, 1, order);
    expect_order("weighted chain BFS", order, count, chain, 3);
    count = dfs(&G, 1, order);
    expect_order("weighted chain DFS", order, count, chain, 3);
    count = bfs(&G, 2, order);
    expect_order("directed chain cannot go backwards BFS", order, count, from2, 1);
    count = dfs(&G, 2, order);
    expect_order("directed chain cannot go backwards DFS", order, count, from2, 1);

    /* 单顶点图。 */
    memset(&G, 0, sizeof(G));
    G.vertex_num = 1;
    G.vertex[0] = 1;
    count = bfs(&G, 1, order);
    expect_order("single BFS", order, count, alone, 1);
    count = dfs(&G, 1, order);
    expect_order("single DFS", order, count, alone, 1);
}

static void test_maxsize_ids(void)
{
    Mat_Graph G;
    int order[MAXSIZE];
    int want[MAXSIZE];
    int count;
    int i;

    /*
     * 两位及以上编号：1 -> 2 -> ... -> MAXSIZE。
     * 同时检查队列、visited、递归深度和结果数组在声明容量边界处可用。
     */
    memset(&G, 0, sizeof(G));
    G.vertex_num = MAXSIZE;
    G.edge_num = MAXSIZE - 1;
    for (i = 0; i < MAXSIZE; ++i) {
        G.vertex[i] = i + 1;
        want[i] = i + 1;
        if (i + 1 < MAXSIZE) G.arc[i][i + 1] = i + 100;
    }

    count = bfs(&G, 1, order);
    expect_order("MAXSIZE chain BFS", order, count, want, MAXSIZE);
    count = dfs(&G, 1, order);
    expect_order("MAXSIZE chain DFS", order, count, want, MAXSIZE);
}

static void test_invalid_arguments(void)
{
    Mat_Graph G;
    int order[MAXSIZE];

    create_graph(&G);
    CHECK(bfs(NULL, 1, order) == 0);
    CHECK(dfs(NULL, 1, order) == 0);
    CHECK(bfs(&G, 1, NULL) == 0);
    CHECK(dfs(&G, 1, NULL) == 0);
    CHECK(bfs(&G, 0, order) == 0);
    CHECK(dfs(&G, 0, order) == 0);
    CHECK(bfs(&G, 7, order) == 7);
    CHECK(bfs(&G, 8, order) == 0);
    CHECK(dfs(&G, 8, order) == 0);
    CHECK(dfs(&G, -1, order) == 0);

    G.vertex_num = 0;
    CHECK(bfs(&G, 1, order) == 0);
    CHECK(dfs(&G, 1, order) == 0);
    G.vertex_num = MAXSIZE + 1;
    CHECK(bfs(&G, 1, order) == 0);
    CHECK(dfs(&G, 1, order) == 0);
}

int main(void)
{
    test_builtin_campus_maps();
    test_assignment_page34();
    test_assignment_page39();
    test_weighted_chain_and_single_vertex();
    test_maxsize_ids();
    test_invalid_arguments();
    puts("All BFS/DFS traversal tests passed.");
    return 0;
}

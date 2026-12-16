#include "mat_graph.h"

#include <string.h>

enum { CAMPUS_VERTEX_COUNT = 7 };

#if MAXSIZE < CAMPUS_VERTEX_COUNT
#error "MAXSIZE must be at least 7 for the built-in campus maps."
#endif

/*
 * 顶点编号与《交大校园各点距离表》一致：
 * 1 交大南门、2 思源楼、3 学活食堂、4 综合体育馆、
 * 5 图书馆、6 明湖、7 逸夫教学楼。
 *
 * 内置无向图沿用表中全部对称距离，共有 7 * 6 / 2 = 21 条无向边。
 */
static const EdgeType campus_undirected[CAMPUS_VERTEX_COUNT][CAMPUS_VERTEX_COUNT] = {
    {0,   554, 784, 473, 412, 723, 544},
    {554, 0,   265, 265, 196, 272, 328},
    {784, 265, 0,   662, 850, 789, 996},
    {473, 265, 662, 0,   509, 448, 671},
    {412, 196, 850, 509, 0,   98,  148},
    {723, 272, 789, 448, 98,  0,   224},
    {544, 328, 996, 671, 148, 224, 0}
};

/*
 * 人为有向图：保留原距离，只人为规定方向。
 * 双向道路：1<->6、2<->3；其余为单向边，共 14 条有向边。
 */
static const EdgeType campus_directed[CAMPUS_VERTEX_COUNT][CAMPUS_VERTEX_COUNT] = {
    {0,     NO_EDGE, NO_EDGE, NO_EDGE, NO_EDGE, 723,     544},
    {NO_EDGE, 0,     265,     NO_EDGE, NO_EDGE, 272,     NO_EDGE},
    {NO_EDGE, 265,   0,       NO_EDGE, NO_EDGE, NO_EDGE, 996},
    {NO_EDGE, 265,   662,     0,       NO_EDGE, NO_EDGE, NO_EDGE},
    {412,     NO_EDGE, NO_EDGE, 509,   0,       NO_EDGE, NO_EDGE},
    {723,     NO_EDGE, NO_EDGE, NO_EDGE, 98,    0,       NO_EDGE},
    {NO_EDGE, NO_EDGE, NO_EDGE, 671,     148,   NO_EDGE, 0}
};

static void load_campus_graph(Mat_Graph *G,
                              const EdgeType source[CAMPUS_VERTEX_COUNT][CAMPUS_VERTEX_COUNT],
                              int edge_num)
{
    int i;
    int j;

    if (!G) return;

    memset(G, 0, sizeof(*G));
    G->vertex_num = CAMPUS_VERTEX_COUNT;
    G->edge_num = edge_num;
    for (i = 0; i < G->vertex_num; ++i) {
        G->vertex[i] = i + 1;
        for (j = 0; j < G->vertex_num; ++j)
            G->arc[i][j] = source[i][j];
    }
}

void create_graph(Mat_Graph *G)
{
    load_campus_graph(G, campus_undirected, 21);
}

void create_directed_graph(Mat_Graph *G)
{
    load_campus_graph(G, campus_directed, 14);
}

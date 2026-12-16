#ifndef C_TRAVERSAL_MAT_GRAPH_H
#define C_TRAVERSAL_MAT_GRAPH_H

#ifdef __cplusplus
extern "C" {
#endif

/* 与课程手写稿一致，默认最多容纳 100 个顶点；可在编译时覆盖 MAXSIZE。 */
#ifndef MAXSIZE
#define MAXSIZE 100
#endif

/* 老师矩阵中没有直接道路的标记。 */
#ifndef NO_EDGE
#define NO_EDGE 20000
#endif

/*
 * 手写稿使用 char 存放 'A'、'B' 等字母顶点；
 * 本项目顶点编号为 1..n，因此保留类型名并改为 int。
 */
typedef int VertexType;
typedef int EdgeType;

typedef struct {
    VertexType vertex[MAXSIZE];        /* 顶点编号 */
    EdgeType arc[MAXSIZE][MAXSIZE];    /* 邻接矩阵：距离，无路为 NO_EDGE */
    int vertex_num;                    /* 顶点数量 */
    int edge_num;                      /* 边数量：无向图按一条路计一次 */
} Mat_Graph;

/* 手写稿同名入口：创建内置的交大校园无向图。 */
void create_graph(Mat_Graph *G);

/* 创建人为规定的交大校园有向图（含双向与单向道路）。 */
void create_directed_graph(Mat_Graph *G);

#ifdef __cplusplus
}
#endif

#endif

#ifndef MAT_GRAPH_H
#define MAT_GRAPH_H

/* 从总演示提取的公共定义。字段和顺序与 BFS、DFS、Dijkstra 保持一致。 */
#define MAXSIZE 100              /* 邻接矩阵的最大顶点数 */
#define NO_EDGE 20000            /* 没有直接道路的标记 */

typedef int VertexType;          /* 界面和输出使用的顶点编号 1..n */
typedef int EdgeType;            /* 道路距离 */

typedef struct {
    VertexType vertex[MAXSIZE];      /* 下标 i 对应的顶点编号 */
    EdgeType arc[MAXSIZE][MAXSIZE];  /* 从下标 i 到 j 的直接距离 */
    int vertex_num;                  /* 实际顶点数 */
    int edge_num;                    /* 实际道路数 */
} Mat_Graph;

#endif

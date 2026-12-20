#ifndef GRAPH_H
#define GRAPH_H

/* ============================================================
 * 任务 A：图结构（邻接矩阵） + 文件读取 + 方向判断 + Floyd
 * 约定：顶点在程序内部从 0 开始编号，显示时一律 +1（即“顶点1、2、3…”）
  * 分组项目 A 部分
 * ============================================================ */

#include <stddef.h>

#define GRAPH_INF          0x3f3f3f3f  /* 无穷大：表示两点之间没有路（约 1e9） */
#define GRAPH_OK                   0
#define GRAPH_ERR_OPEN            -1   /* 文件打不开 */
#define GRAPH_ERR_FORMAT          -2   /* 数据格式不对（元素不够 / 出现非法字符） */
#define GRAPH_ERR_MEMORY          -3   /* 内存分配失败 */
#define GRAPH_ERR_SIZE            -4   /* 顶点个数非法（<=0 或过大） */
#define GRAPH_ERR_NEGCYCLE        -5   /* Floyd 检测到负权回路 */

/* 数据文件里 >= GRAPH_NOEDGE_DEFAULT 的数当成“无边”。
   我们组的交大校园数据用 20000 表示“无直接通路”，所以默认 20000；
   老师的文件若用 9999/0/∞ 等其它写法，读文件时也能自动识别（0、负数、∞/INF、
   反复出现且比其它权值大 10 倍以上的大数），或调用 graphSetNoEdgeValue() 手动指定。 */
#define GRAPH_NOEDGE_DEFAULT   20000

typedef struct {
    int    n;         /* 景点（顶点）个数 */
    int    directed;  /* 0 = 无向图，1 = 有向图，由 graphIsDirected 判断得到 */
    int   *w;         /* n*n 邻接矩阵：第 i 行第 j 列的权值在 w[i*n+j] */
    char **name;      /* 景点名：name[i] 是第 i+1 个景点的名字 */
} Graph;

typedef struct { int u, v, w; } GraphEdge;   /* A 模块的边表元素，避免与 F 的 Edge 重名 */

/* ---------- 读文件 / 释放 ---------- */
int          readGraphFromFile(const char *path, Graph *g);
void         graphFree(Graph *g);
const char  *graphErrorMessage(int code);
void         graphSetNoEdgeValue(int value);   /* 修改“无边”判定阈值 */

/* ---------- 方向判断 ---------- */
int          graphIsDirected(const Graph *g);  /* 返回 1 = 有向图，0 = 无向图 */

/* ---------- 查询 ---------- */
int          graphFindVertex(const Graph *g, const char *text); /* 景点名或编号 -> 下标，失败 -1 */
const char  *graphName(const Graph *g, int v);                  /* 取第 v 个顶点的显示名 */
int          graphBuildEdgeList(const Graph *g, GraphEdge *edges);   /* 收集所有边（Kruskal 用），返回边数 */

/* ---------- Floyd 全源最短路 ---------- */
/* dist、next 都要预先开 n*n 个 int 的空间（可用 graphMatrixSize 计算） */
int          floydAllPairs(const Graph *g, int *dist, int *next);
/* 由 next 还原 s->t 的最短路径（顶点下标 0 起），path 至少 n 个元素；返回顶点数，0 表示不可达 */
int          floydPath(const int *next, int n, int s, int t, int *path);

/* n*n 的元素个数 */
size_t       graphMatrixSize(const Graph *g);

#endif

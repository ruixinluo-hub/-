/*
 * 文件名：dfs.c
 * 功能：只实现 C 负责的深度优先遍历算法 DFS。
 *
 * 文件分工：
 *   1. 这里只写 DFS 函数和它需要的变量，不写 main，不写地图数据。
 *   2. all_algorithms.c 负责一键总演示，它会调用这里的 dfs 函数。
 *   3. 以后的 UI 工程也可以直接编译本文件，点击某个顶点后把编号传给 dfs。
 *
 * 顶点编号为 1..n，邻接矩阵 arc[i][j] 不为 0 且不为 NO_EDGE 表示 i 到 j 有边。
 */

#include <stddef.h>               /* 提供 NULL */

/* ======================== 一、与总演示程序一致的图类型 ======================== */

#ifndef MAXSIZE
#define MAXSIZE 100               /* 邻接矩阵最多保存的顶点数量 */
#endif

#ifndef NO_EDGE
#define NO_EDGE 20000             /* 没有直接道路的矩阵标记 */
#endif

typedef int VertexType;           /* 顶点编号 1..n */
typedef int EdgeType;             /* 道路距离 */

/*
 * 这里保留手写稿的数据结构名称。
 * 因为本文件要单独编译成一个 C 源文件，所以和 all_algorithms.c
 * 各自保留同一份类型定义；成员名称、类型和顺序必须完全一致。
 */
typedef struct {
    VertexType vertex[MAXSIZE];           /* vertex[i]：第 i 个顶点的编号 */
    EdgeType arc[MAXSIZE][MAXSIZE];       /* arc[i][j]：i 到 j 的距离 */
    int vertex_num;                       /* 顶点数量 */
    int edge_num;                         /* 边的数量 */
} Mat_Graph;

/* ======================== 二、DFS 使用的变量 ======================== */

/*
 * static 表示 visited 只供本文件的 DFS 函数使用。
 * BFS 文件里也有 static visited，它们属于不同 .c 文件，互不冲突。
 */
static int visited[MAXSIZE];   /* visited[i]=1：下标为 i 的顶点已经访问 */

/* ======================== 三、深度优先遍历函数 ======================== */

/*
 * 函数：dfs_visit
 * 功能：从下标 i 对应的顶点开始递归访问。
 *
 * 参数：
 *   G      当前邻接矩阵图
 *   i      当前顶点下标，范围 0..vertex_num-1
 *   order  保存访问顺序的数组
 *   count  指向访问数量；每访问一个顶点就让 *count 加 1
 *
 * 规则：访问当前顶点，然后寻找第一个未访问邻居并立即深入；
 *       没有未访问邻居时返回上一层，这就是“回溯”。
 */
static void dfs_visit(Mat_Graph *G, int i, int order[], int *count)
{
    int j;             /* 准备检查的邻居下标 */
    EdgeType weight;   /* arc[i][j] 的值 */

    visited[i] = 1;                 /* 进入顶点时立即标记已访问 */
    order[*count] = G->vertex[i];   /* 把当前顶点编号写入结果 */
    (*count)++;                     /* 已访问数量加 1 */

    /* j 从小到大，保证优先进入编号较小的未访问邻居。 */
    for (j = 0; j < G->vertex_num; ++j) {
        weight = G->arc[i][j];

        /*
         * 能继续深入 i -> j 的条件：
         *   1. weight 不是 0（排除主对角线）；
         *   2. weight 不是 NO_EDGE（排除没有直接道路）；
         *   3. visited[j] == 0（顶点 j 尚未访问）。
         */
        if (weight != 0 && weight != NO_EDGE && visited[j] == 0)
            dfs_visit(G, j, order, count);  /* 立即递归进入 j */
    }
}

/*
 * 函数：dfs
 * 参数：
 *   G      已经创建好的邻接矩阵图
 *   start  动态指定的起始地点编号，范围 1..G->vertex_num
 *   order  接收访问顺序的数组，调用者应准备至少 MAXSIZE 个 int
 * 返回值：
 *   实际访问的顶点数量；图、结果数组或起点不合法时返回 0
 *
 * dfs 负责检查参数、清零 visited，再把用户编号转换成数组下标后
 * 调用递归函数 dfs_visit。
 */
int dfs(Mat_Graph *G, int start, int order[])
{
    int i;          /* 清零 visited 时使用 */
    int count = 0;  /* 本次 DFS 已访问的顶点数量 */

    /* 第一步：检查参数，防止空指针、顶点数量越界或起点不存在。 */
    if (G == NULL || order == NULL || G->vertex_num < 1 ||
        G->vertex_num > MAXSIZE || start < 1 || start > G->vertex_num)
        return 0;

    /* 第二步：清零 visited，保证每次调用都从全新的访问状态开始。 */
    for (i = 0; i < G->vertex_num; ++i)
        visited[i] = 0;

    /* 第三步：用户输入编号 1..n，数组下标为 0..n-1，因此传入 start-1。 */
    dfs_visit(G, start - 1, order, &count);

    return count;   /* 返回从起点出发实际访问到的顶点数量 */
}

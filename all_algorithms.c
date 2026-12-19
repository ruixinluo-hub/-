/*
 * 文件名：all_algorithms.c
 * 功能：命令行“一键总演示程序”，整个工程只有这里有一个 main。
 *
 * 文件分工：
 *   c_bfs/bfs.c     只实现 BFS 函数
 *   c_dfs/dfs.c     只实现 DFS 函数
 *   e_prim/prim.c  从输入起点计算最小生成树
 *   f_mst/kruskal.c 计算最小生成树并保存选边过程
 *   all_algorithms.c 提供图和矩阵，调用各算法文件并统一打印结果
 *
 * 在同一个 VS 项目编译以上五个 .c 文件，保留目录结构和头文件。
 * A、D 的算法由各自成员继续接入。
 *
 * 运行后只输入一次起始地点编号（1..7），不选择图类型、不设默认起点。
 * 程序自动在无向图、有向图上依次输出当前已经实现的全部算法结果。
 */

#define _CRT_SECURE_NO_WARNINGS   /* 允许 Visual Studio 使用标准 scanf */

#include <stdio.h>                /* printf、scanf */

/* ======================== 一、宏定义和类型定义 ======================== */

#include "mat_graph.h"             /* Mat_Graph、MAXSIZE、NO_EDGE */
#define CAMPUS_N 7                /* 内置交大校园地图的顶点数量 */

/* ======================== 二、写死在代码中的校园矩阵 ======================== */

/*
 * 顶点编号：
 *   1 交大南门     2 思源楼       3 学活食堂     4 综合体育馆
 *   5 图书馆       6 明湖         7 逸夫教学楼
 *
 * 第一张表：无向图。矩阵对称且全图连通，共 11 条无向边。
 */
static const EdgeType campus_undirected[CAMPUS_N][CAMPUS_N] = {
    /* 南门    思源    学活    体育    图书    明湖    逸夫 */
    {      0,     554, NO_EDGE, NO_EDGE, NO_EDGE,     723, NO_EDGE},  /* 1 交大南门 */
    {    554,       0,     265,     265, NO_EDGE, NO_EDGE,     328},  /* 2 思源楼 */
    {NO_EDGE,     265,       0,     662, NO_EDGE, NO_EDGE, NO_EDGE},  /* 3 学活食堂 */
    {NO_EDGE,     265,     662,       0,     509, NO_EDGE,     671},  /* 4 综合体育馆 */
    {NO_EDGE, NO_EDGE, NO_EDGE,     509,       0,      98,     148},  /* 5 图书馆 */
    {    723, NO_EDGE, NO_EDGE, NO_EDGE,      98,       0,     224},  /* 6 明湖 */
    {NO_EDGE,     328, NO_EDGE,     671,     148,     224,       0}   /* 7 逸夫教学楼 */
};

/*
 * 第二张表：人为规定的有向图。
 * 双向道路：1<->6、2<->3、5<->7；其余 8 条为单向道路，共 14 条有向边。
 * 所有道路对和距离都来自上面的稀疏无向图。
 */
static const EdgeType campus_directed[CAMPUS_N][CAMPUS_N] = {
    /* 南门    思源    学活    体育    图书    明湖    逸夫 */
    {      0,     554, NO_EDGE, NO_EDGE, NO_EDGE,     723, NO_EDGE},  /* 1 南门出发 */
    {NO_EDGE,       0,     265,     265, NO_EDGE, NO_EDGE, NO_EDGE},  /* 2 思源出发 */
    {NO_EDGE,     265,       0,     662, NO_EDGE, NO_EDGE, NO_EDGE},  /* 3 学活出发 */
    {NO_EDGE, NO_EDGE, NO_EDGE,       0,     509, NO_EDGE,     671},  /* 4 体育出发 */
    {NO_EDGE, NO_EDGE, NO_EDGE, NO_EDGE,       0,      98,     148},  /* 5 图书出发 */
    {    723, NO_EDGE, NO_EDGE, NO_EDGE, NO_EDGE,       0,     224},  /* 6 明湖出发 */
    {NO_EDGE,     328, NO_EDGE, NO_EDGE,     148, NO_EDGE,       0}   /* 7 逸夫出发 */
};

/* ======================== 三、创建内置地图 ======================== */

/*
 * 函数：create_graph
 * 功能：创建含 11 条双向道路的交大校园无向图。
 */
void create_graph(Mat_Graph *G)
{
    int i;  /* 行下标，也表示出发顶点 */
    int j;  /* 列下标，也表示到达顶点 */

    G->vertex_num = CAMPUS_N;
    G->edge_num = 11;
    for (i = 0; i < CAMPUS_N; ++i) {
        G->vertex[i] = i + 1;
        for (j = 0; j < CAMPUS_N; ++j)
            G->arc[i][j] = campus_undirected[i][j];
    }
}

/*
 * 函数：create_directed_graph
 * 功能：创建含 14 条有向边的交大校园有向图。
 */
void create_directed_graph(Mat_Graph *G)
{
    int i;
    int j;

    G->vertex_num = CAMPUS_N;
    G->edge_num = 14;
    for (i = 0; i < CAMPUS_N; ++i) {
        G->vertex[i] = i + 1;
        for (j = 0; j < CAMPUS_N; ++j)
            G->arc[i][j] = campus_directed[i][j];
    }
}

/* ======================== 四、调用其他 .c 文件中的算法 ======================== */

/*
 * C 语言中调用别的 .c 文件里的函数，要先在调用前说明函数的返回值类型、
 * 函数名、参数类型。下面两条声明分别对应：
 *   c_bfs/bfs.c 中的 int bfs(Mat_Graph *G, int start, int order[])
 *   c_dfs/dfs.c 中的 int dfs(Mat_Graph *G, int start, int order[])
 */
int bfs(Mat_Graph *G, int start, int order[]);
int dfs(Mat_Graph *G, int start, int order[]);
#include "f_mst/kruskal.h"   /* 声明 void kruskal(Mat_Graph *G) 和结果读取接口 */

#include "e_prim/prim.h"

/*
 * ======================== 其他成员以后在这里添加函数声明 ========================
 * A：Floyd 函数，建议放在 a_floyd/floyd.c 中。
 * D：Dijkstra 函数，建议放在 d_dijkstra/dijkstra.c 中。
 *
 * 每个算法文件都不写 main，也不重复写两张菜单矩阵；直接使用本文件的 Mat_Graph。
 * 写好后在上方添加函数声明，并把新的 .c 文件一起加入 VS 项目。
 */

/* ======================== 五、打印顺序和一键运行 ======================== */

/*
 * 函数：print_order
 * 功能：打印某个遍历算法的顶点编号顺序和访问数量。
 */
void print_order(const char *algorithm, const int order[], int count)
{
    int i;  /* order 数组的下标 */

    printf("%s: ", algorithm);          /* 打印算法名称 */
    for (i = 0; i < count; ++i) {
        if (i > 0) printf(" -> ");      /* 相邻编号之间用箭头连接 */
        printf("%d", order[i]);         /* 打印顶点编号 */
    }
    printf("\n共访问 %d 个顶点。\n", count);
}

/*
 * 函数：run_all_algorithms
 * 功能：对一张图，从用户输入的起点 start 出发，依次调用所有已接入算法。
 *
 * BFS、DFS、Prim 使用输入起点。Kruskal 从全图最轻的边开始，不依赖起点。
 */
void run_all_algorithms(const char *graph_name, Mat_Graph *G, int start)
{
    int order[MAXSIZE];   /* 保存某次遍历得到的顶点编号顺序 */
    int count;            /* 保存某次遍历实际访问的顶点数量 */

    /* 先标清楚当前图类型和起点，方便区分两张图的结果。 */
    printf("\n==================== %s | 起始地点 %d ====================\n",
           graph_name, start);

    /* C 负责的算法一：调用 c_bfs/bfs.c 中的 bfs。 */
    count = bfs(G, start, order);
    print_order("BFS 访问顺序", order, count);

    /* C 负责的算法二：调用 c_dfs/dfs.c 中的 dfs。 */
    count = dfs(G, start, order);
    print_order("DFS 访问顺序", order, count);

    /* A、D 的最短路径算法在这里接入，两种图都可以查询。 */

    /* F：先检查图的方向和连通性。整组 MST 只在此处输出一次失败提示。 */
    kruskal(G);
    const KruskalResult *tree = kruskal_result();
    if (tree->status != MST_OK) {
        printf("Prim / Kruskal 最小生成树\n%s\n", mst_message(tree->status));
        return;
    }

    /* E：每条边的 end 是本轮新加入的顶点，依次读取即可还原加入顺序。 */
    PrimResult p = prim(G, start);
    if (p.status == MST_OK) {
        printf("Prim 最小生成树（起点 %d）\n", start);
        printf("顶点加入顺序：%d", start);
        for (int i = 0; i < p.count; ++i)
            printf(" -> %d", G->vertex[p.edges[i].end]);
        printf("\nPrim 选边顺序（共 %d 条）：\n", p.count);
        for (int i = 0; i < p.count; ++i) {
            const Edge *edge = &p.edges[i];
            printf("  第 %d 步 (%d,%d)  权值 %d\n", i + 1,
                   G->vertex[edge->begin], G->vertex[edge->end], edge->weight);
        }
        printf("Prim 总代价：%lld\n", p.total);
    } else {
        printf("Prim 最小生成树\n%s\n", mst_message(p.status));
    }

    /* F：按选入顺序将矩阵下标转成景点编号，逐边展示距离。 */
    printf("Kruskal 最小生成树选边顺序（共 %d 条）：\n", tree->count);
    for (int i = 0; i < tree->count; ++i) {
        const Edge *edge = &tree->edges[i];  /* 本轮选入的树边 */
        printf("  第 %d 步 (%d,%d)  权值 %d\n", i + 1,
               G->vertex[edge->begin], G->vertex[edge->end], edge->weight);
    }
    printf("Kruskal 总代价：%lld\n", tree->total);
}

/* ======================== 六、主函数：整个工程唯一的 main ======================== */

int main(void)
{
    Mat_Graph G;   /* 保存本次要运行的无向图或有向图 */
    int start;     /* 用户输入的起始地点编号，不设默认值 */

    /* 只输入一次起点，不询问有向图或无向图，也不默认从 1 开始。 */
    printf("请输入起始地点编号（1~%d）：", CAMPUS_N);
    if (scanf("%d", &start) != 1) {
        printf("输入无效：起始地点编号必须是 1~%d 之间的整数。\n", CAMPUS_N);
        return 1;
    }
    if (start < 1 || start > CAMPUS_N) {
        printf("起始地点编号不存在，请输入 1~%d 之间的整数。\n", CAMPUS_N);
        return 1;
    }

    /* 输入正确后直接运行两张图上的全部现有算法，不再让用户选择。 */
    create_graph(&G);
    run_all_algorithms("交大校园无向图", &G, start);

    create_directed_graph(&G);
    run_all_algorithms("交大校园有向图", &G, start);

    return 0;   /* 所有当前已接入算法的结果都已输出 */
}

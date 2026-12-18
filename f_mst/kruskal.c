/*
 * F · 辛飞扬：Kruskal 最小生成树。总演示和 UI 只需传入 Mat_Graph。
 * 公共宏 MAXSIZE、NO_EDGE 和图、边、结果的字段定义见头文件。
 * 不创建地图、不读起点、不打印。所有显示由调用方完成。
 */
#include "kruskal.h"
#include <stddef.h>    /* NULL 表示没有传入图 */

/* 手写稿示例容量为 200，100 个顶点的完全图最多有 4950 条无向边。 */
#define MAXEDGE (MAXSIZE * (MAXSIZE - 1) / 2)
#define MAX 0x7fffffff  /* 手写稿的无穷大标记，不能用来代替矩阵的 NO_EDGE */

/* 与单入口 void kruskal 配合，由主程序取走本次结果。 */
static KruskalResult result;

/* 交换两条完整的边，保证权值始终和它的两个端点对应。 */
static void swap(Edge *edges, int i, int j)
{
    Edge t = edges[i];  /* 临时保存第 i 条边 */
    edges[i] = edges[j];
    edges[j] = t;
}

/* 交换排序。每一轮结束后，位置 i 存放剩余边中最小的一条。 */
static void sortEdges(Edge edges[], int edge_num)
{
    int i, j;  /* i 是当前待确定的位置，j 依次扫描其后的边 */
    for (i = 0; i < edge_num - 1; ++i) {
        for (j = i + 1; j < edge_num; ++j) {
            /* 同权时按两个端点下标排序，保证两条 265 米道路顺序稳定。 */
            if (edges[i].weight > edges[j].weight ||
                (edges[i].weight == edges[j].weight &&
                 (edges[i].begin > edges[j].begin ||
                  (edges[i].begin == edges[j].begin && edges[i].end > edges[j].end))))
                swap(edges, i, j);
        }
    }
}

/* 从端点 index 逐级向上，直到找到没有双亲的根下标。 */
static int find(int *parent, int index)
{
    while (parent[index] != 0)
        index = parent[index];
    return index;
}

void kruskal(Mat_Graph *G)
{
    static Edge edges[MAXEDGE];  /* 上三角边表，保留到下次运行供演示回放 */
    int k = 0;                   /* 已提取的有效边数，不依赖外部 edge_num */
    int parent[MAXSIZE] = {0};  /* 初始每个顶点独立成树，根的双亲为 0 */
    int n, m;                    /* 当前边两个端点所在集合的根下标 */
    int i, j;                    /* 扫描矩阵时的行、列下标，i 也用于扫描边表 */

    /* 一、换图时清除上次的结果，先验证矩阵下标范围。 */
    result = (KruskalResult){0};
    if (G == NULL || G->vertex_num < 1 || G->vertex_num > MAXSIZE)
        return;

    /* 二、逐对判断方向。只收集上三角，跳过自环、无边和反向重复边。 */
    for (i = 0; i < G->vertex_num; ++i) {
        for (j = i + 1; j < G->vertex_num; ++j) {
            int forward = G->arc[i][j];  /* i 到 j */
            int reverse = G->arc[j][i];  /* j 到 i */
            if (forward < 0 || reverse < 0) return;
            /* 与其他组员约定一致，0 和 NO_EDGE 都不表示可通行道路。 */
            if (forward == NO_EDGE) forward = 0;
            if (reverse == NO_EDGE) reverse = 0;
            if (forward != reverse) {
                result.status = MST_DIRECTED;
                return;  /* 有向图不排序、不生成树 */
            }
            if (forward == 0) continue;
            edges[k].begin = i;
            edges[k].end = j;
            edges[k].weight = forward;
            ++k;
        }
    }

    /* 三、从最短道路开始，每次只接通两个不同的连通分量。 */
    sortEdges(edges, k);
    for (i = 0; i < k && result.count < G->vertex_num - 1; ++i) {
        n = find(parent, edges[i].begin);
        m = find(parent, edges[i].end);
        if (n == m) continue;  /* 已有路径，再加这条边会形成环 */

        /* 0 既是合法下标又是“无双亲”标记。小根接到大根上，
           保证写入 parent 的根下标始终大于 0，且不会形成双亲环。 */
        if (n < m) parent[n] = m;
        else parent[m] = n;

        result.edges[result.count++] = edges[i];
        result.total += edges[i].weight;
    }

    /* 四、每选一条边就减少一个分量。选不满时不把森林当作生成树。 */
    if (result.count != G->vertex_num - 1) {
        result = (KruskalResult){0};
        result.status = MST_DISCONNECTED;
        return;
    }
    result.status = MST_OK;
    result.scanned = edges;
    result.scanned_count = i;  /* 包括选入和因成环跳过的边 */
}

/* 返回只读结果。调用方不需要分配和释放内存。 */
const KruskalResult *kruskal_result(void)
{
    return &result;
}

/* 控制台和 UI 共用同一份提示，每次操作只由展示层输出一次。 */
const char *mst_message(MstStatus status)
{
    switch (status) {
    case MST_OK: return "最小生成树生成成功";
    case MST_DIRECTED: return "此图为有向图，没有最小生成树";
    case MST_DISCONNECTED: return "该无向图不连通，无法生成覆盖所有顶点的最小生成树";
    default: return "图数据无效";
    }
}

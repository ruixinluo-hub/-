#ifndef F_MST_KRUSKAL_H
#define F_MST_KRUSKAL_H

#include "../mat_graph.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 按手写稿保存矩阵下标。显示编号时读取 G->vertex[下标]。 */
typedef struct {
    int begin;   /* 较小的端点下标 */
    int end;     /* 较大的端点下标 */
    int weight;  /* 道路距离 */
} Edge;

typedef enum {
    MST_INVALID,       /* 顶点数量或距离不合法 */
    MST_DIRECTED,      /* 两个方向的直接距离不同 */
    MST_DISCONNECTED,  /* 无法连接全部顶点 */
    MST_OK             /* 已生成最小生成树 */
} MstStatus;

typedef struct {
    MstStatus status;         /* 先检查状态，成功后才能读取选边结果 */
    int count;                /* 成功时等于顶点数减一 */
    Edge edges[MAXSIZE - 1];  /* 按选入顺序存放的树边 */
    long long total;          /* 总距离，防止多条道路相加超出 int */
    const Edge *scanned;      /* 演示用，包含因成环而跳过的候选边 */
    int scanned_count;        /* 实际检查的候选边数 */
} KruskalResult;

void kruskal(Mat_Graph *G);
const KruskalResult *kruskal_result(void);  /* 只读，下次调用前有效 */
const char *mst_message(MstStatus status);  /* 返回静态提示文字 */

#ifdef __cplusplus
}
#endif
#endif

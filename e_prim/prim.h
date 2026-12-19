#ifndef E_PRIM_H
#define E_PRIM_H

#include "../f_mst/kruskal.h"  /* 复用公共图 Mat_Graph、边 Edge 和状态 MstStatus */

typedef struct {
    MstStatus status;          /* 仅 MST_OK 时有完整的生成树 */
    int count;                 /* 选中的边数，成功时为顶点数减 1 */
    Edge edges[MAXSIZE - 1];   /* Prim 按加入方向存下标：begin 在树内，end 新加入 */
    long long total;           /* 所有选中边的权值之和 */
} PrimResult;

#ifdef __cplusplus
extern "C" {
#endif

/* start 是用户输入的顶点编号 1..vertex_num，结果由调用方打印。 */
PrimResult prim(Mat_Graph *G, int start);

#ifdef __cplusplus
}
#endif
#endif

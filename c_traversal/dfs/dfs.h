#ifndef C_TRAVERSAL_DFS_H
#define C_TRAVERSAL_DFS_H

#include "../mat_graph.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 从顶点编号 start（1..vertex_num）出发做深度优先遍历。
 * order 由调用者提供，长度至少为 MAXSIZE。
 * 返回实际访问的顶点数；图、起点或 order 无效时返回 0。
 */
int dfs(const Mat_Graph *G, int start, int order[]);

#ifdef __cplusplus
}
#endif

#endif

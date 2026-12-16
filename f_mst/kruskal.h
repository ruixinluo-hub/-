#ifndef F_MST_KRUSKAL_H
#define F_MST_KRUSKAL_H

#ifdef __cplusplus
extern "C" {
#endif

enum { MST_NO_EDGE = 20000 };

typedef struct {
    int n;
    int directed;  /* 1 if known directed. Otherwise check symmetry. */
    const void *data;
    /* Both IDs are 1..n. Return the distance or MST_NO_EDGE. */
    int (*weight)(const void *data, int u, int v);
} MstGraph;

typedef struct {
    int u, v, weight;
} MstEdge;

typedef enum {
    MST_OK, MST_DIRECTED, MST_DISCONNECTED, MST_INVALID, MST_NO_MEMORY
} MstStatus;

typedef struct {
    MstStatus status;
    int count;
    long long total;
    MstEdge *edges;  /* Selection order on success, NULL on failure. */
} MstResult;

/* Optional. A rejected edge closes a cycle. Total is the running cost. */
typedef void (*MstTrace)(void *user, MstEdge edge, int accepted, long long total);

/* Synchronous. Keep the graph stable and release the result once. */
MstResult mst_kruskal(const MstGraph *graph, MstTrace trace, void *user);
void mst_release(MstResult *result);
const char *mst_message(MstStatus status);  /* Static UTF-8 string. */

#ifdef __cplusplus
}
#endif
#endif

/* D 组员：单源最短路。与 BFS、DFS 一样独立编译，无 main。
 * 主程序声明 void dijkstra(Mat_Graph *G, int begin);
 * extern int distance[MAXSIZE], path[MAXSIZE];
 * 调用 dijkstra(G, start-1)，可读取每个终点的距离和前驱下标。
 * distance[i] == MAX 表示不可达。可达时从 i 沿 path 回溯到 -1，
 * 逆序输出 G->vertex 中的编号。下一次调用会覆盖本次结果。
 * 输入约定：正整数道路，0 和 20000 不通行，最短距离须小于 MAX。
 */
#define MAXSIZE 100               /* 邻接矩阵最多保存的顶点数量 */
#define NO_EDGE 20000             /* 老师矩阵中“没有直接道路”的标记 */

typedef int VertexType;           /* 顶点编号为 1..n */
typedef int EdgeType;             /* 道路距离 */

/*
 * 邻接矩阵图，名称与手写稿 Mat_Graph 保持一致。
 * c_bfs/bfs.c、c_dfs/dfs.c 中也各自有相同的类型定义，三个文件的成员必须一致。
 */
typedef struct {
    VertexType vertex[MAXSIZE];           /* vertex[i] 保存第 i 个顶点的编号 */
    EdgeType arc[MAXSIZE][MAXSIZE];       /* arc[i][j] 保存 i 到 j 的距离 */
    int vertex_num;                       /* 图中实际有多少个顶点 */
    int edge_num;                         /* 图中有多少条边 */
} Mat_Graph;


#define MAX 0x7fffffff  /* 未到达，区别于矩阵的无边标记 */


int distance[MAXSIZE]; /* 起点到各点的暂定距离 */
int path[MAXSIZE];     /* 前驱下标，-1 表示没有前驱 */

/* 选择未确定的最小距离，平局保留编号较小者。 */
int choose(int distance[], int found[], int vertex_num)
{
    int min = MAX, minPos = -1;
    for (int i=0; i<vertex_num; ++i) {
        if (distance[i] < min && found[i] == 0) {
            min = distance[i];
            minPos = i;
        }
    }
    return minPos;
}

/* begin 为零起始下标。输入为已验证的非负距离矩阵。 */
void dijkstra(Mat_Graph *G, int begin)
{
    int found[MAXSIZE]; /* 1 表示最短距离已经确定 */
    int i, j, next;     /* 轮次、邻点、本轮确定的顶点 */
    for (i=0; i<MAXSIZE; ++i) {
        distance[i] = MAX;
        path[i] = -1;
        found[i] = 0;
    }
    if (!G || G->vertex_num > MAXSIZE || begin<0 || begin>=G->vertex_num) return;
    /* 按起点所在行初始化，直达点的前驱就是起点。 */
    for (i=0; i<G->vertex_num; ++i) {
        int w = G->arc[begin][i];
        if (w>0 && w!=NO_EDGE) {
            distance[i] = w;
            path[i] = begin;
        }
    }
    found[begin] = 1;
    distance[begin] = 0;
    for (i=1; i<G->vertex_num; ++i) {
        next = choose(distance, found, G->vertex_num);
        if (next == -1) break; /* 剩下的点均不可达 */
        found[next] = 1;
        /* 仅扫描出边，先用宽整数求和，改进时同步记录前驱。 */
        for (j=0; j<G->vertex_num; ++j) {
            int w = G->arc[next][j];
            if (found[j] || w<=0 || w==NO_EDGE) continue;
            long long candidate = (long long)distance[next] + w;
            if (candidate < distance[j]) {
                distance[j] = (int)candidate;
                path[j] = next;
            }
        }
    }
}

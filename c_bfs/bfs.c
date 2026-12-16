/*
 * 文件名：bfs.c
 * 功能：只实现 C 负责的广度优先遍历算法 BFS。
 *
 * 文件分工：
 *   1. 这里只写 BFS 函数和它需要的变量，不写 main，不写地图数据。
 *   2. all_algorithms.c 负责一键总演示，它会调用这里的 bfs 函数。
 *   3. 以后的 UI 工程也可以直接编译本文件，点击某个顶点后把编号传给 bfs。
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

/* ======================== 二、BFS 使用的变量 ======================== */

/*
 * static 表示这两个数组只供本文件的 bfs 使用，其他 .c 文件不能直接访问，
 * 这样 DFS 文件里也可以使用同名的 visited，不会发生名字冲突。
 */
static int visited[MAXSIZE];   /* visited[i]=1：下标为 i 的顶点已访问或已入队 */
static int queue[MAXSIZE];     /* 顺序队列，保存顶点下标 0..n-1 */

/* ======================== 三、广度优先遍历函数 ======================== */

/*
 * 函数：bfs
 * 参数：
 *   G      已经创建好的邻接矩阵图
 *   start  动态指定的起始地点编号，范围 1..G->vertex_num
 *   order  接收访问顺序的数组，调用者应准备至少 MAXSIZE 个 int
 * 返回值：
 *   实际访问的顶点数量；图、结果数组或起点不合法时返回 0
 *
 * 规则：起点先访问并入队，然后不断取出队头，
 *       把队头能到达且还没访问的顶点按编号从小到大依次加入队尾。
 */
int bfs(Mat_Graph *G, int start, int order[])
{
    int front = 0;       /* 队头下标：出队时从 queue[front] 取顶点 */
    int rear = 0;        /* 队尾下标：新顶点放入 queue[rear]，然后 rear 加 1 */
    int count = 0;       /* 已访问顶点数量，也是 order 的下一个写入位置 */
    int i;               /* 当前正在处理的顶点下标 */
    int j;               /* 准备判断的邻接顶点下标 */
    EdgeType weight;     /* arc[i][j] 的值 */

    /* 第一步：检查参数，防止空指针、顶点数量越界或起点不存在。 */
    if (G == NULL || order == NULL || G->vertex_num < 1 ||
        G->vertex_num > MAXSIZE || start < 1 || start > G->vertex_num)
        return 0;

    /* 第二步：清零 visited，保证每次调用都从全新的访问状态开始。 */
    for (i = 0; i < G->vertex_num; ++i)
        visited[i] = 0;

    /* 第三步：访问起点并入队。用户输入 1..n，数组下标要减 1。 */
    i = start - 1;
    visited[i] = 1;                  /* 标记起点已经访问 */
    order[count++] = G->vertex[i];   /* 记录起点编号 */
    queue[rear++] = i;               /* 起点入队，rear 向后移动 */

    /* 第四步：只要队列不空，就不断取出队头并寻找它的邻接点。 */
    while (front < rear) {
        i = queue[front++];          /* 取出队头顶点，front 向后移动 */

        /* j 从 0 递增，保证小编号邻接点先被发现、先入队。 */
        for (j = 0; j < G->vertex_num; ++j) {
            weight = G->arc[i][j];

            /*
             * 能走 i -> j 的条件：
             *   weight != 0       排除主对角线上的“自己到自己”；
             *   weight != NO_EDGE 排除没有直接道路的位置；
             *   visited[j] == 0   顶点 j 以前没有访问过。
             */
            if (weight != 0 && weight != NO_EDGE && visited[j] == 0) {
                visited[j] = 1;                 /* 入队时立即标记，防止重复入队 */
                order[count++] = G->vertex[j];  /* 按 BFS 访问顺序记录编号 */
                queue[rear++] = j;              /* 邻接点加入队尾 */
            }
        }
    }

    return count;   /* 返回从起点出发实际访问到的顶点数量 */
}

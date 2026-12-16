/*
 * 文件名：bfs.c（交大校园算法一键总演示版）
 *
 * 说明：
 *   1. 为了让已经把这个文件导入 Visual Studio 的成员不用重新添加文件，
 *      文件名仍然保留 bfs.c。
 *   2. 当前文件完整包含 C 负责的 BFS 和 DFS，全部代码都在这一个 .c 文件里，
 *      没有自己编写的 .h 文件。
 *   3. 其他成员以后把 Floyd、Dijkstra、Prim、Kruskal 也写到这个文件里，
 *      全文件最终只保留下面一个 main 函数。
 *
 * 运行效果：
 *   在 Visual Studio 中按 Ctrl+F5，程序只提示一次“请输入起始地点编号”。
 *   输入 1~7 后，程序自动展示：
 *       交大校园无向图：BFS 顺序、DFS 顺序
 *       交大校园有向图：BFS 顺序、DFS 顺序
 *   不需要选择地图类型，也没有默认起点；输入不合法时会给出明确提示。
 *
 * 这个文件是独立的命令行程演示，和界面无关。
 * 以后 UI 中点击某个顶点时，直接把该顶点编号传给相应的算法函数即可。
 */

#define _CRT_SECURE_NO_WARNINGS   /* 允许 Visual Studio 使用标准 scanf */

#include <stdio.h>                /* printf、scanf 等标准输入输出函数的声明 */

/* ======================== 一、宏定义和类型定义 ======================== */

#define MAXSIZE 100               /* 邻接矩阵最多保存的顶点数量，与手写稿一致 */
#define NO_EDGE 20000             /* 老师矩阵中“没有直接道路”的标记 */
#define CAMPUS_N 7                /* 内置交大校园地图的顶点数量 */

typedef int VertexType;           /* 顶点编号为 1..n，所以用 int 保存 */
typedef int EdgeType;             /* 道路距离是整数，所以边权也用 int */

/*
 * 邻接矩阵图。
 * 结构体名称和各成员名称都尽量与手写稿 Mat_Graph 保持一致。
 */
typedef struct {
    VertexType vertex[MAXSIZE];           /* vertex[i] 保存第 i 个顶点的编号 */
    EdgeType arc[MAXSIZE][MAXSIZE];       /* arc[i][j] 保存 i 到 j 的距离 */
    int vertex_num;                       /* 图中实际有多少个顶点 */
    int edge_num;                         /* 图中有多少条边 */
} Mat_Graph;

/* ======================== 二、写死在代码中的校园矩阵 ======================== */

/*
 * 顶点编号与工作簿《交大校园各点距离表》一致：
 *   1 交大南门     2 思源楼       3 学活食堂     4 综合体育馆
 *   5 图书馆       6 明湖         7 逸夫教学楼
 *
 * 第一张表：无向图。
 * 只保留直接相连的校园道路，其余位置用 NO_EDGE 表示。
 * 矩阵对称且全图连通，共 11 条无向边。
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
 * 行表示起点，列表示终点；有数字表示可以沿这个方向走，NO_EDGE 表示不能走。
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
 * 功能：把 campus_undirected 复制到参数 G 指向的图中，创建内置无向图。
 */
void create_graph(Mat_Graph *G)
{
    int i;  /* 行下标，也表示出发顶点 */
    int j;  /* 列下标，也表示到达顶点 */

    G->vertex_num = CAMPUS_N;     /* 共有 7 个顶点 */
    G->edge_num = 11;             /* 这张稀疏无向校园图共有 11 条无向边 */

    for (i = 0; i < CAMPUS_N; ++i) {
        G->vertex[i] = i + 1;     /* 顶点编号从 1 开始 */
        for (j = 0; j < CAMPUS_N; ++j)
            G->arc[i][j] = campus_undirected[i][j];  /* 复制每个矩阵元素 */
    }
}

/*
 * 函数：create_directed_graph
 * 功能：把 campus_directed 复制到 G 中，创建人工规定的有向图。
 */
void create_directed_graph(Mat_Graph *G)
{
    int i;
    int j;

    G->vertex_num = CAMPUS_N;     /* 同样有 7 个顶点 */
    G->edge_num = 14;             /* 14 条有向边：6 个双向方向 + 8 条单向边 */

    for (i = 0; i < CAMPUS_N; ++i) {
        G->vertex[i] = i + 1;
        for (j = 0; j < CAMPUS_N; ++j)
            G->arc[i][j] = campus_directed[i][j];
    }
}

/* ======================== 四、BFS 使用的全局变量 ======================== */

int visited[MAXSIZE];   /* visited[i]=1 表示下标为 i 的顶点已经访问或已经入队 */
int queue[MAXSIZE];     /* 手写稿中的顺序队列，保存的是顶点下标 0..n-1 */

/* ======================== 五、广度优先遍历算法 BFS ======================== */

/*
 * 函数：bfs
 * 参数：
 *   G      已经创建好的邻接矩阵图
 *   start  用户指定的起点编号，范围是 1..G->vertex_num
 *   order  用来接收访问顺序的数组，调用者应准备至少 MAXSIZE 个 int
 * 返回值：
 *   实际访问到的顶点数量；参数不合法时返回 0
 *
 * 规则：先访问起点，再把起点的全部邻接点依次入队，
 *       之后每次从队头取出一个顶点，继续把它的未访问邻接点入队。
 */
int bfs(Mat_Graph *G, int start, int order[])
{
    int front = 0;       /* 队头位置：出队时从 queue[front] 取元素 */
    int rear = 0;        /* 队尾位置：入队元素放在 queue[rear]，然后 rear++ */
    int count = 0;       /* 已经访问了多少个顶点，也用作 order 的写入位置 */
    int i;               /* 当前正在处理的顶点下标，即队头元素 */
    int j;               /* 准备检查的邻接顶点下标 */
    EdgeType weight;     /* arc[i][j] 的值，用来判断 i 到 j 是否有边 */

    /* 第一步：检查图和参数是否合法，防止越界访问数组。 */
    if (G == NULL || order == NULL || G->vertex_num < 1 ||
        G->vertex_num > MAXSIZE || start < 1 || start > G->vertex_num)
        return 0;

    /* 第二步：每次调用都重新清零 visited，避免上一次遍历的结果影响本次。 */
    for (i = 0; i < G->vertex_num; ++i)
        visited[i] = 0;

    /* 第三步：起点入队，同时记录起点已经访问。 */
    i = start - 1;                  /* 用户输入编号 1..n，数组下标却是 0..n-1 */
    visited[i] = 1;                 /* 标记起点已访问 */
    order[count++] = G->vertex[i];  /* 把起点编号写入结果数组，然后 count 加 1 */
    queue[rear++] = i;              /* 起点放到队尾，然后队尾后移一位 */

    /* 第四步：只要队列不空，就取出队头并访问它的所有未访问邻接点。 */
    while (front < rear) {          /* rear 指向下一个空位，所以 front==rear 表示队空 */
        i = queue[front++];         /* 取出队头顶点，并把 front 向后移一位 */

        /* j 从小到大循环，保证小编号邻接点先被发现、先入队。 */
        for (j = 0; j < G->vertex_num; ++j) {
            weight = G->arc[i][j];  /* 读取从 i 到 j 的矩阵元素 */

            /*
             * 能沿 i->j 走的条件：
             *   1. weight 不是 0（主对角线为 0，表示自己到自己）；
             *   2. weight 不是 NO_EDGE（20000 表示没有直接道路）；
             *   3. visited[j] == 0（顶点 j 以前没有访问过）。
             */
            if (weight != 0 && weight != NO_EDGE && visited[j] == 0) {
                visited[j] = 1;                 /* 入队时立即标记，防止重复入队 */
                order[count++] = G->vertex[j];  /* 按访问顺序记录顶点编号 */
                queue[rear++] = j;              /* 把该顶点放到队尾 */
            }
        }
    }

    return count;   /* 返回本次 BFS 实际访问的顶点数量 */
}

/* ======================== 六、深度优先遍历算法 DFS ======================== */

/*
 * dfs_visit 使用 visited 记录哪些顶点已经访问。
 * BFS 每次调用也会先清零 visited，因此两个算法可以先后使用同一个数组。
 */

/*
 * 函数：dfs_visit
 * 功能：从下标 i 对应的顶点开始，递归完成深度优先访问。
 *
 * 参数：
 *   G      当前邻接矩阵图
 *   i      当前顶点的数组下标，范围是 0..vertex_num-1
 *   order  用来保存访问顺序的结果数组
 *   count  指向访问数量的变量；每访问一个顶点，就让 *count 加 1
 *
 * 规则：访问当前顶点 -> 找一个没访问过的邻居一直深入；
 *       没有未访问邻居时，函数返回上一层继续找，这就是“回溯”。
 */
void dfs_visit(Mat_Graph *G, int i, int order[], int *count)
{
    int j;             /* 下一步准备检查的邻居下标 */
    EdgeType weight;   /* arc[i][j] 的值，用来判断 i 到 j 是否有边 */

    visited[i] = 1;                 /* 刚进入顶点 i，立即标记为已访问 */
    order[*count] = G->vertex[i];   /* 把当前顶点编号写入结果数组 */
    (*count)++;                     /* 访问数量增加 1 */

    /*
     * j 从 0 递增到 vertex_num-1，对应顶点编号从小到大。
     * 因此遇到多个未访问邻居时，总是优先进入编号较小的那个。
     */
    for (j = 0; j < G->vertex_num; ++j) {
        weight = G->arc[i][j];      /* 读取从 i 到 j 的矩阵元素 */

        /*
         * 能沿 i->j 继续深入的条件：
         *   1. weight 不是 0（主对角线为 0，表示自己到自己）；
         *   2. weight 不是 NO_EDGE（20000 表示没有直接道路）；
         *   3. visited[j] == 0（顶点 j 还没访问过）。
         *
         * 条件成立就立刻递归进入 j。递归返回后，for 循环继续检查下一个 j。
         */
        if (weight != 0 && weight != NO_EDGE && visited[j] == 0)
            dfs_visit(G, j, order, count);
    }
}

/*
 * 函数：dfs
 * 参数：
 *   G      已经创建好的邻接矩阵图
 *   start  用户指定的起点编号，范围是 1..G->vertex_num
 *   order  用来接收访问顺序的数组，调用者应准备至少 MAXSIZE 个 int
 * 返回值：
 *   实际访问到的顶点数量；参数不合法时返回 0
 *
 * dfs 负责检查参数、清空 visited，再把编号转换成下标后调用递归函数 dfs_visit。
 */
int dfs(Mat_Graph *G, int start, int order[])
{
    int i;          /* 用来清零 visited */
    int count = 0;  /* 本次 DFS 已经访问的顶点数量 */

    /* 第一步：检查图和参数是否合法，防止越界访问数组。 */
    if (G == NULL || order == NULL || G->vertex_num < 1 ||
        G->vertex_num > MAXSIZE || start < 1 || start > G->vertex_num)
        return 0;

    /* 第二步：每次调用都重新清零 visited，保证可以连续使用不同起点。 */
    for (i = 0; i < G->vertex_num; ++i)
        visited[i] = 0;

    /* 第三步：用户编号 1..n 转成数组下标 0..n-1，开始递归访问。 */
    dfs_visit(G, start - 1, order, &count);

    return count;   /* 返回本次 DFS 实际访问的顶点数量 */
}

/* ======================== 七、预留：其他成员的算法写在这里 ======================== */

/*
 * 目前只实现 C 负责的 BFS 和 DFS。
 * 其他成员以后把各自算法函数补在 main 之前，建议放在本注释区域附近：
 *
 *   A：Floyd，计算任意两点最短距离和路径，适配有向图、无向图。
 *   D：Dijkstra，从动态起点计算到其他顶点的最短距离和路径。
 *   E：Prim，对连通无向图生成最小生成树，记录选边顺序和总代价。
 *   F：Kruskal，对连通无向图生成最小生成树；有向图输出
 *      “此图为有向图，没有最小生成树”。
 *
 * 注意：
 *   1. 直接复用本文件已经定义好的 MAXSIZE、NO_EDGE、Mat_Graph、
 *      campus_undirected、campus_directed、create_graph、create_directed_graph。
 *   2. 不要再重复定义另一套图和矩阵，也不要再写第二个 main。
 *   3. 函数从参数接收起点和结果数组，不要把起点写死成 1。
 *   4. 写好后在下面的 run_all_algorithms 中按顺序调用并打印结果。
 */

/* ======================== 八、打印顺序和一键运行 ======================== */

/*
 * 函数：print_order
 * 功能：把 order[0..count-1] 中的顶点编号用箭头连接后打印，
 *       下一行打印实际访问的顶点数量。
 */
void print_order(const char *algorithm, const int order[], int count)
{
    int i;  /* order 数组的下标 */

    printf("%s: ", algorithm);          /* 先标明算法名称 */
    for (i = 0; i < count; ++i) {
        if (i > 0) printf(" -> ");      /* 除第一个数外，每个数前面打印箭头 */
        printf("%d", order[i]);         /* 打印第 i 个访问到的顶点编号 */
    }
    printf("\n共访问 %d 个顶点。\n", count);
}

/*
 * 函数：run_all_algorithms
 * 功能：对一张图，从用户输入的起点 start 出发，依次运行所有已经实现的算法。
 *
 * 当前 C 只写好了 BFS 和 DFS，所以这里先依次输出这两个算法。
 * 其他成员以后在【其他成员接入位置】继续追加自己的函数调用和打印即可。
 */
void run_all_algorithms(const char *graph_name, Mat_Graph *G, int start)
{
    int order[MAXSIZE];   /* 每次遍历得到的顶点编号顺序 */
    int count;            /* 本次遍历实际访问的顶点数量 */

    /* 打印当前是哪张图、从哪里出发，使多组结果容易区分。 */
    printf("\n==================== %s | 起始地点 %d ====================\n",
           graph_name, start);

    /* C 负责的算法一：广度优先遍历 BFS。 */
    count = bfs(G, start, order);
    print_order("BFS 访问顺序", order, count);

    /* C 负责的算法二：深度优先遍历 DFS。 */
    count = dfs(G, start, order);
    print_order("DFS 访问顺序", order, count);

    /*
     * 【其他成员接入位置】
     * 以后把以下调用按课堂展示顺序加在这里，并打印各自的结果：
     *   run_dijkstra(G, start, ...);   D 负责
     *   run_floyd(G, ...);             A 负责
     *   run_prim(G, start, ...);       E 负责
     *   run_kruskal(G, ...);           F 负责
     *
     * BFS、DFS、Dijkstra、Floyd 在无向图和有向图上都运行。
     * Prim、Kruskal 只在无向图上计算；对有向图应输出规定的无 MST 提示。
     */
}

/* ======================== 九、主函数 ======================== */

int main(void)
{
    Mat_Graph G;   /* 用来分别保存无向图和有向图 */
    int start;     /* 用户输入的起始地点编号，不设默认值 */

    /*
     * 唯一需要输入的内容：起始地点编号。
     * 不询问地图类型，也不预先默认从 1 开始。
     */
    printf("请输入起始地点编号（1~%d）：", CAMPUS_N);
    if (scanf("%d", &start) != 1) {
        printf("输入无效：起始地点编号必须是 1~%d 之间的整数。\n", CAMPUS_N);
        return 1;
    }
    if (start < 1 || start > CAMPUS_N) {
        printf("起始地点编号不存在，请输入 1~%d 之间的整数。\n", CAMPUS_N);
        return 1;
    }

    /*
     * 输入正确后直接显示全部现有算法结果，不再要求用户选择有向或无向：
     *   第一步：加载并运行无向图上的所有算法；
     *   第二步：加载并运行有向图上的所有算法。
     */
    create_graph(&G);             /* 创建含 11 条道路的无向校园图 */
    run_all_algorithms("交大校园无向图", &G, start);

    create_directed_graph(&G);    /* 创建含 14 条有向边的校园图 */
    run_all_algorithms("交大校园有向图", &G, start);

    return 0;   /* 全部结果已经输出，程序正常结束 */
}

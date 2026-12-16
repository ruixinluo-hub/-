/*
 * 文件名：bfs.c
 * 功能：广度优先遍历（BFS）的完整单文件 C 语言程序。
 *
 * 这个文件不需要任何自己编写的 .h 文件，里面已经包括：
 *   1. 邻接矩阵的数据结构 Mat_Graph
 *   2. 写死在代码里的两张交大校园地图
 *   3. 广度优先遍历函数 bfs
 *   4. 输入起点、输出 BFS 顺序的 main 函数
 *
 * 编译方法举例：
 *   Visual Studio 开发者命令行：cl /utf-8 bfs.c
 *   GCC：gcc -std=c11 bfs.c -o bfs
 *
 * 运行后先输入 1（无向图）或 2（有向图），再输入起点编号 1 到 7。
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
    G->edge_num = 14;             /* 数一下矩阵中非对角、非 NO_EDGE 的格子共 14 个 */

    for (i = 0; i < CAMPUS_N; ++i) {
        G->vertex[i] = i + 1;
        for (j = 0; j < CAMPUS_N; ++j)
            G->arc[i][j] = campus_directed[i][j];
    }
}

/* ======================== 四、BFS 使用的全局变量 ======================== */

int visited[MAXSIZE];   /* visited[i]=1 表示下标为 i 的顶点已经访问或已经入队 */
int queue[MAXSIZE];     /* 手写稿中的顺序队列，保存的是顶点下标 0..n-1 */

/* ======================== 五、广度优先遍历算法 ======================== */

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

/* ======================== 六、打印结果 ======================== */

/*
 * 函数：print_order
 * 功能：把 order[0..count-1] 中的顶点编号用箭头连接后打印出来。
 */
void print_order(const char *algorithm, const int order[], int count)
{
    int i;  /* order 数组的下标 */

    printf("%s: ", algorithm);          /* 先标明是 BFS 还是 DFS */
    for (i = 0; i < count; ++i) {
        if (i > 0) printf(" -> ");      /* 除第一个数外，每个数前面打印箭头 */
        printf("%d", order[i]);         /* 打印第 i 个访问到的顶点编号 */
    }
    printf("\n");
}

/* ======================== 七、主函数 ======================== */

int main(void)
{
    Mat_Graph G;          /* 保存本次要遍历的图 */
    int map_type;         /* 用户选择的图：1 表示无向图，2 表示有向图 */
    int start;            /* 用户动态输入的起点编号 */
    int order[MAXSIZE];   /* 保存 bfs 返回的访问顺序 */
    int count;            /* 保存 bfs 实际访问的顶点数量 */

    /* 第一问：选择要演示哪张内置图。 */
    printf("请选择地图类型（1=无向图，2=有向图）：");
    if (scanf("%d", &map_type) != 1) {
        printf("输入错误：地图类型必须是整数。\n");
        return 1;
    }

    if (map_type == 1) {
        create_graph(&G);             /* 创建无向图 */
        printf("已加载：交大校园无向图。\n");
    } else if (map_type == 2) {
        create_directed_graph(&G);    /* 创建有向图 */
        printf("已加载：交大校园有向图。\n");
    } else {
        printf("地图类型只能是 1 或 2。\n");
        return 1;
    }

    /* 第二问：动态输入起点编号，而不是把起点写死在程序里。 */
    printf("请输入起点编号（1~%d）：", G.vertex_num);
    if (scanf("%d", &start) != 1) {
        printf("输入错误：起点编号必须是整数。\n");
        return 1;
    }
    if (start < 1 || start > G.vertex_num) {
        printf("起点编号不存在，请输入 1~%d。\n", G.vertex_num);
        return 1;
    }

    /* 调用 BFS，得到访问顺序和访问数量。 */
    count = bfs(&G, start, order);
    if (count == 0) {
        printf("遍历失败：图或起点参数无效。\n");
        return 1;
    }

    /* 按评分要求明确输出算法名称、起点、顶点编号顺序和访问数量。 */
    printf("\n算法：广度优先遍历 BFS\n");
    printf("起点：%d\n", start);
    print_order("BFS 访问顺序", order, count);
    printf("共访问 %d 个顶点。\n", count);

    return 0;   /* 程序正常结束 */
}

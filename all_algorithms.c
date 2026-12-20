// 文件名：all_algorithms.c
// 功能：独立的命令行综合演示程序，读取一个真实的 txt 地图文件并依次完成：
//       1. 判断有向图或无向图；2. BFS、DFS 遍历；3. Prim、Kruskal 最小生成树；
//       4. Dijkstra 求用户指定起终点之间的最短距离和经过的顶点。
// 说明：本文件只使用 C 标准库，可以单独编译运行；其他算法文件和界面代码都不需要加入。
//       其他算法文件继续留给 UI 工程调用，本文件与界面演示无关。
// 输入文件格式：第一个整数是顶点数 n，随后是 n*n 个整数，空白字符分隔；
//               主对角线为 0，20000 表示没有直接道路，其余整数为道路距离。

#define _CRT_SECURE_NO_WARNINGS   // 允许 Visual Studio 使用标准 scanf、fopen 等函数

#include <ctype.h>                // isspace、isdigit
#include <limits.h>               // INT_MAX
#include <stdio.h>                // FILE、fopen、printf、scanf、fgets 等
#include <string.h>               // strlen、strcpy

// ======================== 一、宏定义和数据结构 ========================

#define MAXSIZE 100               // 邻接矩阵最多容纳的顶点数，与手写稿一致
#define MAXEDGE (MAXSIZE * (MAXSIZE - 1) / 2) // 无向完全图最多边数，防止边表越界
#define NO_EDGE 20000             // 输入矩阵中表示“没有直接道路”的特殊值
#define MAX 0x7fffffff            // 手写稿中表示无穷大或尚未找到候选边的值

typedef int VertexType;           // 顶点编号类型，本项目编号为 1..n
typedef int EdgeType;             // 边权类型，道路距离为整数

// 邻接矩阵图：字段名称与手写稿 Mat_Graph 保持一致
typedef struct {
    VertexType vertex[MAXSIZE];           // vertex[i] 保存下标 i 对应的顶点编号
    EdgeType arc[MAXSIZE][MAXSIZE];       // arc[i][j] 保存 i 到 j 的直接距离
    int vertex_num;                       // 图中实际顶点数量 n
    int edge_num;                         // 图中的边数，供展示和统计使用
} Mat_Graph;

// 边表元素：Kruskal 和 Prim 都用它记录一条选中的边
typedef struct {
    int begin;    // 边的第一个端点下标
    int end;      // 边的第二个端点下标
    int weight;   // 这条边的道路距离
} Edge;

// BFS 的访问标记和顺序队列；DFS 与 BFS 会各自清零，所以共用 visited
static int visited[MAXSIZE];      // visited[i]=1 表示下标 i 已经访问或入队
static int queue[MAXSIZE];        // BFS 顺序队列，保存顶点下标
// 函数 dijkstra 计算完局部 distance[]、path[] 后复制到这里，供输出函数读取
static int saved_distance[MAXSIZE]; // 起点到下标 i 的最终最短距离
static int saved_path[MAXSIZE];     // 最短路径上 i 的前驱顶点下标

// ======================== 二、图文件读取与方向判断 ========================

// 函数：next_integer
// 功能：从文件中跳过空白后读取一个十进制整数；成功返回 1，失败返回 0
static int next_integer(FILE *fp, int *out)
{
    int c;              // 当前读到的字符
    int sign = 1;       // 正负号，默认正数
    int value = 0;      // 累积读出的整数
    int digit;          // 当前十进制数字

    // 跳过空格、换行、制表符等空白字符
    do {
        c = fgetc(fp);
    } while (c != EOF && isspace((unsigned char)c));

    if (c == EOF) return 0;             // 已经到文件末尾
    if (c == '-') {                     // 处理负号，后面再检查矩阵不允许负的道路
        sign = -1;
        c = fgetc(fp);
    }
    if (c == EOF || !isdigit((unsigned char)c)) return 0; // 不是数字则文件格式错误

    // 逐位累积，并检查 int 是否溢出
    while (c != EOF && isdigit((unsigned char)c)) {
        digit = c - '0';
        if (value > (INT_MAX - digit) / 10) return 0;
        value = value * 10 + digit;
        c = fgetc(fp);
    }
    if (c != EOF) ungetc(c, fp);        // 把分隔符放回，供下一次读取处理
    *out = sign * value;
    return 1;
}

// 函数：read_graph
// 功能：读取 txt 中的顶点数 n 和 n*n 个邻接矩阵元素，成功返回 1，失败返回 0
static int read_graph(const char *file_name, Mat_Graph *G)
{
    FILE *fp;               // 输入文件指针
    unsigned char bom[3];   // 用于识别 UTF-8 BOM
    int i, j;               // 矩阵行下标、列下标
    int value;              // 暂存读到的矩阵元素
    int n;                  // 读到的顶点数量

    fp = fopen(file_name, "rb");         // 以二进制读方式打开，后续仍按字符读取
    if (fp == NULL) {
        printf("无法打开地图文件：%s\n", file_name);
        return 0;
    }

    // 有些 UTF-8 文件开头带 BOM，读取前先跳过；不是 BOM 就回到文件开头
    if (fread(bom, 1, 3, fp) == 3 &&
        bom[0] == 0xEF && bom[1] == 0xBB && bom[2] == 0xBF) {
        // 已经越过了 BOM，不需要其他处理
    } else {
        rewind(fp);
    }

    if (!next_integer(fp, &n) || n < 1 || n > MAXSIZE) {
        printf("文件格式错误或顶点数不在 1~%d 之间。\n", MAXSIZE);
        fclose(fp);
        return 0;
    }

    G->vertex_num = n;
    G->edge_num = 0;
    for (i = 0; i < n; ++i) {
        G->vertex[i] = i + 1;           // 顶点编号从 1 开始，矩阵下标从 0 开始
        for (j = 0; j < n; ++j) {
            if (!next_integer(fp, &value) || value < 0) {
                printf("文件矩阵不完整或包含负数，读取失败。\n");
                fclose(fp);
                return 0;
            }
            G->arc[i][j] = value;       // 保存原始矩阵元素
        }
    }
    fclose(fp);
    return 1;
}

// 函数：has_road
// 功能：判断一个矩阵元素是否表示可以直接通行的道路
static int has_road(int weight)
{
    return weight > 0 && weight != NO_EDGE;
}

// 函数：graph_is_directed
// 功能：比较每对相反方向的矩阵元素，只要不对称就判断为有向图；
//       同时顺便统计 edge_num。返回 1 表示有向图，返回 0 表示无向图。
static int graph_is_directed(Mat_Graph *G)
{
    int i, j;           // 顶点下标
    int directed = 0;   // 先假设无向图，发现不对称后改为 1
    int a, b;           // arc[i][j] 和 arc[j][i]

    G->edge_num = 0;
    for (i = 0; i < G->vertex_num; ++i) {
        for (j = i + 1; j < G->vertex_num; ++j) {
            a = G->arc[i][j];
            b = G->arc[j][i];
            // 手写数据中无路可能写 0 或 NO_EDGE，比较方向时把它们看成同一种“无路”
            if (a == 0) a = NO_EDGE;
            if (b == 0) b = NO_EDGE;
            if (a != b) directed = 1;   // 两个方向不同，说明是有向图
        }
    }

    if (directed) {
        // 有向图的边数按所有有序边统计，i!=j 且两个方向都不是无路
        for (i = 0; i < G->vertex_num; ++i)
            for (j = 0; j < G->vertex_num; ++j)
                if (i != j && has_road(G->arc[i][j])) ++G->edge_num;
    } else {
        // 无向图每条道路在上下三角各出现一次，只统计上三角
        for (i = 0; i < G->vertex_num; ++i)
            for (j = i + 1; j < G->vertex_num; ++j)
                if (has_road(G->arc[i][j])) ++G->edge_num;
    }
    return directed;
}

// ======================== 三、图的遍历：BFS 与 DFS ========================

// 函数：bfs
// 功能：广度优先遍历；G 是图，start 是用户输入的起始编号 1..n，
//       order 保存访问顺序，返回实际访问到的顶点数量
static int bfs(Mat_Graph *G, int start, int order[])
{
    int front = 0;       // 队头位置
    int rear = 0;        // 队尾下一个空位
    int count = 0;       // 已访问顶点数，也是 order 的写入位置
    int i, j;            // i 是当前队头下标，j 是准备检查的邻接点下标
    int weight;          // arc[i][j] 的值

    for (i = 0; i < G->vertex_num; ++i) visited[i] = 0; // 清零访问标记
    i = start - 1;                     // 编号 1..n 转成矩阵下标 0..n-1
    visited[i] = 1;                    // 起点已访问
    order[count++] = G->vertex[i];     // 记录起点编号
    queue[rear++] = i;                 // 起点入队

    while (front < rear) {             // 队列不空就继续
        i = queue[front++];            // 取出队头，front 向后移动
        for (j = 0; j < G->vertex_num; ++j) { // 从小编号到大编号找邻接点
            weight = G->arc[i][j];
            if (has_road(weight) && visited[j] == 0) {
                visited[j] = 1;        // 入队时立刻标记，防止重复入队
                order[count++] = G->vertex[j]; // 保存访问顺序
                queue[rear++] = j;     // 邻接点入队
            }
        }
    }
    return count;
}

// 函数：dfs_visit
// 功能：DFS 的递归部分，访问下标 i 并尽可能向未访问邻居深入，结束后回溯
static void dfs_visit(Mat_Graph *G, int i, int order[], int *count)
{
    int j;              // 准备检查的邻居下标
    int weight;         // arc[i][j] 的值

    visited[i] = 1;                    // 进入顶点立刻标记已访问
    order[(*count)++] = G->vertex[i];  // 记录当前顶点编号
    for (j = 0; j < G->vertex_num; ++j) { // 按编号从小到大找邻居
        weight = G->arc[i][j];
        if (has_road(weight) && visited[j] == 0)
            dfs_visit(G, j, order, count); // 有未访问邻居就继续深入
    }
}

// 函数：dfs
// 功能：深度优先遍历入口；start 是用户输入的起始编号，
//       order 保存顺序，返回实际访问到的顶点数量
static int dfs(Mat_Graph *G, int start, int order[])
{
    int i;              // 清零访问标记时使用
    int count = 0;      // 访问顶点计数

    for (i = 0; i < G->vertex_num; ++i) visited[i] = 0; // 每次调用重新清零
    dfs_visit(G, start - 1, order, &count); // 用户编号转下标后开始递归
    return count;
}

// 函数：print_order
// 功能：按统一格式打印 BFS 或 DFS 的访问顺序及顶点数量
static void print_order(const char *algorithm, const int order[], int count)
{
    int i;              // order 数组下标
    printf("%s遍历顺序：", algorithm);
    for (i = 0; i < count; ++i) {
        if (i > 0) printf(" -> ");
        printf("%d", order[i]);
    }
    printf("\n共访问 %d 个顶点。\n", count);
}

// ======================== 四、最小生成树：Prim 与 Kruskal ========================

// 函数：prim
// 功能：按手写稿思路从用户输入起点构建 Prim 最小生成树，并输出选边顺序、边和总代价
static void prim(Mat_Graph *G, int start)
{
    int weight[MAXSIZE];       // weight[j]：树外顶点 j 到当前生成树的最小边权；0 表示已入树
    int vex_index[MAXSIZE];    // vex_index[j]：产生 weight[j] 的树内端点下标
    int min;                   // 本轮最小候选边权
    int i, j, k;               // i 控制轮次，j 扫描顶点，k 是本轮选入顶点
    int root = start - 1;      // 起点下标，不能用固定顶点 A 或编号 1 代替
    int count = 0;             // 已经选入的边数
    long long total = 0;       // 总代价可能超过 int，用 long long 保存
    Edge chosen[MAXSIZE - 1];  // 按选入顺序保存边，成功后再统一打印

    // 从起点所在行初始化每个树外顶点到树的直接候选边
    for (i = 0; i < G->vertex_num; ++i) {
        if (i == root || !has_road(G->arc[root][i]))
            weight[i] = MAX;   // 根或没有直达道路时暂记无穷大
        else
            weight[i] = G->arc[root][i];
        vex_index[i] = root;
    }
    weight[root] = 0;          // 起点先放入生成树

    // 已有起点，还需选出 vertex_num-1 条边
    for (i = 1; i < G->vertex_num; ++i) {
        min = MAX;
        k = -1;
        // 从树外候选顶点中选择权值最小的一个
        for (j = 0; j < G->vertex_num; ++j) {
            if (weight[j] != 0 && weight[j] < min) {
                min = weight[j];
                k = j;
            }
        }
        if (k == -1) {         // 找不到跨出生成树的边，说明图不连通
            printf("Prim：该无向图不连通，无法生成覆盖所有顶点的最小生成树。\n");
            return;
        }

        // 保存选中的边，再令 weight[k]=0 表示顶点 k 已经加入生成树
        chosen[count].begin = vex_index[k];
        chosen[count].end = k;
        chosen[count].weight = min;
        ++count;
        total += min;
        weight[k] = 0;

        // 新加入 k 后，检查能否用 k 的边把树外顶点接得更便宜
        for (j = 0; j < G->vertex_num; ++j) {
            if (weight[j] != 0 && has_road(G->arc[k][j]) &&
                G->arc[k][j] < weight[j]) {
                weight[j] = G->arc[k][j];
                vex_index[j] = k;
            }
        }
    }

    printf("Prim 最小生成树（起点 %d）：\n", start);
    for (i = 0; i < count; ++i) {
        printf("  第 %d 步：(%d,%d)，权值 %d\n", i + 1,
               G->vertex[chosen[i].begin], G->vertex[chosen[i].end],
               chosen[i].weight);
    }
    printf("  共选 %d 条边，Prim 总代价：%lld\n", count, total);
}

// 函数：swap
// 功能：交换边表中下标 i 和 j 的两个 Edge 元素
static void swap(Edge *edges, int i, int j)
{
    Edge t = edges[i];          // 临时保存第 i 个元素
    edges[i] = edges[j];
    edges[j] = t;
}

// 函数：sortEdges
// 功能：按手写稿的交换排序法，把边表 edges[0..edge_num-1] 按权值从小到大排列
static void sortEdges(Edge edges[], int edge_num)
{
    int i, j;                   // 两层循环下标
    for (i = 0; i < edge_num; ++i)
        for (j = i + 1; j < edge_num; ++j)
            if (edges[i].weight > edges[j].weight)
                swap(edges, i, j);
}

// 函数：find
// 功能：并查集查找；沿 parent 找 index 所在集合的根下标并返回
static int find(int *parent, int index)
{
    while (parent[index] != index)
        index = parent[index];
    return index;
}

// 函数：kruskal
// 功能：按手写稿思路提取无向边表、按权值排序、用并查集判环并输出最小生成树
static void kruskal(Mat_Graph *G)
{
    Edge edges[MAXEDGE];       // 保存矩阵上三角中的所有无向边
    Edge chosen[MAXSIZE - 1];  // 保存最终选入的最小生成树边
    int k = 0;                 // 边表当前数量/写入下标
    int parent[MAXSIZE];       // 并查集双亲数组，根的双亲指向自己
    int n, m;                  // 一条边两个端点所在集合的根，不是顶点数量
    int i, j;                  // 扫描下标
    int count = 0;             // 已选入的树边数量
    long long total = 0;       // 最小生成树总代价

    // 第一步：只扫描上三角，每个无向道路只收集一次
    for (i = 0; i < G->vertex_num; ++i) {
        for (j = i + 1; j < G->vertex_num; ++j) {
            if (has_road(G->arc[i][j])) {
                edges[k].begin = i;
                edges[k].end = j;
                edges[k].weight = G->arc[i][j];
                ++k;
            }
        }
    }
    sortEdges(edges, k);       // 所有候选边按权值从小到大排序

    // 第二步：初始化并查集，每个顶点各自是一个集合的根
    for (i = 0; i < G->vertex_num; ++i) parent[i] = i;

    // 第三步：依次尝试最轻的边，两个端点根不同才选入，否则会形成环
    for (i = 0; i < k && count < G->vertex_num - 1; ++i) {
        n = find(parent, edges[i].begin);
        m = find(parent, edges[i].end);
        if (n != m) {
            parent[n] = m;     // 合并两个集合
            chosen[count++] = edges[i];
            total += edges[i].weight;
        }
    }

    if (count != G->vertex_num - 1) { // 选不满 n-1 条，说明无向图不连通
        printf("Kruskal：该无向图不连通，无法生成覆盖所有顶点的最小生成树。\n");
        return;
    }

    printf("Kruskal 最小生成树：\n");
    for (i = 0; i < count; ++i) {
        printf("  第 %d 步：(%d,%d)，权值 %d\n", i + 1,
               G->vertex[chosen[i].begin], G->vertex[chosen[i].end],
               chosen[i].weight);
    }
    printf("  共选 %d 条边，Kruskal 总代价：%lld\n", count, total);
}

// ======================== 五、最短路径：Dijkstra ========================

// 函数：choose
// 功能：在尚未确定最短距离的顶点中，选择 distance 最小者的下标；找不到返回 -1
static int choose(int distance[], int found[], int vertex_num)
{
    int min = MAX;             // 当前最小候选距离
    int minPos = -1;           // 最小候选顶点的下标
    int i;                     // 扫描下标
    for (i = 0; i < vertex_num; ++i) {
        if (distance[i] < min && found[i] == 0) {
            min = distance[i];
            minPos = i;
        }
    }
    return minPos;
}

// 函数：dijkstra
// 功能：按手写稿逻辑，从下标 begin 对应的起点求到其余各顶点的最短距离；
//       结果保存到全局 distance[] 和 path[]（path 保存前驱下标）
static void dijkstra(Mat_Graph *G, int begin)
{
    int distance[MAXSIZE];     // distance[i] 保存起点到下标 i 的当前最短距离
    int path[MAXSIZE];         // path[i] 保存 i 的前驱顶点下标
    int found[MAXSIZE];        // found[i]=1 表示 i 的最短距离已经确定
    int next;                  // 本轮确定的顶点下标
    int i, j;                  // 循环变量
    int w;                     // 当前直接边权
    long long candidate;       // 经过 next 到达 j 的候选距离，防止加法溢出

    // 初始化：所有点未确定、无前驱、距离暂为无穷大
    for (i = 0; i < MAXSIZE; ++i) {
        found[i] = 0;
        path[i] = -1;
        distance[i] = MAX;
    }

    // 从起点这一行读取直接道路，初始化起点到各点的暂定距离和前驱
    for (i = 0; i < G->vertex_num; ++i) {
        w = G->arc[begin][i];
        if (has_road(w)) {
            distance[i] = w;
            path[i] = begin;
        }
    }
    found[begin] = 1;          // 起点本身已确定
    distance[begin] = 0;       // 起点到自身距离为 0
    path[begin] = -1;          // 起点的前驱为空

    // 已有一个顶点确定，还需确定其余 vertex_num-1 个顶点
    for (i = 1; i < G->vertex_num; ++i) {
        next = choose(distance, found, G->vertex_num);
        if (next == -1) break; // 剩余顶点都不可达
        found[next] = 1;       // 本轮确定顶点 next

        // 用 next 作为中转，尝试更新所有尚未确定的邻接点
        for (j = 0; j < G->vertex_num; ++j) {
            w = G->arc[next][j];
            if (found[j] || !has_road(w) || distance[next] == MAX) continue;
            candidate = (long long)distance[next] + w;
            if (candidate < distance[j]) {
                distance[j] = (int)candidate;
                path[j] = next; // 记录 j 的前驱是 next
            }
        }
    }
    // 把本次 Dijkstra 的结果保存下来，供 print_shortest_path 查询终点和回溯路径
    for (i = 0; i < MAXSIZE; ++i) {
        saved_distance[i] = distance[i];
        saved_path[i] = path[i];
    }
}

// 函数：print_shortest_path
// 功能：使用 Dijkstra 结果，输出 source 到 target 的最短距离和完整经过顶点
static void print_shortest_path(Mat_Graph *G, int source, int target)
{
    int s = source - 1;        // 用户编号转矩阵下标
    int t = target - 1;
    int reversed[MAXSIZE];     // 从终点沿前驱倒着收集路径
    int len = 0;               // 路径顶点数量
    int cur = t;               // 当前回溯到的顶点下标
    int i;                     // 输出下标

    dijkstra(G, s);
    if (saved_distance[t] == MAX) {
        printf("从顶点 %d 到顶点 %d 不可达，没有最短路径。\n", source, target);
        return;
    }

    // 手写 path[i] 保存 i 的前驱；从终点一路回溯到起点，再逆序输出
    while (cur != -1) {
        reversed[len++] = cur;
        if (cur == s) break;
        cur = saved_path[cur];
    }
    printf("起点 %d 到终点 %d 的最短距离：%d\n", source, target, saved_distance[t]);
    printf("经过的顶点：");
    for (i = len - 1; i >= 0; --i) {
        if (i != len - 1) printf(" -> ");
        printf("%d", G->vertex[reversed[i]]);
    }
    printf("\n");
}

// ======================== 六、主函数：按指定顺序完成全部功能 ========================

int main(int argc, char *argv[])
{
    Mat_Graph G;               // 从 txt 文件读入的图
    char file_name[1024];      // 手动输入的文件路径
    const char *input_path;    // 最终使用的文件路径
    int directed;              // 1 表示有向图，0 表示无向图
    int start;                 // BFS、DFS 和 Prim 共用的起点编号
    int source, target;        // Dijkstra 的起点编号和终点编号
    int order[MAXSIZE];        // 保存 BFS/DFS 的访问顺序
    int count;                 // 保存遍历访问数量
    size_t len;                // 文件路径长度

    // 文件路径可以由命令行参数传入；没有参数时提示用户输入，直接回车默认 test.txt
    if (argc > 2) {
        printf("用法：%s [地图文件.txt]\n", argv[0]);
        return 1;
    }
    if (argc == 2) {
        input_path = argv[1];
    } else {
        printf("请输入地图文件路径（直接回车默认 test.txt）：");
        if (fgets(file_name, (int)sizeof(file_name), stdin) == NULL) return 1;
        len = strlen(file_name);
        while (len > 0 && (file_name[len - 1] == '\n' || file_name[len - 1] == '\r'))
            file_name[--len] = '\0';
        if (len == 0) strcpy(file_name, "test.txt");
        input_path = file_name;
    }

    if (!read_graph(input_path, &G)) return 1;

    // 第一项：判断并输出这是有向图还是无向图
    directed = graph_is_directed(&G);
    printf("这是%s向图\n", directed ? "有" : "无");
    printf("顶点数：%d，边数：%d\n", G.vertex_num, G.edge_num);

    // 第二项：输入一次起始地点，依次输出 BFS 和 DFS 的顺序
    printf("\n===== 图的遍历 =====\n");
    printf("请输入起始地点：");
    if (scanf("%d", &start) != 1) {
        printf("输入无效：起始地点必须是整数。\n");
        return 1;
    }
    if (start < 1 || start > G.vertex_num) {
        printf("起始地点不存在，请输入 1~%d 之间的编号。\n", G.vertex_num);
        return 1;
    }
    count = bfs(&G, start, order);
    print_order("BFS", order, count);
    count = dfs(&G, start, order);
    print_order("DFS", order, count);

    // 第三项：无向图分别运行 Prim 和 Kruskal；有向图按题目要求给出提示
    printf("\n===== 最小生成树 =====\n");
    if (directed) {
        printf("当前所给图是有向图，没有最小生成树\n");
    } else {
        prim(&G, start);       // Prim 使用前面输入的起点
        kruskal(&G);           // Kruskal 不依赖起点
    }

    // 第四项：输入起点和终点，用 Dijkstra 求最短距离和完整路径
    printf("\n===== 最短路径 =====\n");
    printf("请输入起点和终点：");
    if (scanf("%d %d", &source, &target) != 2) {
        printf("输入无效：请用空格分隔输入两个整数编号。\n");
        return 1;
    }
    if (source < 1 || source > G.vertex_num ||
        target < 1 || target > G.vertex_num) {
        printf("起点或终点不存在，请输入 1~%d 之间的编号。\n", G.vertex_num);
        return 1;
    }
    print_shortest_path(&G, source, target);
    return 0;
}

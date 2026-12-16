#include "bfs/bfs.h"
#include "dfs/dfs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

static void print_order(const char *algorithm, const int order[], int count)
{
    int i;
    printf("%s：", algorithm);
    if (count == 0) {
        puts("输入无效");
        return;
    }
    for (i = 0; i < count; ++i)
        printf("%s%d", i ? " → " : "", order[i]);
    printf("\n访问顶点数：%d\n", count);
}

static int run_graph(const char *title, const Mat_Graph *G, int start)
{
    int bfs_order[MAXSIZE];
    int dfs_order[MAXSIZE];
    int bfs_count;
    int dfs_count;

    printf("\n%s | 起点 %d | %d 个顶点\n", title, start, G->vertex_num);
    bfs_count = bfs(G, start, bfs_order);
    dfs_count = dfs(G, start, dfs_order);
    if (bfs_count == 0) {
        fprintf(stderr, "起点必须在 1..%d 之间。\n", G->vertex_num);
        return 1;
    }
    print_order("BFS", bfs_order, bfs_count);
    print_order("DFS", dfs_order, dfs_count);
    return 0;
}

static int parse_start(const char *text, int *start)
{
    char *end = NULL;
    long value = strtol(text, &end, 10);
    if (text == end || *end != '\0' || value < 1 || value > MAXSIZE)
        return 0;
    *start = (int)value;
    return 1;
}

static void usage(const char *program)
{
    fprintf(stderr,
            "用法：%s [undirected|directed] [起点编号]\n"
            "不带参数时，以起点 1 演示两张内置校园图。\n",
            program);
}

int main(int argc, char **argv)
{
    Mat_Graph G;
    int start = 1;
    int mode = -1; /* -1 两张都演示；0 无向；1 有向 */
    int failed = 0;

#ifdef _WIN32
    UINT previous = GetConsoleOutputCP();
    if (previous) SetConsoleOutputCP(CP_UTF8);
#endif

    if (argc != 1 && argc != 2 && argc != 3) {
        usage(argv[0]);
        return 1;
    }
    if (argc >= 2) {
        if (strcmp(argv[1], "undirected") == 0)
            mode = 0;
        else if (strcmp(argv[1], "directed") == 0)
            mode = 1;
        else {
            usage(argv[0]);
            return 1;
        }
    }
    if (argc == 3 && !parse_start(argv[2], &start)) {
        fprintf(stderr, "起点编号无效：%s\n", argv[2]);
        return 1;
    }

    if (mode != 1) {
        create_graph(&G);
        failed |= run_graph("交大校园无向图", &G, start);
    }
    if (mode != 0) {
        create_directed_graph(&G);
        failed |= run_graph("交大校园有向图", &G, start);
    }

#ifdef _WIN32
    if (previous) SetConsoleOutputCP(previous);
#endif
    return failed;
}

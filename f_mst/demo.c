/* 仅独立测试目标启用此入口。正式程序由 all_algorithms.c 或 UI 提供 main。 */
#ifdef F_MST_DEMO
#include "kruskal.h"
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

/* 按任意空白分隔，拒绝溢出、负距离和夹杂非数字的字段。 */
static int next_number(FILE *file, int *out)
{
    int c;
    do { c = fgetc(file); } while (isspace(c));
    if (!isdigit(c)) return 0;
    int value = 0;
    do {
        int digit = c - '0';
        if (value > (INT_MAX - digit) / 10) return 0;
        value = value * 10 + digit;
        c = fgetc(file);
    } while (isdigit(c));
    if (c != EOF && !isspace(c)) return 0;
    *out = value;
    return 1;
}

static int read_map(FILE *file, Mat_Graph *G)
{
    unsigned char prefix[3];
    if (fread(prefix, 1, 3, file) != 3 || memcmp(prefix, "\xef\xbb\xbf", 3))
        rewind(file);

    if (!next_number(file, &G->vertex_num) ||
        G->vertex_num < 1 || G->vertex_num > MAXSIZE) return 0;
    /* 文件不含景点名称，按读取顺序分配编号。 */
    for (int i = 0; i < G->vertex_num; ++i) {
        G->vertex[i] = i + 1;
        for (int j = 0; j < G->vertex_num; ++j)
            if (!next_number(file, &G->arc[i][j])) return 0;
    }
    int c;
    do { c = fgetc(file); } while (isspace(c));
    return c == EOF && !ferror(file);
}

/* 选入的边是已扫描边的有序子序列，其他边因为成环被跳过。 */
static void show_steps(const Mat_Graph *G, const KruskalResult *r)
{
    int next = 0;
    long long total = 0;
    for (int i = 0; i < r->scanned_count; ++i) {
        Edge e = r->scanned[i];
        int accepted = next < r->count && e.begin == r->edges[next].begin &&
                       e.end == r->edges[next].end;
        if (accepted) {
            total += e.weight;
            ++next;
        }
        printf("  %s (%d,%d)  权值 %d  累计 %lld\n",
               accepted ? "选入" : "成环，跳过",
               G->vertex[e.begin], G->vertex[e.end], e.weight, total);
    }
}

static int run(const char *path, int trace)
{
    FILE *file = fopen(path, "rb");
    if (!file) {
        fprintf(stderr, "无法打开地图文件 %s\n", path);
        return 1;
    }
    Mat_Graph map = {0};
    int valid = read_map(file, &map);
    fclose(file);
    if (!valid) {
        fprintf(stderr, "地图读取失败，请检查顶点数、矩阵数据和可用内存。\n");
        return 1;
    }
    printf("\nKruskal | %s | %d 个顶点\n", path, map.vertex_num);
    kruskal(&map);
    const KruskalResult *r = kruskal_result();
    if (r->status != MST_OK) {
        puts(mst_message(r->status));
    } else {
        if (trace) show_steps(&map, r);
        printf("选边顺序");
        for (int i = 0; i < r->count; ++i)
            printf("%s(%d,%d)", i ? " -> " : " ", map.vertex[r->edges[i].begin], map.vertex[r->edges[i].end]);
        if (!r->count) printf(" 无需选边");
        printf("\n总代价 ");
        for (int i = 0; i < r->count; ++i)
            printf("%d%s", r->edges[i].weight, i + 1 == r->count ? " = " : " + ");
        printf("%lld\n", r->total);
    }
    return r->status == MST_INVALID;
}

int main(int argc, char **argv)
{
#ifdef _WIN32
    UINT previous = GetConsoleOutputCP();
    if (previous) SetConsoleOutputCP(CP_UTF8);
#endif
    int trace = argc > 1 && !strcmp(argv[1], "--trace");
    int first = trace ? 2 : 1;
    int failed = first >= argc;
    if (failed) fprintf(stderr, "Usage: mst_demo [--trace] map.txt [map2.txt ...]\n");
    for (int i = first; i < argc; ++i) failed |= run(argv[i], trace);
#ifdef _WIN32
    if (previous) SetConsoleOutputCP(previous);
#endif
    return failed;
}
#endif

/* 独立验收入口。正式项目仅需编译 kruskal.c，由 A 提供矩阵。 */
#include "kruskal.h"
#include <ctype.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

typedef struct {
    int n;
    int *cells;
} Matrix;

static int weight(const void *data, int u, int v)
{
    const Matrix *map = data;
    return map->cells[(size_t)(u - 1) * map->n + (v - 1)];
}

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

static int read_map(FILE *file, Matrix *map)
{
    unsigned char prefix[3];
    if (fread(prefix, 1, 3, file) != 3 || memcmp(prefix, "\xef\xbb\xbf", 3))
        rewind(file);

    if (!next_number(file, &map->n) || map->n < 1) return 0;
    size_t n = (size_t)map->n;
    if (n > SIZE_MAX / sizeof(int) / n) return 0;
    map->cells = malloc(n * n * sizeof(int));
    if (!map->cells) return 0;
    for (size_t i = 0; i < n * n; ++i)
        if (!next_number(file, &map->cells[i])) return 0;
    int c;
    do { c = fgetc(file); } while (isspace(c));
    return c == EOF && !ferror(file);
}

static void show_step(void *user, MstEdge edge, int accepted, long long total)
{
    (void)user;
    printf("  %s (%d,%d)  权值 %d  累计 %lld\n",
           accepted ? "选入" : "成环，跳过", edge.u, edge.v, edge.weight, total);
}

static int run(const char *path, int trace)
{
    FILE *file = fopen(path, "rb");
    if (!file) {
        fprintf(stderr, "无法打开地图文件 %s\n", path);
        return 1;
    }
    Matrix map = {0};
    int valid = read_map(file, &map);
    fclose(file);
    if (!valid) {
        fprintf(stderr, "地图读取失败，请检查顶点数、矩阵数据和可用内存。\n");
        free(map.cells);
        return 1;
    }
    MstGraph graph = {map.n, 0, &map, weight};
    printf("\nKruskal | %s | %d 个顶点\n", path, map.n);
    MstResult r = mst_kruskal(&graph, trace ? show_step : NULL, NULL);
    int error = r.status == MST_NO_MEMORY || r.status == MST_INVALID;
    if (r.status != MST_OK) {
        puts(mst_message(r.status));
    } else {
        printf("选边顺序");
        for (int i = 0; i < r.count; ++i)
            printf("%s(%d,%d)", i ? " -> " : " ", r.edges[i].u, r.edges[i].v);
        if (!r.count) printf(" 无需选边");
        printf("\n总代价 ");
        for (int i = 0; i < r.count; ++i)
            printf("%d%s", r.edges[i].weight, i + 1 == r.count ? " = " : " + ");
        printf("%lld\n", r.total);
    }
    mst_release(&r);
    free(map.cells);
    return error;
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

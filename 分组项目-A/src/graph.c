#define _CRT_SECURE_NO_WARNINGS
#ifdef _MSC_VER
#pragma execution_character_set("utf-8")   /* VS 里让中文字符串按 UTF-8 存进可执行文件 */
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "graph.h"
#ifdef _WIN32
#include <windows.h>
#endif

#define TOKEN_MAX 256          /* 一个数据项（数字或景点名）的最大长度 */
#define GRAPH_MAX_N 10000      /* 顶点数上限，防止申请过大内存 */

/* “无边”判定阈值：数据里 >= 该值的权值视为没有边，可用 graphSetNoEdgeValue 修改 */
static int g_noEdgeValue = GRAPH_NOEDGE_DEFAULT;

void graphSetNoEdgeValue(int value)
{
    if (value > 0) g_noEdgeValue = value;
}

/* ---------- 小工具 ---------- */

/* 把 src 复制到 dst（最多 cap-1 个字符，保证以 '\0' 结尾） */
static void copyStr(char *dst, size_t cap, const char *src)
{
    size_t i = 0;
    while (src[i] && i + 1 < cap) { dst[i] = src[i]; i++; }
    dst[i] = '\0';
}

/* 复制一份动态字符串（相当于 strdup，但标准 C 里没有 strdup，自己写） */
static char *dupStr(const char *s)
{
    size_t len = strlen(s) + 1;
    char *p = (char *)malloc(len);
    if (p) memcpy(p, s, len);
    return p;
}

/* 打开文件：Windows 下先按 UTF-8 转宽字符路径，再用 _wfopen；
   失败再按系统 ANSI 再试一次（命令行参数可能是 ANSI）。这样中文路径也能打开。 */
#ifdef _WIN32
static FILE *openFileForRead(const char *path)
{
    FILE *fp = NULL;
    int n = MultiByteToWideChar(CP_UTF8, 0, path, -1, NULL, 0);
    if (n > 0) {
        wchar_t *w = (wchar_t *)malloc(sizeof(wchar_t) * (size_t)n);
        if (w != NULL) {
            MultiByteToWideChar(CP_UTF8, 0, path, -1, w, n);
            fp = _wfopen(w, L"rb");
            free(w);
        }
    }
    if (fp == NULL) {
        n = MultiByteToWideChar(CP_ACP, 0, path, -1, NULL, 0);
        if (n > 0) {
            wchar_t *w = (wchar_t *)malloc(sizeof(wchar_t) * (size_t)n);
            if (w != NULL) {
                MultiByteToWideChar(CP_ACP, 0, path, -1, w, n);
                fp = _wfopen(w, L"rb");
                free(w);
            }
        }
    }
    return fp;
}
#else
static FILE *openFileForRead(const char *path)
{
    return fopen(path, "rb");
}
#endif

/* 把整个文件读进内存，末尾补 '\0'；失败返回 NULL */
static char *readWholeFile(const char *path)
{
    FILE *fp = openFileForRead(path);
    long len;
    char *buf;

    if (fp == NULL) return NULL;
    if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return NULL; }
    len = ftell(fp);
    if (len < 0) { fclose(fp); return NULL; }
    rewind(fp);

    buf = (char *)malloc((size_t)len + 1);
    if (buf == NULL) { fclose(fp); return NULL; }
    if (len > 0 && fread(buf, 1, (size_t)len, fp) != (size_t)len) { free(buf); fclose(fp); return NULL; }
    buf[len] = '\0';
    fclose(fp);
    return buf;
}

/* ---------- 把文件切成一串“数据项”（空白、逗号、分号都算分隔符） ---------- */

typedef struct {
    const char *p;               /* 当前扫描位置 */
    char        pending[TOKEN_MAX]; /* 预读的一个数据项 */
    int         hasPending;
} Tokenizer;

static int isDelim(unsigned char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == ',' || c == ';';
}

/* 取下一个数据项；有则返回 1，到文件尾返回 0 */
static int nextToken(Tokenizer *tk, char *out, size_t cap)
{
    size_t len = 0;

    if (tk->hasPending) {
        copyStr(out, cap, tk->pending);
        tk->hasPending = 0;
        return 1;
    }
    while (*tk->p && isDelim((unsigned char)*tk->p)) tk->p++;
    if (*tk->p == '\0') return 0;
    while (*tk->p && !isDelim((unsigned char)*tk->p)) {
        if (len + 1 < cap) out[len++] = *tk->p;
        tk->p++;
    }
    out[len] = '\0';
    return 1;
}

/* 偷看一个数据项后再“放回去”，这样既能判断后面是“景点名”还是“矩阵元素” */
static void pushBack(Tokenizer *tk, const char *tok)
{
    copyStr(tk->pending, sizeof(tk->pending), tok);
    tk->hasPending = 1;
}

/* 把整个 token 解析成整数（必须全是数字，允许正负号）：成功返回 1 */
static int parseIntToken(const char *s, int *out)
{
    const char *p = s;
    long v = 0;
    int neg = 0, digits = 0;

    if (*p == '-' || *p == '+') { neg = (*p == '-'); p++; }
    while (*p) {
        if (*p < '0' || *p > '9') return 0;
        digits = 1;
        v = v * 10 + (*p - '0');
        if (v > 2000000000L) v = 2000000000L;
        p++;
    }
    if (!digits) return 0;
    *out = (int)(neg ? -v : v);
    return 1;
}

/* 判断一个 token 是不是“无穷大 / 没有边”的写法：∞、INF、Infinity、#、-、none、null */
static int isInfToken(const char *s)
{
    char low[16];
    size_t i, n = strlen(s);

    if (strcmp(s, "-") == 0 || strcmp(s, "#") == 0) return 1;
    if (strcmp(s, "∞") == 0 || strcmp(s, "—") == 0) return 1;        /* UTF-8 的 ∞ */
    if (n == 2 && (unsigned char)s[0] == 0xA1 && (unsigned char)s[1] == 0xDE) return 1; /* GBK 的 ∞ */
    if (n < sizeof(low)) {
        for (i = 0; i <= n; i++) low[i] = (char)tolower((unsigned char)s[i]);
        if (strcmp(low, "inf") == 0 || strcmp(low, "infinity") == 0) return 1;
        if (strcmp(low, "none") == 0 || strcmp(low, "null") == 0) return 1;
    }
    return 0;
}

/* n*n 的元素个数（用于申请 dist/next 数组） */
size_t graphMatrixSize(const Graph *g)
{
    if (g == NULL) return 0;
    return (size_t)g->n * (size_t)g->n;
}

/* ---------- 错误说明 ---------- */

const char *graphErrorMessage(int code)
{
    switch (code) {
    case GRAPH_OK:            return "成功";
    case GRAPH_ERR_OPEN:      return "文件打不开（检查路径是否正确）";
    case GRAPH_ERR_FORMAT:    return "数据格式不对（矩阵元素个数不够，或出现了非法数据）";
    case GRAPH_ERR_MEMORY:    return "内存分配失败";
    case GRAPH_ERR_SIZE:      return "顶点个数非法（必须是正整数，且不超过 10000）";
    case GRAPH_ERR_NEGCYCLE:  return "图中存在负权回路，最短路径无意义";
    default:                  return "未知错误";
    }
}

/* ---------- 释放图 ---------- */

void graphFree(Graph *g)
{
    int i;
    if (g == NULL) return;
    if (g->name != NULL) {
        for (i = 0; i < g->n; i++) free(g->name[i]);
        free(g->name);
    }
    free(g->w);
    g->name = NULL;
    g->w = NULL;
    g->n = 0;
    g->directed = 0;
}

/* 自动识别“无边”的哨兵值：
   如果一个数特别大（>=1000）、反复出现（出现次数 >= max(4,n)），
   并且比其它所有权值都大 10 倍以上，那它多半就是数据文件里
   “无边”的记法（例如 9999、32767），把它统一改成 GRAPH_INF。
   返回 1 表示改过。 */
static int detectNoEdgeSentinel(Graph *g)
{
    int n = g->n, i;
    size_t total = (size_t)n * (size_t)n;
    int maxV = 0, maxCnt = 0, otherMax = 0;
    size_t k;

    for (k = 0; k < total; k++) {
        int v = g->w[k];
        if (v <= 0 || v >= GRAPH_INF) continue;
        if (v > maxV) { otherMax = maxV; maxV = v; maxCnt = 1; }
        else if (v == maxV) maxCnt++;
        else if (v > otherMax) otherMax = v;
    }
    if (maxV >= 1000 && maxCnt >= (n > 4 ? n : 4) && maxV >= 10 * (otherMax > 0 ? otherMax : 1)) {
        for (k = 0; k < total; k++) {
            if (g->w[k] == maxV) g->w[k] = GRAPH_INF;
        }
        return 1;
    }
    (void)i;
    return 0;
}

/* ---------- 方向判断 ---------- */

/* 邻接矩阵对称（w[i][j] == w[j][i]）就是无向图，否则是有向图。
   对角线上（自己到自己）的值不参与判断。 */
int graphIsDirected(const Graph *g)
{
    int i, j, n = g->n;
    for (i = 0; i < n; i++) {
        for (j = i + 1; j < n; j++) {
            if (g->w[(size_t)i * n + j] != g->w[(size_t)j * n + i]) return 1;
        }
    }
    return 0;
}

/* ---------- 读取数据文件 ---------- */

/* 数据文件格式：
   第一行：顶点个数 n
   接下来（可选）：n 个景点名（每个名字是一个不含空白的数据项）
   接下来：n 行 n 列的邻接矩阵，元素之间用空格或换行分隔
   没有边用 0 / 负数 / ∞ / INF / 不小于 20000 的大数 表示（任选其一；
   我们组校园数据用 20000，老师文件用别的写法也能自动识别） */
int readGraphFromFile(const char *path, Graph *g)
{
    char *buf;
    char tok[TOKEN_MAX];
    Tokenizer tk;
    int n, i, j, v;
    int hasNames = 0;

    if (g == NULL || path == NULL) return GRAPH_ERR_FORMAT;
    g->n = 0; g->directed = 0; g->w = NULL; g->name = NULL;

    buf = readWholeFile(path);
    if (buf == NULL) return GRAPH_ERR_OPEN;

    tk.p = buf;
    tk.hasPending = 0;
    /* 有些记事本存的文件带 UTF-8 BOM（开头 3 个字节 EF BB BF），跳过它 */
    if ((unsigned char)tk.p[0] == 0xEF && (unsigned char)tk.p[1] == 0xBB && (unsigned char)tk.p[2] == 0xBF) tk.p += 3;

    /* 第 1 个数据项：顶点个数 */
    if (!nextToken(&tk, tok, sizeof(tok)) || !parseIntToken(tok, &n)) { free(buf); return GRAPH_ERR_FORMAT; }
    if (n <= 0 || n > GRAPH_MAX_N) { free(buf); return GRAPH_ERR_SIZE; }

    /* 第二个数据项：如果是“数字”或“∞”，说明没有景点名，直接开始读矩阵；
       否则它就是第一个景点名 */
    if (!nextToken(&tk, tok, sizeof(tok))) { free(buf); return GRAPH_ERR_FORMAT; }
    if (!parseIntToken(tok, &v) && !isInfToken(tok)) hasNames = 1;
    pushBack(&tk, tok);

    g->n = n;
    g->w = (int *)malloc(sizeof(int) * graphMatrixSize(g));
    g->name = (char **)calloc((size_t)n, sizeof(char *));
    if (g->w == NULL || g->name == NULL) { free(buf); graphFree(g); return GRAPH_ERR_MEMORY; }

    /* 景点名：没有名字就默认叫“1”“2”“3”… */
    for (i = 0; i < n; i++) {
        if (hasNames) {
            if (!nextToken(&tk, tok, sizeof(tok))) { free(buf); graphFree(g); return GRAPH_ERR_FORMAT; }
            g->name[i] = dupStr(tok);
        } else {
            char num[16];
            sprintf(num, "%d", i + 1);
            g->name[i] = dupStr(num);
        }
        if (g->name[i] == NULL) { free(buf); graphFree(g); return GRAPH_ERR_MEMORY; }
    }

    /* 邻接矩阵 */
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            int val;
            if (!nextToken(&tk, tok, sizeof(tok))) { free(buf); graphFree(g); return GRAPH_ERR_FORMAT; }

            if (isInfToken(tok)) {
                val = GRAPH_INF;
            } else if (parseIntToken(tok, &val)) {
                if (val <= 0 || val >= g_noEdgeValue) val = GRAPH_INF;   /* 0、负数、超大数都视为无边 */
            } else {
                free(buf); graphFree(g); return GRAPH_ERR_FORMAT;
            }
            if (i == j) val = 0;                                        /* 自己到自己距离为 0 */
            g->w[(size_t)i * n + j] = val;
        }
    }

    free(buf);
    detectNoEdgeSentinel(g);
    g->directed = graphIsDirected(g);
    return GRAPH_OK;
}

/* ---------- 查询 ---------- */

/* 找景点：text 是景点名，或者是 1 起的顶点编号；找不到返回 -1 */
int graphFindVertex(const Graph *g, const char *text)
{
    char buf[TOKEN_MAX];
    size_t i = 0, start = 0, end;
    int v, allDigits = 1;

    if (g == NULL || text == NULL) return -1;
    while (text[i] && i + 1 < sizeof(buf)) { buf[i] = text[i]; i++; }
    buf[i] = '\0';

    /* 去掉首尾空白 */
    while (buf[start] == ' ' || buf[start] == '\t') start++;
    end = strlen(buf);
    while (end > start && (buf[end - 1] == ' ' || buf[end - 1] == '\t')) end--;
    memmove(buf, buf + start, end - start);
    buf[end - start] = '\0';
    if (buf[0] == '\0') return -1;

    /* 全是数字 -> 当作编号 */
    for (i = 0; buf[i]; i++) {
        if (buf[i] < '0' || buf[i] > '9') { allDigits = 0; break; }
    }
    if (allDigits) {
        if (!parseIntToken(buf, &v)) return -1;
        if (v >= 1 && v <= g->n) return v - 1;
        return -1;
    }

    /* 否则按景点名查找 */
    for (i = 0; i < (size_t)g->n; i++) {
        if (g->name[i] != NULL && strcmp(g->name[i], buf) == 0) return (int)i;
    }
    return -1;
}

const char *graphName(const Graph *g, int v)
{
    if (g == NULL || v < 0 || v >= g->n || g->name == NULL || g->name[v] == NULL) return "";
    return g->name[v];
}

/* 把矩阵里所有边收集到 edges（调用者要保证 edges 至少有 n*n 个元素）。
   无向图每条边只收一次（i < j），有向图按 i -> j 收。返回边数。 */
int graphBuildEdgeList(const Graph *g, GraphEdge *edges)
{
    int i, j, n, m = 0;
    if (g == NULL || edges == NULL) return 0;
    n = g->n;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            if (i == j) continue;
            if (g->w[(size_t)i * n + j] >= GRAPH_INF) continue;
            if (!g->directed && j < i) continue;
            edges[m].u = i;
            edges[m].v = j;
            edges[m].w = g->w[(size_t)i * n + j];
            m++;
        }
    }
    return m;
}

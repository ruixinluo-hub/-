#define _CRT_SECURE_NO_WARNINGS
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <commdlg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <math.h>
#include "graph.h"
#include "algorithm_adapter.h"

/*
 * B 的 Win32 综合界面：
 *   打开/切换地图、绘制景点和道路、判断图的方向；
 *   BFS、DFS、Dijkstra、Floyd、Prim、Kruskal 各有独立按钮和独立结果；
 *   每个按钮只使用该算法需要的输入，结果区写明算法名和输入要求。
 */

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comdlg32.lib")
#endif

#define ID_OPEN      101
#define ID_CLEAR     102
#define ID_CMBS      103
#define ID_CMBT      104
#define ID_BFS       110
#define ID_DFS       111
#define ID_DIJKSTRA  112
#define ID_FLOYD     113
#define ID_PRIM      114
#define ID_KRUSKAL   115
#define ID_CAMPUS_U  120
#define ID_CAMPUS_D  121

#define PANEL_W      390
#define WIN_W        1240
#define WIN_H        860
#define RESULT_TOP   448
#define TEXT_CAP     4096
#define MAX_HL_EDGE  (ADAPTER_MAX_VERTICES - 1)

static Graph g;
static int   g_loaded = 0;
static int  *g_dist = NULL;
static int  *g_next = NULL;
static int  *g_path = NULL;
static int   g_pathLen = 0;
static int   g_pathLines = 0;
static int   g_s = -1, g_t = -1;
static int   g_hlFrom[MAX_HL_EDGE];
static int   g_hlTo[MAX_HL_EDGE];
static int   g_hlEdgeCount = 0;
static wchar_t g_msg[TEXT_CAP] = L"";
static COLORREF g_msgColor = RGB(60, 60, 60);
static wchar_t g_file[512] = L"";
static HWND g_hwnd = NULL;

/* 内置交大校园图：默认加载无向图，可切换到人工有向图。 */
#define CAMPUS_N 7
static const char *campus_names[CAMPUS_N] = {
    "交大南门", "思源楼", "学活食堂", "综合体育馆", "图书馆", "明湖", "逸夫教学楼"
};
static const int campus_undirected[CAMPUS_N][CAMPUS_N] = {
    {0,   554, GRAPH_INF, GRAPH_INF, GRAPH_INF, 723, GRAPH_INF},
    {554, 0,   265,       265,       GRAPH_INF, GRAPH_INF, 328},
    {GRAPH_INF, 265, 0,   662,       GRAPH_INF, GRAPH_INF, GRAPH_INF},
    {GRAPH_INF, 265, 662, 0,         509,       GRAPH_INF, 671},
    {GRAPH_INF, GRAPH_INF, GRAPH_INF, 509, 0,   98,  148},
    {723, GRAPH_INF, GRAPH_INF, GRAPH_INF, 98, 0,   224},
    {GRAPH_INF, 328, GRAPH_INF, 671, 148, 224, 0}
};
static const int campus_directed[CAMPUS_N][CAMPUS_N] = {
    {0,   554, GRAPH_INF, GRAPH_INF, GRAPH_INF, 723, GRAPH_INF},
    {GRAPH_INF, 0, 265, 265, GRAPH_INF, GRAPH_INF, GRAPH_INF},
    {GRAPH_INF, 265, 0, 662, GRAPH_INF, GRAPH_INF, GRAPH_INF},
    {GRAPH_INF, GRAPH_INF, GRAPH_INF, 0, 509, GRAPH_INF, 671},
    {GRAPH_INF, GRAPH_INF, GRAPH_INF, GRAPH_INF, 0, 98, 148},
    {723, GRAPH_INF, GRAPH_INF, GRAPH_INF, GRAPH_INF, 0, 224},
    {GRAPH_INF, 328, GRAPH_INF, GRAPH_INF, 148, GRAPH_INF, 0}
};

static void utf8ToWide(const char *s, wchar_t *out, int cap)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, out, cap);
    if (n <= 0 && cap > 0) out[0] = 0;
}

static void wideToUtf8(const wchar_t *s, char *out, int cap)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, s, -1, out, cap, NULL, NULL);
    if (n <= 0 && cap > 0) out[0] = 0;
}

static void appendW(wchar_t *dst, size_t cap, const wchar_t *text)
{
    size_t used = wcslen(dst);
    if (used + 1 < cap) wcsncat(dst, text, cap - used - 1);
}

static void clearHighlight(void)
{
    g_pathLen = 0;
    g_pathLines = 0;
    g_hlEdgeCount = 0;
    g_s = -1;
    g_t = -1;
}

static void setStatus(const wchar_t *text, COLORREF color)
{
    wcsncpy(g_msg, text, TEXT_CAP - 1);
    g_msg[TEXT_CAP - 1] = 0;
    g_msgColor = color;
    InvalidateRect(g_hwnd, NULL, TRUE);
}

static int pointOnPath(int v)
{
    int i;
    for (i = 0; i < g_pathLen; i++)
        if (g_path[i] == v) return 1;
    return 0;
}

static const wchar_t *baseName(const wchar_t *path)
{
    const wchar_t *p = path, *last = path;
    while (*p) {
        if (*p == L'\\' || *p == L'/') last = p + 1;
        ++p;
    }
    return last;
}

static void nodePos(int i, int n, RECT map, POINT *p)
{
    int cx = (map.left + map.right) / 2;
    int cy = (map.top + map.bottom) / 2;
    int rw = (map.right - map.left) / 2 - 70;
    int rh = (map.bottom - map.top) / 2 - 60;
    double ang;
    if (n <= 1) { p->x = cx; p->y = cy; return; }
    ang = 2.0 * 3.141592653589793 * i / n - 3.141592653589793 / 2.0;
    p->x = cx + (int)(rw * cos(ang));
    p->y = cy + (int)(rh * sin(ang));
}

/* 为一个新图准备 Floyd 的 dist、next 以及路径缓冲区；失败时不改动当前界面地图。 */
static int prepareFloydData(const Graph *map, int **outDist, int **outNext, int **outPath)
{
    int rc;
    *outDist = (int *)malloc(sizeof(int) * graphMatrixSize(map));
    *outNext = (int *)malloc(sizeof(int) * graphMatrixSize(map));
    *outPath = (int *)malloc(sizeof(int) * (size_t)map->n);
    if (*outDist == NULL || *outNext == NULL || *outPath == NULL) {
        free(*outDist); free(*outNext); free(*outPath);
        *outDist = *outNext = *outPath = NULL;
        return GRAPH_ERR_MEMORY;
    }
    rc = floydAllPairs(map, *outDist, *outNext);
    if (rc != GRAPH_OK) {
        free(*outDist); free(*outNext); free(*outPath);
        *outDist = *outNext = *outPath = NULL;
    }
    return rc;
}

/* 新图全部准备好后正式替换当前界面地图，并刷新下拉框和状态提示。 */
static void activateGraph(Graph *nextGraph, int *nextDist, int *nextNext, int *nextPath,
                          const wchar_t *displayName)
{
    int i;
    graphFree(&g);
    free(g_dist); free(g_next); free(g_path);
    g = *nextGraph;
    nextGraph->w = NULL;
    nextGraph->name = NULL;
    nextGraph->n = 0;
    g_dist = nextDist;
    g_next = nextNext;
    g_path = nextPath;
    g_loaded = 1;
    wcsncpy(g_file, displayName, 511);
    g_file[511] = 0;
    clearHighlight();

    SendMessageW(GetDlgItem(g_hwnd, ID_CMBS), CB_RESETCONTENT, 0, 0);
    SendMessageW(GetDlgItem(g_hwnd, ID_CMBT), CB_RESETCONTENT, 0, 0);
    for (i = 0; i < g.n; i++) {
        wchar_t wname[256], item[300];
        utf8ToWide(graphName(&g, i), wname, 256);
        wsprintfW(item, L"%d：%s", i + 1, wname);
        SendMessageW(GetDlgItem(g_hwnd, ID_CMBS), CB_ADDSTRING, 0, (LPARAM)item);
        SendMessageW(GetDlgItem(g_hwnd, ID_CMBT), CB_ADDSTRING, 0, (LPARAM)item);
    }
    SendMessageW(GetDlgItem(g_hwnd, ID_CMBS), CB_SETCURSEL, 0, 0);
    SendMessageW(GetDlgItem(g_hwnd, ID_CMBT), CB_SETCURSEL, (g.n > 1 ? 1 : 0), 0);

    {
        wchar_t line[900];
        wsprintfW(line,
                  L"当前地图：%d 个景点，这是%s图。\n"
                  L"BFS、DFS、Prim 使用起点；Dijkstra、Floyd 使用起点和终点；Kruskal 不需要选点。\n"
                  L"默认是交大校园无向图，可切换有向校园图或更换外部 txt。",
                  g.n, g.directed ? L"有向" : L"无向");
        setStatus(line, RGB(40, 110, 60));
    }
}

/* 构造内置交大校园图：directed=0 为无向图，directed=1 为人工有向图。 */
static int buildCampusGraph(int directed, Graph *ng)
{
    int i, j;
    memset(ng, 0, sizeof(*ng));
    ng->n = CAMPUS_N;
    ng->directed = directed;
    ng->w = (int *)malloc(sizeof(int) * CAMPUS_N * CAMPUS_N);
    ng->name = (char **)calloc(CAMPUS_N, sizeof(char *));
    if (ng->w == NULL || ng->name == NULL) {
        graphFree(ng);
        return 0;
    }
    for (i = 0; i < CAMPUS_N; ++i) {
        size_t len = strlen(campus_names[i]) + 1;
        ng->name[i] = (char *)malloc(len);
        if (ng->name[i] == NULL) {
            graphFree(ng);
            return 0;
        }
        memcpy(ng->name[i], campus_names[i], len);
        for (j = 0; j < CAMPUS_N; ++j) {
            ng->w[(size_t)i * CAMPUS_N + (size_t)j] =
                directed ? campus_directed[i][j] : campus_undirected[i][j];
        }
    }
    return 1;
}

/* 启动时默认调用 directed=0；点击“校园有向图”时调用 directed=1。 */
static void loadBuiltinMap(int directed)
{
    Graph ng;
    int *nd = NULL, *nn = NULL, *np = NULL;
    int rc;
    if (!buildCampusGraph(directed, &ng)) {
        setStatus(L"内存不足，无法创建内置校园地图。", RGB(200, 30, 30));
        return;
    }
    rc = prepareFloydData(&ng, &nd, &nn, &np);
    if (rc != GRAPH_OK) {
        wchar_t werr[300], line[700];
        graphFree(&ng);
        utf8ToWide(graphErrorMessage(rc), werr, 300);
        wsprintfW(line, L"内置校园图准备失败：%s", werr);
        setStatus(line, RGB(200, 30, 30));
        return;
    }
    activateGraph(&ng, nd, nn, np,
                  directed ? L"交大校园有向图（内置）" : L"交大校园无向图（内置）");
}

/* “更换地图...”读取外部 txt；只有读取和 Floyd 都成功才替换当前地图。 */
static void loadMap(const wchar_t *wpath)
{
    Graph ng;
    int *nd = NULL, *nn = NULL, *np = NULL;
    char path[1024];
    int rc;
    memset(&ng, 0, sizeof(ng));
    wideToUtf8(wpath, path, sizeof(path));
    rc = readGraphFromFile(path, &ng);
    if (rc != GRAPH_OK) {
        wchar_t werr[300], line[1000];
        utf8ToWide(graphErrorMessage(rc), werr, 300);
        wsprintfW(line, L"更换地图失败：%s（错误码 %d）\n保留当前地图不变。", werr, rc);
        setStatus(line, RGB(200, 30, 30));
        return;
    }
    rc = prepareFloydData(&ng, &nd, &nn, &np);
    if (rc != GRAPH_OK) {
        wchar_t werr[300], line[800];
        graphFree(&ng);
        utf8ToWide(graphErrorMessage(rc), werr, 300);
        wsprintfW(line, L"更换地图失败：%s\n保留当前地图不变。", werr);
        setStatus(line, RGB(200, 30, 30));
        return;
    }
    activateGraph(&ng, nd, nn, np, wpath);
}

static int requireLoaded(void)
{
    if (!g_loaded) {
        setStatus(L"地图尚未载入，请在右上方选择校园图或“更换地图...”。", RGB(200, 30, 30));
        return 0;
    }
    return 1;
}

static int selectedIndex(int id, int *value)
{
    int v = (int)SendMessageW(GetDlgItem(g_hwnd, id), CB_GETCURSEL, 0, 0);
    if (v < 0 || v >= g.n) return 0;
    *value = v;
    return 1;
}

static void formatVertexLabels(wchar_t *out, size_t cap, int algorithmKind)
{
    int s = -1, t = -1;
    (void)algorithmKind;
    selectedIndex(ID_CMBS, &s);
    selectedIndex(ID_CMBT, &t);
    if (s >= 0 && t >= 0) {
        wchar_t ws[256], wt[256];
        utf8ToWide(graphName(&g, s), ws, 256);
        utf8ToWide(graphName(&g, t), wt, 256);
        wsprintfW(out, L"%d（%s） -> %d（%s）", s + 1, ws, t + 1, wt);
    } else {
        wcsncpy(out, L"未选择", cap - 1);
        out[cap - 1] = 0;
    }
}

static void doTraversal(int useDfs)
{
    int start, count, i;
    int order[ADAPTER_MAX_VERTICES];
    wchar_t line[512];

    if (!requireLoaded()) return;
    if (!selectedIndex(ID_CMBS, &start)) {
        setStatus(L"请选择起点：BFS、DFS 都需要一个起点。", RGB(200, 30, 30));
        return;
    }

    clearHighlight();
    if (useDfs) {
        if (!adapter_dfs(&g, start + 1, order, &count)) {
            setStatus(L"DFS：图数据无效，或顶点数量超过算法支持的 100 个。", RGB(200, 30, 30));
            return;
        }
    } else {
        if (!adapter_bfs(&g, start + 1, order, &count)) {
            setStatus(L"BFS：图数据无效，或顶点数量超过算法支持的 100 个。", RGB(200, 30, 30));
            return;
        }
    }

    g_s = start;
    g_pathLen = count;
    for (i = 0; i < count; ++i) g_path[i] = order[i] - 1;
    g_pathLines = 0;

    g_msg[0] = 0;
    if (useDfs)
        appendW(g_msg, TEXT_CAP, L"DFS 深度优先遍历\n输入要求：选择起点\n");
    else
        appendW(g_msg, TEXT_CAP, L"BFS 广度优先遍历\n输入要求：选择起点\n");
    wsprintfW(line, L"起点：%d\n访问顺序：", start + 1);
    appendW(g_msg, TEXT_CAP, line);
    for (i = 0; i < count; ++i) {
        wchar_t num[32];
        wsprintfW(num, i == 0 ? L"%d" : L" -> %d", order[i]);
        appendW(g_msg, TEXT_CAP, num);
    }
    wsprintfW(line, L"\n共访问 %d 个顶点。", count);
    appendW(g_msg, TEXT_CAP, line);
    g_msgColor = RGB(20, 90, 40);
    InvalidateRect(g_hwnd, NULL, TRUE);
}

static void doDijkstra(void)
{
    int s, t, i;
    AdapterPathResult r;
    AdapterStatus st;
    wchar_t line[1024];
    wchar_t names[600];

    if (!requireLoaded()) return;
    if (!selectedIndex(ID_CMBS, &s) || !selectedIndex(ID_CMBT, &t)) {
        setStatus(L"Dijkstra 需要起点和终点，请分别在下拉框中选择。", RGB(200, 30, 30));
        return;
    }
    clearHighlight();
    st = adapter_dijkstra(&g, s + 1, t + 1, &r);
    formatVertexLabels(names, 600, 0);
    if (st == ADAPTER_DISCONNECTED) {
        wsprintfW(line, L"Dijkstra 最短路径\n输入要求：选择起点和终点\n%s\n两点之间不可达，没有最短路径。", names);
        setStatus(line, RGB(200, 30, 30));
        return;
    }
    if (st != ADAPTER_OK) {
        setStatus(L"Dijkstra 最短路径\n输入要求：选择起点和终点\n图数据无效，或顶点数量超过算法支持的 100 个。", RGB(200, 30, 30));
        return;
    }

    g_s = s;
    g_t = t;
    g_pathLen = r.count;
    g_pathLines = 1;
    for (i = 0; i < r.count; ++i) g_path[i] = r.path[i];

    g_msg[0] = 0;
    appendW(g_msg, TEXT_CAP, L"Dijkstra 最短路径\n输入要求：选择起点和终点\n");
    appendW(g_msg, TEXT_CAP, names);
    wsprintfW(line, L"\n最短距离：%d\n经过的顶点：", r.distance);
    appendW(g_msg, TEXT_CAP, line);
    for (i = 0; i < r.count; ++i) {
        wchar_t num[32];
        wsprintfW(num, i == 0 ? L"%d" : L" -> %d", r.path[i] + 1);
        appendW(g_msg, TEXT_CAP, num);
    }
    g_msgColor = RGB(20, 90, 40);
    InvalidateRect(g_hwnd, NULL, TRUE);
}

static void doFloyd(void)
{
    int s, t, len, i;
    wchar_t line[1024];
    wchar_t names[600];

    if (!requireLoaded()) return;
    if (!selectedIndex(ID_CMBS, &s) || !selectedIndex(ID_CMBT, &t)) {
        setStatus(L"Floyd 需要起点和终点，请分别在下拉框中选择。", RGB(200, 30, 30));
        return;
    }
    clearHighlight();
    g_s = s;
    g_t = t;
    formatVertexLabels(names, 600, 0);

    if (s == t) {
        g_path[0] = s;
        g_pathLen = 1;
        g_pathLines = 1;
        wsprintfW(line, L"Floyd 最短路径\n输入要求：选择起点和终点\n%s\n最短距离：0\n经过的顶点：%d", names, s + 1);
        setStatus(line, RGB(20, 90, 40));
        return;
    }
    if (g_dist[(size_t)s * g.n + t] >= GRAPH_INF) {
        wsprintfW(line, L"Floyd 最短路径\n输入要求：选择起点和终点\n%s\n两点之间不可达（没有路）。", names);
        setStatus(line, RGB(200, 30, 30));
        return;
    }

    len = floydPath(g_next, g.n, s, t, g_path);
    g_pathLen = len;
    g_pathLines = 1;
    g_msg[0] = 0;
    appendW(g_msg, TEXT_CAP, L"Floyd 最短路径\n输入要求：选择起点和终点\n");
    appendW(g_msg, TEXT_CAP, names);
    wsprintfW(line, L"\n最短距离：%d\n经过的顶点：", g_dist[(size_t)s * g.n + t]);
    appendW(g_msg, TEXT_CAP, line);
    for (i = 0; i < len; ++i) {
        wchar_t num[32];
        wsprintfW(num, i == 0 ? L"%d" : L" -> %d", g_path[i] + 1);
        appendW(g_msg, TEXT_CAP, num);
    }
    g_msgColor = RGB(20, 90, 40);
    InvalidateRect(g_hwnd, NULL, TRUE);
}

static void showMstResult(const wchar_t *name, int needsStart, int startIndex,
                          AdapterStatus st, const AdapterMstResult *r)
{
    int i;
    wchar_t line[1200];
    wchar_t wmsg[500];

    g_msg[0] = 0;
    if (needsStart)
        wsprintfW(line, L"%s 最小生成树\n输入要求：选择起点；有向图不生成最小生成树\n", name);
    else
        wsprintfW(line, L"%s 最小生成树\n输入要求：不需要选择起点或终点；有向图不生成最小生成树\n", name);
    appendW(g_msg, TEXT_CAP, line);

    if (st != ADAPTER_OK) {
        utf8ToWide(adapter_mst_message(st), wmsg, 500);
        appendW(g_msg, TEXT_CAP, wmsg);
        g_msgColor = RGB(200, 30, 30);
        InvalidateRect(g_hwnd, NULL, TRUE);
        return;
    }

    g_s = -1;
    g_t = -1;
    g_pathLen = 0;
    g_pathLines = 0;
    g_hlEdgeCount = r->count;
    for (i = 0; i < r->count; ++i) {
        g_hlFrom[i] = r->from[i];
        g_hlTo[i] = r->to[i];
    }
    if (needsStart) {
        wsprintfW(line, L"起点：%d\n", startIndex + 1);
        appendW(g_msg, TEXT_CAP, line);
    }
    wsprintfW(line, L"选边顺序（共 %d 条）：\n", r->count);
    appendW(g_msg, TEXT_CAP, line);
    for (i = 0; i < r->count; ++i) {
        wsprintfW(line, L"第 %d 步：(%d,%d)，权值 %d\n",
                  i + 1, r->from[i] + 1, r->to[i] + 1, r->weight[i]);
        appendW(g_msg, TEXT_CAP, line);
    }
    wsprintfW(line, L"总代价：%I64d", r->total);
    appendW(g_msg, TEXT_CAP, line);
    g_msgColor = RGB(20, 90, 40);
    InvalidateRect(g_hwnd, NULL, TRUE);
}

static void doPrim(void)
{
    int start;
    AdapterMstResult r;
    AdapterStatus st;

    if (!requireLoaded()) return;
    if (!selectedIndex(ID_CMBS, &start)) {
        setStatus(L"Prim 需要起点，请在下拉框中选择起点。", RGB(200, 30, 30));
        return;
    }
    clearHighlight();
    st = adapter_prim(&g, start + 1, &r);
    showMstResult(L"Prim", 1, start, st, &r);
}

static void doKruskal(void)
{
    AdapterMstResult r;
    AdapterStatus st;

    if (!requireLoaded()) return;
    clearHighlight();
    st = adapter_kruskal(&g, &r);
    showMstResult(L"Kruskal", 0, -1, st, &r);
}

/* 画地图、道路、节点及右侧结果。 */
static void paintAll(HDC hdc, const RECT *rcIn)
{
    RECT rc = *rcIn;
    RECT map;
    HBRUSH back;
    HPEN penGray, penRed, penEdge, penTree, oldPen;
    HBRUSH brBlue, brGreen, brRed, brOrange, oldBr;
    HFONT hFont, oldFont;
    POINT *pts = NULL;
    int i, j, n = 0;

    back = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(hdc, &rc, back);
    DeleteObject(back);

    map.left = 10;
    map.top = 44;
    map.right = rc.right - PANEL_W - 10;
    map.bottom = rc.bottom - 34;

    SetBkMode(hdc, TRANSPARENT);
    hFont = CreateFontW(-20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                        DEFAULT_PITCH, L"微软雅黑");
    oldFont = (HFONT)SelectObject(hdc, hFont);
    SetTextColor(hdc, RGB(30, 40, 60));
    TextOutW(hdc, 14, 12, L"校园景点与道路", 7);
    SelectObject(hdc, oldFont);
    DeleteObject(hFont);

    hFont = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                        DEFAULT_PITCH, L"微软雅黑");
    SelectObject(hdc, hFont);

    if (g_loaded) {
        n = g.n;
        pts = (POINT *)malloc(sizeof(POINT) * (size_t)n);
    }

    if (pts != NULL) {
        for (i = 0; i < n; i++) nodePos(i, n, map, &pts[i]);

        /* 普通道路。 */
        penEdge = CreatePen(PS_SOLID, 2, RGB(150, 160, 172));
        oldPen = (HPEN)SelectObject(hdc, penEdge);
        for (i = 0; i < n; i++) {
            for (j = 0; j < n; j++) {
                int xm, ym;
                wchar_t wt[16];
                if (i == j) continue;
                if (g.w[(size_t)i * n + j] >= GRAPH_INF) continue;
                if (!g.directed && j < i) continue;
                MoveToEx(hdc, pts[i].x, pts[i].y, NULL);
                LineTo(hdc, pts[j].x, pts[j].y);
                if (g.directed) {
                    int dx = pts[j].x - pts[i].x, dy = pts[j].y - pts[i].y;
                    double len = sqrt((double)dx * dx + (double)dy * dy);
                    if (len > 1) {
                        int tx = pts[i].x + (int)(dx * (len - 20) / len);
                        int ty = pts[i].y + (int)(dy * (len - 20) / len);
                        int ax = (int)(dx / len * 8), ay = (int)(dy / len * 8);
                        MoveToEx(hdc, tx, ty, NULL);
                        LineTo(hdc, tx - ax + ay, ty - ay - ax);
                        MoveToEx(hdc, tx, ty, NULL);
                        LineTo(hdc, tx - ax - ay, ty - ay + ax);
                    }
                }
                wsprintfW(wt, L"%d", g.w[(size_t)i * n + j]);
                xm = (pts[i].x + pts[j].x) / 2;
                ym = (pts[i].y + pts[j].y) / 2;
                SetTextColor(hdc, RGB(110, 118, 130));
                TextOutW(hdc, xm + 3, ym - 18, wt, (int)wcslen(wt));
            }
        }
        SelectObject(hdc, oldPen);
        DeleteObject(penEdge);

        /* 最小生成树选中的边，用橙色粗线表示。 */
        if (g_hlEdgeCount > 0) {
            penTree = CreatePen(PS_SOLID, 4, RGB(230, 140, 40));
            oldPen = (HPEN)SelectObject(hdc, penTree);
            for (i = 0; i < g_hlEdgeCount; ++i) {
                int a = g_hlFrom[i], b = g_hlTo[i];
                if (a >= 0 && a < n && b >= 0 && b < n) {
                    MoveToEx(hdc, pts[a].x, pts[a].y, NULL);
                    LineTo(hdc, pts[b].x, pts[b].y);
                }
            }
            SelectObject(hdc, oldPen);
            DeleteObject(penTree);
        }

        /* Dijkstra、Floyd 的路径用红色粗线表示。 */
        if (g_pathLines && g_pathLen > 1) {
            penRed = CreatePen(PS_SOLID, 4, RGB(210, 50, 50));
            oldPen = (HPEN)SelectObject(hdc, penRed);
            for (i = 0; i + 1 < g_pathLen; i++) {
                MoveToEx(hdc, pts[g_path[i]].x, pts[g_path[i]].y, NULL);
                LineTo(hdc, pts[g_path[i + 1]].x, pts[g_path[i + 1]].y);
            }
            SelectObject(hdc, oldPen);
            DeleteObject(penRed);
        }

        /* 景点结点：绿=起点，红=终点，橙=遍历点或路径点，蓝=普通点。 */
        brBlue = CreateSolidBrush(RGB(62, 100, 180));
        brGreen = CreateSolidBrush(RGB(40, 150, 90));
        brRed = CreateSolidBrush(RGB(205, 60, 60));
        brOrange = CreateSolidBrush(RGB(230, 140, 40));
        penGray = CreatePen(PS_SOLID, 2, RGB(40, 50, 70));
        oldPen = (HPEN)SelectObject(hdc, penGray);
        for (i = 0; i < n; i++) {
            HBRUSH b = brBlue;
            RECT tr;
            wchar_t num[16], wname[256];
            if (i == g_s) b = brGreen;
            else if (i == g_t) b = brRed;
            else if (pointOnPath(i)) b = brOrange;
            oldBr = (HBRUSH)SelectObject(hdc, b);
            Ellipse(hdc, pts[i].x - 17, pts[i].y - 17, pts[i].x + 17, pts[i].y + 17);
            SelectObject(hdc, oldBr);
            SetTextColor(hdc, RGB(255, 255, 255));
            wsprintfW(num, L"%d", i + 1);
            tr.left = pts[i].x - 17; tr.right = pts[i].x + 17;
            tr.top = pts[i].y - 9; tr.bottom = pts[i].y + 9;
            DrawTextW(hdc, num, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            utf8ToWide(graphName(&g, i), wname, 256);
            SetTextColor(hdc, RGB(30, 40, 60));
            tr.left = pts[i].x - 70; tr.right = pts[i].x + 70;
            tr.top = pts[i].y + 19; tr.bottom = pts[i].y + 38;
            DrawTextW(hdc, wname, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }
        SelectObject(hdc, oldPen);
        DeleteObject(penGray); DeleteObject(brBlue); DeleteObject(brGreen);
        DeleteObject(brRed); DeleteObject(brOrange);

        SetTextColor(hdc, RGB(110, 118, 130));
        {
            const wchar_t *lg = L"绿=起点  红=终点  橙点=遍历/路径点  橙色粗线=生成树  红色粗线=最短路径";
            TextOutW(hdc, 14, rc.bottom - 30, lg, (int)wcslen(lg));
        }
    } else {
        const wchar_t *hint = L"还没有载入地图：点右侧“打开地图文件...”选择数据文件（.txt）";
        SetTextColor(hdc, RGB(140, 146, 156));
        TextOutW(hdc, 40, 60, hint, (int)wcslen(hint));
    }

    /* 右侧地图信息与算法结果。 */
    {
        RECT pr;
        pr.left = rc.right - PANEL_W + 10;
        pr.right = rc.right - 10;
        pr.top = RESULT_TOP;
        pr.bottom = rc.bottom - 10;
        SetTextColor(hdc, RGB(70, 80, 95));
        if (g_loaded) {
            wchar_t line[800];
            wsprintfW(line, L"地图：%s", baseName(g_file));
            DrawTextW(hdc, line, -1, &pr, DT_SINGLELINE | DT_END_ELLIPSIS);
            pr.top += 38;
            wsprintfW(line, L"顶点：%d 个    方向：%s", g.n, g.directed ? L"有向图" : L"无向图");
            DrawTextW(hdc, line, -1, &pr, DT_SINGLELINE);
            pr.top += 26;
        }
        SetTextColor(hdc, RGB(30, 40, 60));
        TextOutW(hdc, pr.left, pr.top, L"结果：", 3);
        pr.top += 26;
        SetTextColor(hdc, g_msgColor);
        DrawTextW(hdc, g_msg, -1, &pr, DT_WORDBREAK | DT_EDITCONTROL);
    }

    SelectObject(hdc, oldFont);
    if (hFont != NULL) DeleteObject(hFont);
    free(pts);
}

static void createButton(HWND hwnd, int id, const wchar_t *text, int x, int y, int w, int h)
{
    CreateWindowW(L"BUTTON", text, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                  x, y, w, h, hwnd, (HMENU)(INT_PTR)id, NULL, NULL);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE: {
        HFONT hf = CreateFontW(-17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                               OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                               DEFAULT_PITCH, L"微软雅黑");
        int x = WIN_W - PANEL_W + 10;
        int bw = PANEL_W - 20;
        int sw = (bw - 10) / 3;
        createButton(hwnd, ID_CAMPUS_U, L"校园无向图", x, 12, sw, 32);
        createButton(hwnd, ID_CAMPUS_D, L"校园有向图", x + sw + 5, 12, sw, 32);
        createButton(hwnd, ID_OPEN, L"更换地图...", x + 2 * (sw + 5), 12, bw - 2 * (sw + 5), 32);
        CreateWindowW(L"STATIC", L"起点：", WS_CHILD | WS_VISIBLE,
                      x, 58, 60, 22, hwnd, NULL, NULL, NULL);
        CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST,
                      x + 64, 54, bw - 64, 240, hwnd, (HMENU)ID_CMBS, NULL, NULL);
        CreateWindowW(L"STATIC", L"终点：", WS_CHILD | WS_VISIBLE,
                      x, 94, 60, 22, hwnd, NULL, NULL, NULL);
        CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST,
                      x + 64, 90, bw - 64, 240, hwnd, (HMENU)ID_CMBT, NULL, NULL);
        CreateWindowW(L"STATIC", L"起点用于：BFS、DFS、Dijkstra、Floyd、Prim；终点用于：Dijkstra、Floyd。",
                      WS_CHILD | WS_VISIBLE, x, 123, bw, 20, hwnd, NULL, NULL, NULL);
        CreateWindowW(L"STATIC", L"Kruskal 不需要选择起点或终点。",
                      WS_CHILD | WS_VISIBLE, x, 145, bw, 20, hwnd, NULL, NULL, NULL);

        createButton(hwnd, ID_BFS, L"BFS 遍历（需要选择起点）", x, 174, bw, 32);
        createButton(hwnd, ID_DFS, L"DFS 遍历（需要选择起点）", x, 212, bw, 32);
        createButton(hwnd, ID_DIJKSTRA, L"Dijkstra 最短路径（需要起点和终点）", x, 250, bw, 32);
        createButton(hwnd, ID_FLOYD, L"Floyd 最短路径（需要起点和终点）", x, 288, bw, 32);
        createButton(hwnd, ID_PRIM, L"Prim 最小生成树（需要起点）", x, 326, bw, 32);
        createButton(hwnd, ID_KRUSKAL, L"Kruskal 最小生成树（不需要选点）", x, 364, bw, 32);
        createButton(hwnd, ID_CLEAR, L"清除结果", x, 406, 130, 30);

        {
            HWND c = GetWindow(hwnd, GW_CHILD);
            while (c != NULL) {
                SendMessageW(c, WM_SETFONT, (WPARAM)hf, TRUE);
                c = GetWindow(c, GW_HWNDNEXT);
            }
        }
        return 0;
    }
    case WM_COMMAND: {
        int id = LOWORD(wp);
        if (id == ID_CAMPUS_U) {
            loadBuiltinMap(0);
        } else if (id == ID_CAMPUS_D) {
            loadBuiltinMap(1);
        } else if (id == ID_OPEN) {
            OPENFILENAMEW ofn;
            wchar_t fbuf[512];
            memset(&ofn, 0, sizeof(ofn));
            memset(fbuf, 0, sizeof(fbuf));
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFilter = L"数据文件 (*.txt)\0*.txt\0所有文件 (*.*)\0*.*\0";
            ofn.lpstrFile = fbuf;
            ofn.nMaxFile = 512;
            ofn.lpstrTitle = L"选择地图数据文件";
            ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
            if (GetOpenFileNameW(&ofn)) loadMap(fbuf);
        } else if (id == ID_BFS) {
            doTraversal(0);
        } else if (id == ID_DFS) {
            doTraversal(1);
        } else if (id == ID_DIJKSTRA) {
            doDijkstra();
        } else if (id == ID_FLOYD) {
            doFloyd();
        } else if (id == ID_PRIM) {
            doPrim();
        } else if (id == ID_KRUSKAL) {
            doKruskal();
        } else if (id == ID_CLEAR) {
            clearHighlight();
            g_msg[0] = 0;
            g_msgColor = RGB(60, 60, 60);
            InvalidateRect(hwnd, NULL, TRUE);
        } else if (id == ID_CMBS || id == ID_CMBT) {
            if (HIWORD(wp) == CBN_SELCHANGE) {
                clearHighlight();
                g_msg[0] = 0;
                g_msgColor = RGB(60, 60, 60);
                InvalidateRect(hwnd, NULL, TRUE);
            }
        }
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        paintAll(hdc, &rc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        graphFree(&g);
        free(g_dist); free(g_next); free(g_path);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

#ifdef _MSC_VER
int WINAPI wWinMain(_In_ HINSTANCE hInst, _In_opt_ HINSTANCE hPrev, _In_ LPWSTR cmdLine, _In_ int nShow)
#else
int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, PWSTR cmdLine, int nShow)
#endif
{
    WNDCLASSW wc;
    RECT wr;
    MSG m;
    HWND hwnd;

    (void)hPrev; (void)cmdLine; (void)nShow;
    memset(&wc, 0, sizeof(wc));
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"CampusGraphUI";
    RegisterClassW(&wc);

    wr.left = 0; wr.top = 0; wr.right = WIN_W; wr.bottom = WIN_H;
    AdjustWindowRect(&wr, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
    hwnd = CreateWindowW(L"CampusGraphUI", L"校园导航 —— BFS / DFS / Dijkstra / Floyd / Prim / Kruskal",
                         WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                         CW_USEDEFAULT, CW_USEDEFAULT,
                         wr.right - wr.left, wr.bottom - wr.top,
                         NULL, NULL, hInst, NULL);
    if (hwnd == NULL) return 0;
    g_hwnd = hwnd;
    loadBuiltinMap(0);
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    while (GetMessageW(&m, NULL, 0, 0)) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return 0;
}

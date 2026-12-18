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

/* ============================================================
 * 任务 B 的界面（Win32 原生窗口，C 语言）：
 *   一个窗口里完成：打开/换地图、看地图、选起点终点、看结果、错误提示
 * 需要和 graph.c、floyd.c 一起编译，项目子系统选“窗口 (/SUBSYSTEM:WINDOWS)”。
 * 其他成员（BFS/DFS、Dijkstra、Prim、Kruskal）可以在本文件里接着加按钮。
 * ============================================================ */

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comdlg32.lib")
#endif

#define ID_OPEN  101
#define ID_CALC  102
#define ID_CMBS  103
#define ID_CMBT  104
#define ID_CLEAR 105

#define PANEL_W  300
#define WIN_W    1080
#define WIN_H    660

static Graph g;
static int   g_loaded = 0;
static int  *g_dist = NULL;
static int  *g_next = NULL;
static int  *g_path = NULL;
static int   g_pathLen = 0;
static int   g_s = -1, g_t = -1;
static wchar_t g_msg[1024] = L"";
static COLORREF g_msgColor = RGB(60, 60, 60);
static wchar_t g_file[512] = L"";
static HWND g_hwnd = NULL;

/* 小工具：UTF-8 与宽字符互转（文件名、景点名都是 UTF-8 存的） */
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

static int pointOnPath(int v)
{
    int i;
    for (i = 0; i < g_pathLen; i++)
        if (g_path[i] == v) return 1;
    return 0;
}

/* 计算第 i 个景点在画布上的坐标：沿椭圆均匀排一圈 */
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

/* 载入一个地图文件 */
static void loadMap(const wchar_t *wpath)
{
    char path[1024];
    int rc, i;

    wideToUtf8(wpath, path, sizeof(path));

    /* 先把旧图清掉 */
    graphFree(&g);
    free(g_dist); free(g_next); free(g_path);
    g_dist = g_next = g_path = NULL;
    g_pathLen = 0;
    g_s = g_t = -1;
    g_loaded = 0;

    rc = readGraphFromFile(path, &g);
    if (rc != GRAPH_OK) {
        wchar_t werr[300];
        utf8ToWide(graphErrorMessage(rc), werr, 300);
        wsprintfW(g_msg, L"读取失败：%s（错误码 %d）\n请检查文件格式：第一行是景点个数，后面是 n×n 个矩阵元素。", werr, rc);
        g_msgColor = RGB(200, 30, 30);
        InvalidateRect(g_hwnd, NULL, TRUE);
        return;
    }

    g_dist = (int *)malloc(sizeof(int) * graphMatrixSize(&g));
    g_next = (int *)malloc(sizeof(int) * graphMatrixSize(&g));
    g_path = (int *)malloc(sizeof(int) * (size_t)g.n);
    if (g_dist == NULL || g_next == NULL || g_path == NULL) {
        wsprintfW(g_msg, L"内存不足，地图载入失败。");
        g_msgColor = RGB(200, 30, 30);
        InvalidateRect(g_hwnd, NULL, TRUE);
        return;
    }

    rc = floydAllPairs(&g, g_dist, g_next);
    if (rc != GRAPH_OK) {
        wchar_t werr[300];
        utf8ToWide(graphErrorMessage(rc), werr, 300);
        wsprintfW(g_msg, L"Floyd 计算失败：%s", werr);
        g_msgColor = RGB(200, 30, 30);
        InvalidateRect(g_hwnd, NULL, TRUE);
        return;
    }

    g_loaded = 1;
    wcsncpy(g_file, wpath, 511); g_file[511] = 0;

    /* 填起点、终点下拉框 */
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
    g_s = 0;
    g_t = (g.n > 1 ? 1 : 0);

    wsprintfW(g_msg, L"地图已载入（%d 个景点，%s）。\n请选好起点、终点，再点“计算最短路径”。",
              g.n, g.directed ? L"有向图" : L"无向图");
    g_msgColor = RGB(40, 110, 60);
    InvalidateRect(g_hwnd, NULL, TRUE);
}

/* 点“计算最短路径”按钮 */
static void doCalc(void)
{
    int s, t, len, i;
    wchar_t wnameS[256], wnameT[256];

    if (!g_loaded) {
        wsprintfW(g_msg, L"请先点“打开地图文件...”载入数据文件。");
        g_msgColor = RGB(200, 30, 30);
        InvalidateRect(g_hwnd, NULL, TRUE);
        return;
    }

    s = (int)SendMessageW(GetDlgItem(g_hwnd, ID_CMBS), CB_GETCURSEL, 0, 0);
    t = (int)SendMessageW(GetDlgItem(g_hwnd, ID_CMBT), CB_GETCURSEL, 0, 0);
    if (s < 0 || t < 0 || s >= g.n || t >= g.n) {
        wsprintfW(g_msg, L"起点或终点没有选择，请先在下拉框里选择。");
        g_msgColor = RGB(200, 30, 30);
        InvalidateRect(g_hwnd, NULL, TRUE);
        return;
    }
    g_s = s; g_t = t;
    g_pathLen = 0;

    utf8ToWide(graphName(&g, s), wnameS, 256);
    utf8ToWide(graphName(&g, t), wnameT, 256);

    if (s == t) {
        wsprintfW(g_msg, L"%d（%s） 和 %d（%s） 是同一个景点\n最短距离：0", s + 1, wnameS, t + 1, wnameT);
        g_msgColor = RGB(60, 60, 60);
        InvalidateRect(g_hwnd, NULL, TRUE);
        return;
    }
    if (g_dist[(size_t)s * g.n + t] >= GRAPH_INF) {
        wsprintfW(g_msg, L"%d（%s） 到 %d（%s） 之间不可达（没有路）。", s + 1, wnameS, t + 1, wnameT);
        g_msgColor = RGB(200, 30, 30);
        InvalidateRect(g_hwnd, NULL, TRUE);
        return;
    }

    len = floydPath(g_next, g.n, s, t, g_path);
    g_pathLen = len;

    wsprintfW(g_msg, L"%d（%s） → %d（%s）\n最短距离：%d\n最短路径：",
              s + 1, wnameS, t + 1, wnameT, g_dist[(size_t)s * g.n + t]);
    for (i = 0; i < len; i++) {
        wchar_t num[16];
        wsprintfW(num, L"%d", g_path[i] + 1);
        wcscat(g_msg, num);
        if (i + 1 < len) wcscat(g_msg, L" → ");
    }
    g_msgColor = RGB(20, 90, 40);
    InvalidateRect(g_hwnd, NULL, TRUE);
}

/* 画地图 + 右侧信息 */
static void paintAll(HDC hdc, const RECT *rcIn)
{
    RECT rc = *rcIn;
    RECT map;
    HBRUSH back;
    HPEN penGray, penRed, penEdge, oldPen;
    HBRUSH brBlue, brGreen, brRed, brOrange, oldBr;
    HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT), oldFont;
    POINT *pts = NULL;
    int i, j, n = 0;

    back = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(hdc, &rc, back);
    DeleteObject(back);

    /* 地图区域：左边 0..(right-PANEL_W)，上面留 40 给标题，底部留 30 给图例 */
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
    TextOutW(hdc, 14, 12, L"景点地图", 4);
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

    /* 1. 先画普通边（灰） */
    if (pts != NULL) {
        penEdge = CreatePen(PS_SOLID, 2, RGB(150, 160, 172));
        oldPen = (HPEN)SelectObject(hdc, penEdge);
        for (i = 0; i < n; i++) {
            nodePos(i, n, map, &pts[i]);
        }
        for (i = 0; i < n; i++) {
            for (j = 0; j < n; j++) {
                int xm, ym;
                wchar_t wt[16];
                if (i == j) continue;
                if (g.w[(size_t)i * n + j] >= GRAPH_INF) continue;
                if (!g.directed && j < i) continue;      /* 无向图只画一次 */
                MoveToEx(hdc, pts[i].x, pts[i].y, NULL);
                LineTo(hdc, pts[j].x, pts[j].y);
                if (g.directed) {                         /* 有向图：画箭头 */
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

        /* 2. 路径（红粗线） */
        if (g_pathLen > 1) {
            penRed = CreatePen(PS_SOLID, 4, RGB(210, 50, 50));
            oldPen = (HPEN)SelectObject(hdc, penRed);
            for (i = 0; i + 1 < g_pathLen; i++) {
                MoveToEx(hdc, pts[g_path[i]].x, pts[g_path[i]].y, NULL);
                LineTo(hdc, pts[g_path[i + 1]].x, pts[g_path[i + 1]].y);
            }
            SelectObject(hdc, oldPen);
            DeleteObject(penRed);
        }

        /* 3. 景点结点 */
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

        /* 图例 */
        SetTextColor(hdc, RGB(110, 118, 130));
        {
            const wchar_t *lg = L"绿=起点  红=终点  橙=路径上的点  蓝=其他景点   边上的数字=距离；有向图边上带箭头";
            TextOutW(hdc, 14, rc.bottom - 30, lg, (int)wcslen(lg));
        }
    } else {
        {
            const wchar_t *hint = L"还没有载入地图：点右侧“打开地图文件...”选择数据文件（.txt）";
            SetTextColor(hdc, RGB(140, 146, 156));
            TextOutW(hdc, 40, 60, hint, (int)wcslen(hint));
        }
    }

    /* 4. 右侧面板文字 */
    {
        RECT pr;
        pr.left = rc.right - PANEL_W + 10;
        pr.right = rc.right - 10;
        pr.top = 232;
        pr.bottom = rc.bottom - 10;

        SetTextColor(hdc, RGB(70, 80, 95));
        if (g_loaded) {
            wchar_t line[600];
            wsprintfW(line, L"地图文件：%s", g_file);
            DrawTextW(hdc, line, -1, &pr, DT_WORDBREAK | DT_EDITCONTROL);
            pr.top += 44;
            wsprintfW(line, L"顶点个数：%d 个", g.n);
            DrawTextW(hdc, line, -1, &pr, DT_SINGLELINE);
            pr.top += 26;
            wsprintfW(line, L"方向判断：%s（邻接矩阵%s）",
                      g.directed ? L"有向图" : L"无向图",
                      g.directed ? L"不对称" : L"对称");
            DrawTextW(hdc, line, -1, &pr, DT_SINGLELINE);
            pr.top += 30;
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

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE: {
        HFONT hf = CreateFontW(-17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                               OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                               DEFAULT_PITCH, L"微软雅黑");
        int x = WIN_W - PANEL_W + 10;
        CreateWindowW(L"BUTTON", L"打开地图文件...", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                      x, 14, PANEL_W - 20, 32, hwnd, (HMENU)ID_OPEN, NULL, NULL);
        CreateWindowW(L"STATIC", L"起点：", WS_CHILD | WS_VISIBLE,
                      x, 60, 60, 22, hwnd, NULL, NULL, NULL);
        CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST,
                      x + 62, 56, PANEL_W - 82, 220, hwnd, (HMENU)ID_CMBS, NULL, NULL);
        CreateWindowW(L"STATIC", L"终点：", WS_CHILD | WS_VISIBLE,
                      x, 96, 60, 22, hwnd, NULL, NULL, NULL);
        CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST,
                      x + 62, 92, PANEL_W - 82, 220, hwnd, (HMENU)ID_CMBT, NULL, NULL);
        CreateWindowW(L"BUTTON", L"计算最短路径（Floyd）", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                      x, 132, PANEL_W - 20, 34, hwnd, (HMENU)ID_CALC, NULL, NULL);
        CreateWindowW(L"BUTTON", L"清除结果", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                      x, 176, 120, 28, hwnd, (HMENU)ID_CLEAR, NULL, NULL);

        {   /* 给创建的控件统一换字体 */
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
        if (id == ID_OPEN) {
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
        } else if (id == ID_CALC) {
            doCalc();
        } else if (id == ID_CLEAR) {
            g_pathLen = 0;
            g_msg[0] = 0;
            g_msgColor = RGB(60, 60, 60);
            InvalidateRect(hwnd, NULL, TRUE);
        } else if (id == ID_CMBS || id == ID_CMBT) {
            if (HIWORD(wp) == CBN_SELCHANGE) {
                g_pathLen = 0;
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

    (void)hPrev; (void)cmdLine;
    (void)nShow;

    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInst;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = L"CampusGraphUI";
    RegisterClassW(&wc);

    wr.left = 0; wr.top = 0; wr.right = WIN_W; wr.bottom = WIN_H;
    AdjustWindowRect(&wr, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);

    hwnd = CreateWindowW(L"CampusGraphUI", L"校园导航 —— 最短路径演示（任务 B 界面 + 任务 A 的 Floyd）",
                         WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                         CW_USEDEFAULT, CW_USEDEFAULT,
                         wr.right - wr.left, wr.bottom - wr.top,
                         NULL, NULL, hInst, NULL);
    if (hwnd == NULL) return 0;
    g_hwnd = hwnd;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    while (GetMessage(&m, NULL, 0, 0)) {
        TranslateMessage(&m);
        DispatchMessage(&m);
    }
    return 0;
}

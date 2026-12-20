# 任务 A：图结构 · 文件读取 · 方向判断 · Floyd

> 分组项目（校园/景区导航）6 人分工中 **A 的部分**
> 对应分工表：`图结构、文件读取、方向判断、Floyd` → `能读取任意规模矩阵；Floyd 计算任意两点最短距离`

---

## 1. 本部分做了什么

| 分工表里的要求 | 本目录的实现 |
| --- | --- |
| 图结构 | `Graph` 结构体：顶点个数 n + 邻接矩阵 `w`（n×n，动态申请）+ 景点名数组 `name` |
| 文件读取（任意规模矩阵） | `readGraphFromFile()`：顶点数从文件里读，矩阵用 `malloc` 动态分配，**没有写死 MAX**；n 可到 10000 |
| 方向判断 | `graphIsDirected()`：邻接矩阵对称 → 无向图，不对称 → 有向图 |
| Floyd 任意两点最短距离 | `floydAllPairs()`：一次算出全部点对最短距离 `dist[][]`，同时给出后继矩阵 `next[][]`，可用 `floydPath()` 还原路径 |

另外顺手给组里准备了两个小工具：`graphFindVertex()`（景点名或编号 → 顶点下标）、`graphBuildEdgeList()`（把矩阵里的边收集成边表，给 Kruskal 用）。

## 2. 文件清单

```
src/graph.h        头文件：结构体、函数声明、错误码、常量
src/graph.c        读文件、方向判断、查询、释放
src/floyd.c        Floyd 算法 + 路径还原
src/main_a.c       控制台演示程序（任务 A 单独跑起来看结果用，含 main）
src/algorithm_adapter.c/.h  把 Graph 转成 Mat_Graph，连接 BFS/DFS/Dijkstra/Prim/Kruskal
src/ui_b.c         六种算法综合窗口（Win32，含 wWinMain）：地图、输入区、独立按钮与结果
data/*.txt         6 个测试数据文件（含我们组的交大校园无向/有向两张表）
tests/             自测用（随机大图生成 + 与 numpy 参考实现逐项比对）
```

## 3. 数据文件格式

**标准格式（老师给的格式：只有顶点个数 + 邻接矩阵）**

```
4
0 40 50 25
40 0 0 20
50 0 0 30
25 20 30 0
```

- 第 1 个数是顶点个数 n，后面是 n×n 个权值；**任意两个数之间用空格或回车分隔都行**（整篇写在一行也可以）。
- **无边**的写法，程序都能认：`0`、负数（如 `-1`）、`∞`、`INF` / `Infinity`、`#`、`-`、以及不小于 20000 的大数（**我们组交大校园数据用 20000 表示“无直接通路”**，见 data/campus_*.txt）。
- 如果老师的文件用 `9999` 这类“中等大小”的数表示无边：程序会自动识别（**该数反复出现 4 次以上、且比其它权值大 10 倍以上**就当成无边）；认错了也可以手动改：
  - 改 `graph.h` 里的 `GRAPH_NOEDGE_DEFAULT`，或
  - 调用 `graphSetNoEdgeValue(9999);` 再读文件。

**带景点名的格式（我们组自己的数据，可选）**

```
5
西门 东门 南门 北门 图书馆
0 10 0 0 0
0 0 5 0 0
...
```

第 2 行起是 n 个景点名（每个名字一个不含空白的数据项）。没有写名字时，顶点默认叫 `1 2 3 …`。
（程序判断方法：顶点个数后面那个数据项，如果是数字或 ∞ 就当它是矩阵第一个数；否则就是景点名。）

## 4. 接口（给其他成员调用）

| 函数 | 作用 | 说明 |
| --- | --- | --- |
| `int readGraphFromFile(const char *path, Graph *g)` | 读数据文件 | 返回 `GRAPH_OK(0)` 成功，其余为负的错误码 |
| `void graphFree(Graph *g)` | 释放图 | 对应 `malloc` 的矩阵和名字 |
| `int graphIsDirected(const Graph *g)` | 方向判断 | 1=有向图，0=无向图（读文件时已自动算好，存在 `g->directed`） |
| `int graphFindVertex(const Graph *g, const char *text)` | 名字/编号 → 下标 | 名字找不到返回 -1；编号 1 起，越界返回 -1 |
| `const char *graphName(const Graph *g, int v)` | 取景点名 | 用于显示 |
| `size_t graphMatrixSize(const Graph *g)` | n×n 元素个数 | 申请 `dist`/`next` 时用 |
| `int graphBuildEdgeList(const Graph *g, Edge *edges)` | 收边表 | `edges` 至少 `n*n` 个元素；返回边数；无向图每条边只收一次 |
| `int floydAllPairs(const Graph *g, int *dist, int *next)` | Floyd 全源最短路 | `dist`、`next` 各 `n*n` 个 int；不可达为 `GRAPH_INF` |
| `int floydPath(const int *next, int n, int s, int t, int *path)` | 还原 s→t 路径 | `path` 至少 n 个元素；返回顶点个数，0=不可达 |
| `void graphSetNoEdgeValue(int v)` | 改“无边”阈值 | 默认 20000 |
| `const char *graphErrorMessage(int code)` | 错误码 → 中文说明 | 用于提示“你输入的景点不存在”等 |

**最简调用流程（B、D 的 UI 里就这么用）**

```c
Graph g;
int *dist, *next;
if (readGraphFromFile("data.txt", &g) != GRAPH_OK) { /* 提示错误 */ }
dist = malloc(sizeof(int) * graphMatrixSize(&g));
next = malloc(sizeof(int) * graphMatrixSize(&g));
floydAllPairs(&g, dist, next);
/* 任意两点：dist[s*n + t]，s、t 是 0 起下标 */
/* 还原路径：int p[64]; int len = floydPath(next, g.n, s, t, p); */
graphFree(&g);
```

下标约定：**程序内部顶点 0 起，显示时 +1**（老师要求“顶点1、2、3……必须从1开始编号”）。`graphFindVertex()` 接受 1 起的编号或景点名，直接返回 0 起下标。

## 5. 编译运行

### 5.1 窗口版（ui_b.c，推荐演示用）

一个窗口里完成：打开/换地图（文件对话框）、画地图（景点编号+名字、边权、有向图箭头、最短路红色高亮）、下拉选起点/终点、显示最短距离和路径、错误提示红字。

**Visual Studio**：新建工程时选“**Windows 桌面应用**”（或空项目后改设置），加入下列源文件并保留仓库目录结构：

```text
分组项目-A\src\ui_b.c
分组项目-A\src\graph.c
分组项目-A\src\floyd.c
分组项目-A\src\algorithm_adapter.c
c_bfs\bfs.c
c_dfs\dfs.c
d_dijkstra\dijkstra.c
e_prim\prim.c
f_mst\kruskal.c
```

保留 `分组项目-A/src/graph.h`、`algorithm_adapter.h`、`mat_graph.h`、`f_mst/kruskal.h`、`e_prim/prim.h` 头文件，不要加入带控制台 `main` 的 `all_algorithms.c`。然后：
- 项目属性 → 链接器 → 系统 → 子系统 = **窗口 (/SUBSYSTEM:WINDOWS)**；
- 项目属性 → 链接器 → 高级 → 入口点 = **wWinMainCRTStartup**。
（ui_b.c 末尾就是 `wWinMain`，是窗口程序的入口。）

**命令行（gcc / w64devkit，在仓库根目录）**：

```sh
gcc -O2 -municode -mwindows -o campus_ui.exe ^
  分组项目-A/src/ui_b.c 分组项目-A/src/graph.c 分组项目-A/src/floyd.c 分组项目-A/src/algorithm_adapter.c ^
  c_bfs/bfs.c c_dfs/dfs.c d_dijkstra/dijkstra.c e_prim/prim.c f_mst/kruskal.c ^
  -lcomdlg32 -lgdi32 -luser32 -lm
```

运行后**自动显示内置的交大校园无向图**，不需要先找文件。顶部三个按钮分别是“校园无向图”“校园有向图”“更换地图...”：

- 默认校园无向图上六种算法都可直接演示；
- 点“校园有向图”可切换到人工有向校园图，BFS、DFS、Dijkstra、Floyd 正常，Prim、Kruskal 提示有向图没有最小生成树；
- 点“更换地图...”选择外部 txt，读取和 Floyd 准备成功后，整张地图、景点名、方向、下拉框和所有算法统一改用新图；失败时保留当前地图。

起点下拉框用于 BFS、DFS、Prim、Dijkstra、Floyd；终点下拉框用于 Dijkstra、Floyd；Kruskal 不需要选点。六个按钮各自显示对应结果并在左侧高亮，遍历顺序和路径均用顶点编号 `1 -> 2 -> 4` 表示。

### 5.2 控制台版（main_a.c）

**Visual Studio**：新建“控制台应用”，加入 **graph.h、graph.c、floyd.c、main_a.c** → F5。

**命令行（gcc / w64devkit）**：

```sh
gcc -O2 -Isrc -o a_demo.exe src/graph.c src/floyd.c src/main_a.c
a_demo.exe data/campus_undirected.txt      # 交大校园无向图
a_demo.exe data/campus_directed.txt        # 施工单行（有向）示意
```

两个版本都支持：
- 源文件保存为 **UTF-8 带 BOM**，`graph.c`/`main_a.c` 里有 `#pragma execution_character_set("utf-8")`，控制台版设置了控制台 UTF-8 编码；
- 数据文件路径带中文也能打开（Windows 下 `readGraphFromFile` 内部用 `_wfopen` 按 UTF-8/ANSI 转宽字符）；
- 数据文件开头有 UTF-8 BOM 会自动跳过；
- 数据文件里的景点名请用 UTF-8 保存。

**窗口版效果**：启动立即显示默认校园无向图。左侧画景点、边权、有向箭头和结果高亮（绿=起点、红=终点、橙点=遍历/路径点、红色粗线=最短路径、橙色粗线=最小生成树）；右侧顶部有校园无向图、校园有向图、更换地图三个入口，下面有起点/终点下拉框，以及 BFS、DFS、Dijkstra、Floyd、Prim、Kruskal 六个独立按钮和结果区。有向图只拒绝 Prim、Kruskal，BFS、DFS、Dijkstra、Floyd 仍可使用。

**交大校园数据（7 个景点，20000 = 无直接通路）**

| 编号 | 景点 | 相连的景点（权值） |
| --- | --- | --- |
| 1 | 交大南门 | 2(554)、6(723) |
| 2 | 思源楼 | 1(554)、3(265)、4(265)、7(328) |
| 3 | 学活食堂 | 2(265)、4(662) |
| 4 | 综合体育馆 | 2(265)、3(662)、5(509)、7(671) |
| 5 | 图书馆 | 4(509)、6(98)、7(148) |
| 6 | 明湖 | 1(723)、5(98)、7(224) |
| 7 | 逸夫教学楼 | 2(328)、4(671)、5(148)、6(224) |

有向表（data/campus_directed.txt）是同一套距离，按“施工单行示意”改方向：黄底双向（1-6、2-3、5-7）保留双向，蓝底单向（1-2、2-4、3-4、4-5、4-7、5-6、6-7、7-2）只留图中方向。读进来矩阵不对称 → 自动判为有向图。

**控制台运行示例（data/campus_undirected.txt）**

```
顶点个数：7 个
方向判断：无向图（邻接矩阵对称）
景点列表： 1:交大南门 2:思源楼 3:学活食堂 4:综合体育馆 5:图书馆 6:明湖 7:逸夫教学楼

任意两点间最短距离矩阵（行=起点，列=终点；显示用 1 起编号）：
          1     2     3     4     5     6     7
   1      0   554   819   819   821   723   882
   2    554     0   265   265   476   552   328
   3    819   265     0   530   741   817   593
   4    819   265   530     0   509   607   593
   5    821   476   741   509     0    98   148
   6    723   552   817   607    98     0   224
   7    882   328   593   593   148   224     0

> 1 7
1（交大南门） 和 7（逸夫教学楼） 之间的最短距离：882
最短路径（Floyd 结果）：1 -> 2 -> 7
> 5 6
5（图书馆） 和 6（明湖） 之间的最短距离：98
最短路径（Floyd 结果）：5 -> 6
```

有向表（data/campus_directed.txt）读出后判为**有向图**；同一对景点两个方向距离可能不同，比如 1→2 = 554 但 2→1 = 1595（绕 2→4→5→6→1），1→7 = 947（1→6→7）。

**控制台运行示例（data/sample_undirected.txt，与课件例子一致）**

```
读取成功：文件 data/sample_undirected.txt
顶点个数：4 个
方向判断：无向图（邻接矩阵对称）
景点列表： 1:南门 2:图书馆 3:逸夫楼 4:思源楼

任意两点间最短距离矩阵（行=起点，列=终点；显示用 1 起编号）：
          1     2     3     4
   1      0    40    50    25
   2     40     0    50    20
   3     50    50     0    30
   4     25    20    30     0

> 1 4
1 和 4 之间的最短距离：25
最短路径（Floyd 结果）：1 -> 4
> 2 3
2 和 3 之间的最短距离：50
最短路径（Floyd 结果）：2 -> 4 -> 3
```
## 6. 自测记录

| 测试 | 结果 |
| --- | --- |
| **交大校园无向图（7 景点，20000 无边）** | 判为无向图；1→7=882（1→2→7）、2→6=552（2→7→6）、3→5=741 ✔ |
| **交大校园有向图（施工单行示意）** | 判为有向图；1→7=947（1→6→7）、7→1=969、2→1=1595 ✔ |
| 4 顶点无向样例（与课件例子一致） | dist(1,4)=25、dist(2,3)=50，路径 2→4→3 ✔ |
| 5 顶点有向样例（单向道） | 判为有向图，1→5=35，5→1 不可达 ✔ |
| 不带景点名、整篇一行的文件 | 正常读取，结果与多行版一致 ✔ |
| 120 顶点随机无向图 / 有向图、300 顶点随机图（无边值 0 / -1 / 9999） | 与 numpy 参考实现逐项比对，全部一致 ✔（`tests/`） |
| n=1、不连通图、文件不存在、空文件 | 分别正常输出、判不可达、报错码 -1、-2 ✔ |
| 300 顶点 Floyd 耗时 | 约 0.1 s ✔ |
| c89 严格编译、-Wall -Wextra | 无警告 ✔ |
| 综合窗口版 ui_b.c + 六种算法 | MSVC 2022 编译链接通过；地图文件加载、方向判断及六个算法接口已验证 ✔ |
| UTF-8 BOM 的数据文件、中文路径 | 自动跳过 BOM；中文路径（UTF-8/ANSI 两种输入）都能打开 ✔ |

## 7. 给其他成员怎么接（集成提示）

- **B（UI/地图）**：`ui_b.c` 已经通过 `algorithm_adapter.c/.h` 接入 BFS、DFS、Dijkstra、Floyd、Prim、Kruskal 六个独立按钮与结果区。界面仍用 A 的 `Graph` 读文件、画图，调用算法前由适配层复制成 `Mat_Graph`；适配层不改算法逻辑。
- **C（BFS/DFS）**：直接遍历 `g.w[i*n+j]`（非 `GRAPH_INF` 即相邻）；`g.directed` 决定加不加反向边。
- **D（Dijkstra/路径）**：用 `g.w` 做；`g.directed` 决定方向；不依赖本模块的 `dist`。
- **E（Prim）**：用 `g.w`；`g.directed` 为 1 时按 F 的要求直接输出“此图为有向图，没有最小生成树”。
- **F（Kruskal）**：`Edge e[...]; int m = graphBuildEdgeList(&g, e);` 直接拿到边表，再按权排序 + 并查集。

## 8. 答辩要点（2 分钟，按这个讲）

1. 我用 **邻接矩阵** 存图：`g.w[i*n+j]` 是第 i+1 个景点到第 j+1 个景点的距离；没有路时用 `GRAPH_INF`（0x3f3f3f3f）。矩阵是用 `malloc` 按 n 动态申请的，所以顶点个数可以变。
2. 读文件：先把整个文件读进内存 → 按空白切成数据项 → 第一个是 n，后面 n×n 个是矩阵；`0`、负数、∞、大数都当作无边。
3. 方向判断：**矩阵对称就是无向图**，不对称就是有向图（对角线不比）。
4. Floyd：初始化 `dist` 为邻接矩阵、`next` 为后继；然后 `k` 在最外的三重循环，`dist[i][j] = min(dist[i][j], dist[i][k]+dist[k][j])`；结果是任意两点最短距离，`next` 记录“i 后面那一站”，用来回放路径。
5. 复杂度：三重循环 O(n³)，空间 `dist`+`next` 是 O(n²)。

**老师可能打断问的问题（准备好答案）**

| 问题 | 回答 |
| --- | --- |
| `w[i*n+j]` 里的 `n` 是干什么的？ | 二维数组拍平成一维，行宽就是 n；`i*n+j` 就是第 i 行第 j 列。 |
| 为什么 k 必须放最外层？ | k 表示“允许经过的中间点的编号”，第 k 轮结束后 `dist[i][j]` 才允许经过 0..k；放里面就只能中转一次，结果不对。 |
| `next[i*n+j] = next[i*n+k]` 是什么意思？ | 从 i 到 j 的最短路如果经过 k，那么 i 的下一站就等于“i 到 k 最短路”的下一站。 |
| 为什么 `GRAPH_INF` 用 0x3f3f3f3f？ | 两个它相加是 2122219134，还在 int 范围内，不会溢出；再加个 1 也能直接判 `>= GRAPH_INF`。 |
| 为什么初始化时对角线是 0、其它没边是 INF？ | 自己到自己是 0；没直接边先当成到不了，靠 Floyd 逐步“中转”算出更短。 |
| 为什么 `i==j` 要设 `dist[i*n+j]=0`，而不是用矩阵里的值？ | 自己到自己距离为 0；同时后面用 `dist[i][i]<0` 判负权回路。 |
| 读文件怎么保证“任意规模”？ | 顶点个数 n 是先读出来的，`w` 用 `malloc(sizeof(int)*n*n)`，没有固定长度数组。 |
| 怎么处理 `∞`？ | 数据里写成 `0`、负数、`∞`、`INF` 或大数，读的时候统一转成 `GRAPH_INF`。 |
| 无向图为什么 Floyd 也能用？ | 无向图就是对称矩阵，它是有向图的特例；无向图每条边被看成两条相反方向、权相同的边。 |
| 有向图能算最短路径吗？ | 能，Floyd 不限有向/无向；只是有向图不能生成最小生成树。 |
| `readGraphFromFile` 读失败时返回什么？ | 负的错误码：-1 打不开、-2 格式错、-3 内存不够、-4 顶点数非法；`graphErrorMessage` 给出中文说明。 |
| 为什么要 `graphFree`？ | 矩阵、每个名字、名字数组都是 `malloc` 的，用完要 `free`，否则内存泄漏。 |
| 如果老师换一个地图文件？ | 直接改命令行参数/输入路径即可，程序不依赖固定顶点数；如果新文件用 9999 表示无边，程序会自动识别，也可用 `graphSetNoEdgeValue` 手动指定。 |

**如果老师现场改数据**：改 `data/*.txt` 里的顶点个数或权值即可重跑；一句话说明“顶点数是文件第一行读出来的，改大改小都行”。

## 9. 已知限制（心里有数即可）

- 方向判断只看矩阵是否对称：若某个**有向图恰好权值对称**，会被判成无向图（数学上无法区分）。
- 有向图要求输入完整矩阵；只给上三角的无向图会被判为有向图。
- Floyd 是 O(n³)，n 上千会慢（本次 300 顶点约 0.1 s，1000 顶点约 4 s）；景区级别绰绰有余。
- “无边”大数自动识别只针对“反复出现且比其它权值大 10 倍以上”的数；更特殊的写法请用 `graphSetNoEdgeValue`。

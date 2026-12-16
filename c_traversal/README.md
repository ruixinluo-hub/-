# C 模块：BFS 与 DFS 邻接矩阵遍历

本模块负责作业评分项“图的遍历”：用户动态指定起点，程序分别给出 BFS、DFS 的访问顺序，并标明算法名称。核心以课程手写稿的邻接矩阵 `Mat_Graph` 为数据基础，默认内置两张交大校园图；A 的正式文件读取完成后，任何教师矩阵都可填成同一个 `Mat_Graph` 交给本模块。

## 目录

| 文件 | 作用 |
| --- | --- |
| [mat_graph.h](mat_graph.h) | `VertexType`、`EdgeType`、`MAXSIZE`、`Mat_Graph` 及内置图入口 |
| [mat_graph.c](mat_graph.c) | 写死在代码中的交大校园无向图、人工有向图矩阵 |
| [bfs/bfs.h](bfs/bfs.h)、[bfs/bfs.c](bfs/bfs.c) | 独立 BFS 队列实现 |
| [bfs/README.md](bfs/README.md) | BFS 原理、接口、复杂度、测试与接入说明 |
| [dfs/dfs.h](dfs/dfs.h)、[dfs/dfs.c](dfs/dfs.c) | 独立 DFS 递归实现 |
| [dfs/README.md](dfs/README.md) | DFS 原理、接口、复杂度、测试与接入说明 |
| [demo.c](demo.c) | 命令行动态输入起点并展示两种算法结果 |
| [tests.c](tests.c) | 校园图、课件样例、带权图和异常输入自测 |
| [CMakeLists.txt](CMakeLists.txt)、[check.cmd](check.cmd) | 构建、测试和演示入口 |

## 快速运行

Windows 装有 Visual Studio 2022 C++ 桌面工具时，在仓库根目录运行：

```powershell
.\c_traversal\check.cmd --no-pause
.\c_traversal\build-vs\Release\traversal_demo.exe directed 1
.\c_traversal\build-vs\Release\traversal_demo.exe directed 5
.\c_traversal\build-vs\Release\traversal_demo.exe undirected 4
```

演示程序第一个参数选择内置图，第二个参数是动态起点编号；不带参数时用起点 1 演示两张图。

其他 C11 环境可在仓库根目录使用 CMake：

```sh
cmake -S c_traversal -B c_traversal/build-local -DCMAKE_BUILD_TYPE=Release
cmake --build c_traversal/build-local --config Release
ctest --test-dir c_traversal/build-local -C Release --output-on-failure
```

## 内置数据与动态起点

`create_graph(&G)` 载入无向图，`create_directed_graph(&G)` 载入有向图。两者来自[校园地图数据](../校园地图数据/交大校园各点距离表（无向图+有向图）.xlsx)：

| 编号 | 地点 |
| ---: | --- |
| 1 | 交大南门 |
| 2 | 思源楼 |
| 3 | 学活食堂 |
| 4 | 综合体育馆 |
| 5 | 图书馆 |
| 6 | 明湖 |
| 7 | 逸夫教学楼 |

数据写在 [mat_graph.c](mat_graph.c) 中，不依赖运行时读取 Excel。算法本身不包含任何预先写好的遍历答案；起点由命令行参数或之后的 UI 点击动态传入。重复使用不同起点时，结果均由当前矩阵重新计算。

## 调用方式

```c
#include "bfs/bfs.h"
#include "dfs/dfs.h"

Mat_Graph G;
int bfs_order[MAXSIZE];
int dfs_order[MAXSIZE];

create_directed_graph(&G);
int bfs_count = bfs(&G, 5, bfs_order);
int dfs_count = dfs(&G, 5, dfs_order);
```

- `start` 是题目顶点编号 `1..n`。
- `order[]` 由调用方提供，建议长度 `MAXSIZE`。
- 返回实际访问顶点数；非法参数返回 `0`。
- 有向图只沿出边访问；从起点不可达的顶点不加入结果，也不自动重启遍历。
- 邻居按下标递增，也就是顶点编号从小到大访问。

## 接入 A、B、F 的分工

- **A 负责数据和方向判断**：将教师文件或校园矩阵填入 `Mat_Graph`，设 `vertex_num`、`vertex[i] = i + 1`、`arc[i][j]` 为原矩阵元素。无向矩阵为对称形式，有向矩阵保留单向项，无路用 `NO_EDGE`（20000）。
- **C（本模块）负责遍历**：`bfs`、`dfs` 只读取矩阵和动态起点，返回顺序与数量，不读文件、不绘制界面。
- **B 负责 UI**：用户点击起点后取得编号，调用两个函数；界面标明“BFS”“DFS”并展示顺序和高亮。非法起点根据返回 `0` 给出明确提示。
- **F 负责联调打包**：主工程 `add_subdirectory(c_traversal)` 后链接 `c_bfs`、`c_dfs` 即可。

主程序的 C/C++ 目标可按下面方式接入：

```cmake
add_subdirectory(c_traversal)
target_link_libraries(campus_app PRIVATE c_bfs c_dfs)
```

## 教师换图兼容性

老师给的文件目前未拿到，但接口已经预留为“任意 `n` 的矩阵”。只要 A 将文件填入 `Mat_Graph`，同一 `bfs`、`dfs` 会按 `20000` 判无边并按编号输出，不需要修改算法或名称映射。默认 `MAXSIZE` 沿用笔记的 100；若教师规模更大，可在构建时统一覆盖 `MAXSIZE`，或由 A 在正式集成时改用与手写稿一致但容量更大的配置。

本模块不会把教师未知图的访问结果写死在程序中。内置的只有两张公开校园演示矩阵；所有顺序均为调用时计算。

## 验收情况

2026 年 12 月 16 日，使用 Windows x64、MSVC 19.44、Visual Studio 2022 Release 构建，`ctest` 全部通过：内置有向/无向校园图共 28 次遍历（7 起点 × 2 算法 × 2 图），作业第 34、39 页样例，带权有向链、单顶点图、`MAXSIZE` 容量边界和异常输入均通过。动态起点 5 的演示输出为：

```text
交大校园有向图 | 起点 5 | 7 个顶点
BFS：5 → 1 → 4 → 6 → 7 → 2 → 3
DFS：5 → 1 → 6 → 7 → 4 → 2 → 3
```

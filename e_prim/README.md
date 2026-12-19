# E 组员胡哲槐 · Prim 最小生成树

## 运行与合并

本地演示基于 ruixinluo-hub/- 的 e3c69f1 版本，保留校园总演示所需文件。Windows 解压完整演示包后双击根目录 run.cmd，输入 1 到 7 的编号。总入口仍使用两张内置校园图。Prim 本身按 G->vertex_num 读取实际顶点数，可接收其他符合 mat_graph.h 的矩阵。

合入小组项目时新增 e_prim 目录。all_algorithms.c 中搜索 prim.h 和 PrimResult，保留队友之后接入的其他算法。f_mst/CMakeLists.txt 仅在 campus_demo 的源文件中增加 ../e_prim/prim.c。无需修改 Kruskal 实现。

Visual Studio 选择 C11 和 /utf-8，将以下 5 个源文件加入同一控制台项目，保留原目录结构和头文件。测试文件不需要加入。

```text
all_algorithms.c
c_bfs/bfs.c
c_dfs/dfs.c
e_prim/prim.c
f_mst/kruskal.c
```

在工程根目录用 GCC 编译总演示及独立测试：

```bat
gcc -std=c11 all_algorithms.c c_bfs/bfs.c c_dfs/dfs.c e_prim/prim.c f_mst/kruskal.c -o campus_demo.exe
gcc -std=c11 -DE_PRIM_TEST e_prim/tests.c e_prim/prim.c f_mst/kruskal.c -o prim_test.exe
prim_test.exe
```

## 接口与约定

- 调用 PrimResult p = prim(G, start)。手写稿从下标 0 开始，项目版从 start - 1 开始。结果按值返回，不修改原图。
- 复用 f_mst/kruskal.h 的 Edge 和 MstStatus。Prim 独立选边，不调用 Kruskal。总入口先调用 Kruskal 检查方向与连通性，失败只提示一次。
- p.status 为 MST_OK 时，p.count 是选边数，p.total 是总代价。p.edges 按选入顺序存放。begin 为树内端点下标，end 为新顶点下标，打印时通过 G->vertex 转为编号。
- 共享图最多支持 100 个顶点。非对角线上的 0、20000 都表示无边，负距离无效。两条候选边等权时按较小的待加入顶点下标优先，同一顶点保留先发现的来源。
- 时间复杂度 O(n²)，每轮扫描一次候选顶点、更新一行矩阵。辅助空间 O(n)。

## 课件第 34 页手推

起点为 1，初始 weight 为 [0, 40, 50, 25]。0 表示已入树。

| 轮次 | 选中的边 | 更新后的 weight | 累计代价 |
| --- | --- | --- | --- |
| 1 | (1,4) | [0,30,20,0] | 25 |
| 2 | (4,3) | [0,30,0,0] | 45 |
| 3 | (4,2) | [0,0,0,0] | 75 |

第一轮加入 4 后，4 到 2 的距离 30 比原来的 40 短，4 到 3 的距离 20 比原来的 50 短，因此两个候选顶点的 vex_index 都改为 4 的下标 3。最后一步从 4 接入 2。顶点加入顺序 1 → 4 → 3 → 2 不能直接当成行走路线，3 和 2 之间没有直接道路。

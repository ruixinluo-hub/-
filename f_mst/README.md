# F · 辛飞扬 · Kruskal 最小生成树

按[小组接入规范](../作业要求.md)附二、附三修订。[总演示](../all_algorithms.c)已接入 BFS、DFS、Kruskal。F 负责 Kruskal、最小生成树失败提示和最终集成提交。Prim、正式 UI 与全组提交包仍待联调。

## 编译与演示

从仓库根目录运行以下 PowerShell 命令。本机已用 VS 2022 的 C++ 桌面开发工具和 CMake 验证。

```powershell
# 自动编译、执行测试、以 2 为示例起点运行总演示，再跑课件图和判环图
.\f_mst\check.cmd --no-pause

# 单独启动总演示，自行输入一次 1～7
.\f_mst\build-vs\Release\campus_demo.exe

# 独立测试，显示选入、跳过以及累计代价
.\f_mst\build-vs\Release\mst_demo.exe --trace .\f_mst\samples\page34.txt .\f_mst\samples\cycle.txt
```

**总演示**在 VS 项目中加入以下四个 C 文件，保留原目录、[mat_graph.h](../mat_graph.h) 和 [kruskal.h](kruskal.h)。使用 C11 和 UTF-8。控制台如出现乱码，可先执行 `chcp 65001`。

```text
all_algorithms.c
c_bfs/bfs.c
c_dfs/dfs.c
f_mst/kruskal.c
```

**图形界面**只需编译 [kruskal.c](kruskal.c)，包含 `f_mst/kruskal.h` 即可使用 F 的接口。使用 CMake 时也可在应用目标定义后加入 `add_subdirectory(f_mst)` 和 `target_link_libraries(应用目标名 PRIVATE f_mst)`。不要把带控制台 main 的 all_algorithms.c 加入 UI。

**独立测试**由 [CMakeLists.txt](CMakeLists.txt) 为 [demo.c](demo.c) 和 [tests.c](tests.c) 分别定义 F_MST_DEMO、F_MST_TEST。正常编译不启用这两个入口。独立读取器支持 n 和 n² 个整数，以空白分隔。总演示继续使用组员提供的两张校园图。

## A、B、E 如何接入

- **A**　填充 `Mat_Graph`，顶点数为 1～100，`vertex[i]` 存放实际编号，`arc[i][j]` 使用从 0 开始的下标。0 和 20000 都表示无路，其余正数为距离。模块自己数边，忽略自环。两个方向可通行性不同或距离不同即判为有向图。
- **B**　调用一次 `kruskal(G)` 后立即读取 `kruskal_result()`。按数组顺序展示树边、高亮道路。不要将下标直接当成顶点编号。换图时清空旧结果和待播放事件。
- **E**　[run_all_algorithms](../all_algorithms.c) 已在方向和连通性检查通过后预留 Prim 的调用位置。Prim 使用用户传入的起点，Kruskal 不依赖起点。两者应各有 n−1 条边，总代价相同，同权时允许选边不同。有向图和非连通图均由总演示统一提示一次。

```c
#include "f_mst/kruskal.h"

/* G 是调用方持有的 Mat_Graph *，以下代码放入处理按钮的函数。 */
kruskal(G);
const KruskalResult *r = kruskal_result();
if (r->status != MST_OK) {
    /* 向用户显示 mst_message(r->status)，跳过两种生成树的展示。 */
    return;
}
for (int i = 0; i < r->count; ++i) {
    Edge e = r->edges[i];
    /* 依次显示 G->vertex[e.begin]、G->vertex[e.end] 和 e.weight。 */
}
/* r->total 为 long long。 */
```

[接口定义](kruskal.h)已替代原来的 MstGraph 回调和 mst_kruskal 接口。结果由模块保存，下一次调用会覆盖，**不需要释放，不能并发调用**。若要跨次回放，先复制结果及其中的扫描边数组。扫描记录 `scanned[0..scanned_count-1]` 包括成环跳过的候选边，示例见 [show_steps](demo.c)。

| 状态 | 含义 |
| --- | --- |
| MST_OK | 生成成功。单个顶点无需选边，总代价为 0。 |
| MST_DIRECTED | 此图为有向图，没有最小生成树 |
| MST_DISCONNECTED | 该无向图不连通，无法生成覆盖所有顶点的最小生成树 |
| MST_INVALID | 图指针为空、顶点数越界或道路距离为负 |

## 校园图答辩演示

输入任意合法起点，遍历顺序会随起点改变。Kruskal 对整张图排序，结果如下。

| 步骤 | 顶点编号 | 道路 | 权值 | 累计 |
| ---: | --- | --- | ---: | ---: |
| 1 | (5,6) | 图书馆—明湖 | 98 | 98 |
| 2 | (5,7) | 图书馆—逸夫教学楼 | 148 | 246 |
| 3 | (2,3) | 思源楼—学活食堂 | 265 | 511 |
| 4 | (2,4) | 思源楼—综合体育馆 | 265 | 776 |
| 5 | (2,7) | 思源楼—逸夫教学楼 | 328 | 1104 |
| 6 | (1,2) | 交大南门—思源楼 | 554 | **1658** |

**两分钟讲解建议**

1. 前 20 秒自报姓名与评分项，说明目标是用总长度最短的道路网络连通 7 个地点，选边顺序不代表连续行走路线。
2. 接下来 35 秒讲上三角提取 11 条道路，`sortEdges` 配合 `swap` 按权值升序排列，同权再比较端点。每次选连接不同分量的最轻边，依据割性质可以安全加入。
3. 接下来 35 秒讲判环。前两条边已经让明湖和逸夫教学楼经图书馆连通，所以权值 224 的 (6,7) 被跳过。`find` 沿 parent 查根，根相同就跳过。合并时小根指向大根，避免把合法下标 0 写成“无双亲”的标志。
4. 最后 30 秒核对 6 条边和 1658 的总代价。每选一条边，分量数减少 1。选满 n−1 条即结束。展示有向图提示并留出交接时间。

设顶点数为 n，边数为 m。矩阵检查 O(n²)，手写交换排序 O(m²)，按双亲链判环最坏 O(mn)。边表使用 MAXEDGE，按 MAXSIZE 计算最大容量。100 个顶点的完全图有 4950 条边，超过手写稿示例的 200 条。MAX 是手写稿的无穷大标记，Kruskal 直接比较有效边权，不用 MAX 代替 NO_EDGE。

## 验收记录

2026 年 12 月 18 日，VS 2022 x64 Release 下 7 组 CTest 全部通过。

| 用例 | 核对结果 |
| --- | --- |
| campus | [总演示测试](campus_test.cmake) 逐一输入 1～7。无向图逐边核对上述 6 步，有向图提示恰好一次。BFS 和 DFS 均从输入地点开始。 |
| teacher_34 | [第 34 页原矩阵](samples/page34.txt) 依次选出 (3,4)、(1,4)、(2,4)，20 + 25 + 30 = 75。 |
| teacher_39 | [第 39 页有向图](samples/page39.txt) 按课件箭头还原，未提供的边权取 1。输出规定提示。 |
| cycle | [自拟判环图](samples/cycle.txt) 跳过 (1,3)，总代价 7。 |
| reload | 同一进程连续读取课件图、单顶点、非连通图和课件图，依次得到 75、0、失败提示、75。 |
| incomplete | 拒绝缺少矩阵元素的文件。 |
| kruskal_unit | 检查容量边界、同权、无边、非法参数和大权值。对 4 个顶点的 6 对端点各取无边、1、2，共 729 种图，穷举三条边的组合独立核对最优代价和连通性。 |

## 联调和最终提交清单

- [ ] 与 A 核对真实景点、距离、无边标记和方向。与 B、E 共同确认一次点击运行两种算法，有向图只提示一次。
- [ ] 在正式应用中从真实地图切到课件地图，再换一张不同规模的图。逐项复测遍历、最短路径、生成树和非法编号提示。
- [ ] 在独立的待提交目录放入实际的 `组号_readme.doc`、带注释的程序及项目文档，带上运行文件、依赖和地图资源。排除 .git、构建缓存和无关文件。
- [ ] [pack.ps1](pack.ps1) 可选。以下组号、景区和路径仅作示例。脚本把准备目录内的全部文件压缩到其上一级，检查使用说明文件名及文件数量，不覆盖旧包，不发送邮件。须人工检查文档内容和完整性。

```powershell
.\f_mst\pack.ps1 -Group 06 -Site '北京交通大学' -Staging '.\待提交'
```

- [ ] 把 ZIP 解压到新目录，按使用说明启动程序、切换地图并复测。当前只用模拟目录验证过脚本和解压运行流程。
- [ ] 2027 年 1 月 3 日上午 10 点前，将一个压缩包发到 `fshwang@bjtu.edu.cn`。邮件主题和压缩包主文件名均为 `DS_组号_景区名称`。

# F 组员模块 · Kruskal 最小生成树与提交准备

F 负责 Kruskal、拒绝有向图的最小生成树请求，以及全组联调和最终打包。当前目录可以独立运行。正式工程只需要 [kruskal.h](kruskal.h) 和 [kruskal.c](kruskal.c)。[demo.c](demo.c) 和 [tests.c](tests.c) 都有自己的 main，不要一起编进主程序。

## 快速运行

Windows 已装 Visual Studio 2022 的 C++ 桌面开发工具和 CMake 时，双击 [check.cmd](check.cmd)。脚本会构建、测试，然后演示老师的两张图和一张能看到判环的图。也可以从仓库根目录用 PowerShell 运行以下命令。

```powershell
.\f_mst\check.cmd --no-pause
.\f_mst\build-vs\Release\mst_demo.exe --trace .\f_mst\samples\page34.txt .\f_mst\samples\page39.txt
```

最后两个参数可以换成任意数量的地图文件路径。去掉 `--trace` 只显示最终结果。演示读取器接收正整数 n 和恰好 n² 个非负整数，支持空格、换行、制表符、UTF-8 BOM。文件损坏或无法打开时返回非零退出码。有向图和非连通图是正常的计算结果。

其他 C11 环境可在仓库根目录独立构建。以下示例需要 CMake 3.20+ 的命令行工具，生成器可按本机情况选择。

```sh
cmake -S f_mst -B f_mst/build-local -DCMAKE_BUILD_TYPE=Release
cmake --build f_mst/build-local --config Release
ctest --test-dir f_mst/build-local -C Release --output-on-failure
```

## 组员怎么接入

| 成员 | 需要提供或消费的内容 |
| --- | --- |
| A · 图结构 | 传入顶点数、方向标志、图对象地址和一个取权值函数。正式读文件和地图管理仍由 A 负责。 |
| B · 界面 | 点击一次“最小生成树”触发两个算法。按返回顺序展示编号边、权值及总代价。切换地图前清空高亮、结果和待播放队列。 |
| E · Prim | 使用同一张图，默认从 1 开始。单独记录顶点加入顺序和选边顺序。与 F 核对边数和总代价。 |
| F · Kruskal 与集成 | 处理有向图、非连通图，返回 Kruskal 选边结果。收到 A、B、E 的正式接口后联调，再做换图和打包验收。 |
| C、D | 遍历和最短路径可独立运行。有向图只禁用最小生成树功能。 |

### 1. 编译与链接

C 或 C++ 主工程可以在定义应用目标后加入以下两行。把 `campus_app` 替换成实际目标名。

```cmake
add_subdirectory(f_mst)
target_link_libraries(campus_app PRIVATE f_mst)
```

也可以单独将 `kruskal.c` 按 C11 编译，加入头文件搜索路径，再与主程序链接。MSVC 编译中文源码时使用 `/utf-8`。头文件已声明 C 链接方式，C++ 可以直接包含。无需 Qt 或其他外部算法库。

### 2. A 如何接入矩阵

`MstGraph` 只借用原图，在函数返回前保持地图有效且不变。编号为 **1 到 n**。取权值函数可能被多次调用，须返回相同结果。若 A 内部把无边存为其他值，只在这个函数中转回 `MST_NO_EDGE`（20000）。非对角线的 0 代表零权道路，主对角线被忽略。20000 只标记单条道路缺失，总代价可以超过 20000。

下面的 C 示例假设 A 持有一个从 1 开始、预留第 0 行和第 0 列的行指针数组。若是连续的一维数组，见 [demo.c 的 weight 函数](demo.c)。固定宽度二维数组不能直接强转为 `int **`。

```c
#include "kruskal.h"
#include <stddef.h>

typedef struct { int n, directed; int **rows; } CampusMap;

static int read_weight(const void *data, int u, int v)
{
    const CampusMap *map = data;
    return map->rows[u][v];
}

MstResult run_for_map(const CampusMap *map)
{
    MstGraph g = {map->n, map->directed, map, read_weight};
    return mst_kruskal(&g, NULL, NULL);
}
```

C++ 若用从 0 开始的 `std::vector<std::vector<int>>`，可替换取权函数。传给 `data` 的地址应指向该容器。

```cpp
using Matrix = std::vector<std::vector<int>>;
static int read_weight(const void *data, int u, int v)
{
    return static_cast<const Matrix *>(data)->at(u - 1).at(v - 1);
}
```

### 3. B、E、F 的一次点击流程

以下为联调约定。真实界面和 Prim 由相应成员提供。

1. 清空旧结果。A 若明确标记为有向图，传 `directed = 1`。没有方向标记时传 0，模块会逐对核对矩阵是否对称。只有数字的对称矩阵按无向图处理。
2. 调用 `MstResult r = mst_kruskal(&g, NULL, NULL);`。若状态不是 `MST_OK`，显示一次 `mst_message(r.status)` 并结束本次操作。此时不运行 Prim。
3. 成功后自动调用 E 的 Prim，起点取 1。可先展示 Prim，再展示 Kruskal。两栏均标明算法、选边顺序、每条边的权值及总代价。Prim 另列顶点加入顺序。
4. 成功时 `r.count == n - 1`，依次读取 `r.edges[0..count-1]` 的 `u、v、weight`。`r.total` 是 long long。两算法总代价应一致。同权道路可能产生不同的合法最小生成树。
5. 所有分支在用完结果后调用 `mst_release(&r)`。结果拥有动态边数组，避免浅拷贝后分别释放。用于延时播放的数据要先复制到界面自己的容器。

| 状态 | 含义和处理 |
| --- | --- |
| `MST_OK` | 成功。单顶点时 0 条边、总代价 0。 |
| `MST_DIRECTED` | 原样展示“此图为有向图，没有最小生成树”。 |
| `MST_DISCONNECTED` | 没有覆盖全图的生成树。不会返回部分森林冒充成功结果。 |
| `MST_INVALID` | 检查图指针、顶点数、取权函数和数据是否稳定。 |
| `MST_NO_MEMORY` | 无法分配所需空间，提示用户检查地图规模和可用内存。 |

`mst_message` 返回 UTF-8 静态字符串，无需释放。Qt 可用 `QString::fromUtf8`。如需动画，将第二参数换成 `void on_step(void *user, MstEdge edge, int accepted, long long total)`，第三参数传入事件容器地址。回调同步记录每次考虑的边，accepted 为 0 表示成环跳过，total 为当前累计值。选满 n−1 条边后立即结束。先检查最终状态再播放，非连通图可能有中间步骤。

## 验收记录

2026 年 12 月 16 日，Windows x64、MSVC 19.44、Visual Studio 2022 Release 下 6 组 CTest 全部通过。另用临时 C++ 主工程通过 add_subdirectory 链接 C 库，读取零基二维 vector，得到 3 条边、总代价 75。

| 用例 | 输入与核对结果 |
| --- | --- |
| teacher_34 | [第 34 页原矩阵](samples/page34.txt) 选出 (3,4)、(1,4)、(2,4)，权值 20、25、30，合计 75。 |
| teacher_39 | [第 39 页有向图](samples/page39.txt) 按作业描述还原 1→2、1→4、2→1、2→3、3→1、3→4。材料没给距离，统一用 1 表示有边。输出课件指定原文。 |
| cycle | [自拟判环图](samples/cycle.txt) 先选 (1,2)、(2,3)，跳过 (1,3)，再选 (3,4)，总代价 7。 |
| reload | 同一进程依次读取第 34 页、[单顶点](samples/single.txt)、[非连通图](samples/disconnected.txt)、第 34 页。结果依次为 75、0、无法生成、75。 |
| incomplete | 少一个矩阵元素时拒绝读取。 |
| kruskal_unit | 检查方向标志、非对称权值、非法输入、零权、同权、累计值超过 32 位和回调顺序。对 4 个顶点的 6 对端点各取无边、1、2，共 729 种图。穷举三条边的组合并检查可达性，独立核对最优代价和连通性。 |

## F 的两分钟答辩提纲

- **0–20 秒**　先报姓名和评分项。说明目标是用最小的道路总代价连通全部景点。选边顺序不代表游客能按此顺序连续行走。
- **20–55 秒**　展示真实地图。只从矩阵上三角提取道路，避免同一条无向边出现两次。按权值、较小端点、较大端点排序。每次选择连接两个不同连通分量的最轻边。它是跨越其中一个分量所形成切分的最轻边，按割性质可以安全加入。
- **55–90 秒**　讲并查集。起初每点一个集合。根相同表示已有路径，再加边会成环。根不同就按秩合并，查找时做路径减半。每成功一次，分量数减少 1，选满 n−1 条边就只剩一个分量。若真实图没有触发跳过，可用 cycle.txt 演示。
- **90–110 秒**　对比 Prim 的总代价。换有向图，展示指定提示。正式演示时按全组分工避免重复换图。
- **110–120 秒**　总结并留出交接时间。设 n 个顶点、m 条边，读取矩阵需 O(n²)，通常排序需 O(m log m)，额外空间 O(n+m)。算法没有指定起点。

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

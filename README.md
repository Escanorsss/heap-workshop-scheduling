# 基于堆结构的车间调度方案对比实验

《数据结构》课程大作业（题目 4）：并行机调度问题（$P \parallel C_{\max}$）对比实验，基于手写堆结构实现 **SJF（短任务优先）**、**LJF（长任务优先）** 与 **随机优先级搜索** 三种调度策略，并提供边界退化自检、文本文件实例读取、小规模精确最优解 OPT 对照及全场景矩阵实验。

## 目录结构

```text
.
├── 题目4_基于堆结构的车间调度方案对比实验.md    # 题目要求整理
└── 基于堆结构的车间调度方案对比实验/
    ├── 基于堆结构的车间调度方案对比实验.slnx      # Visual Studio 解决方案（新格式）
    ├── 基于堆结构的车间调度方案对比实验.vcxproj   # VS 工程配置（C++20, v145, /utf-8）
    ├── 基于堆结构的车间调度方案对比实验.vcxproj.filters
    ├── heap.h / heap.cpp                          # 任务堆（TaskHeap）与设备最小堆（MachineHeap）
    ├── scheduler.h / scheduler.cpp                # 调度引擎、随机搜索、LB 下界与小规模精确 OPT
    ├── experiment.h / experiment.cpp              # 文件 IO、甘特图、明细表、实验矩阵与 CSV 导出
    ├── main.cpp                                   # 交互菜单与命令行参数入口
    ├── data/
    │   ├── sample_n20_m4.txt                      # 示例输入实例（n=20, m=4）
    │   └── worst_sjf.txt                          # SJF 最坏情况示例（n=3, m=2）
    └── output/                                    # 固定随机种子 42 导出的参考结果（UTF-8 BOM CSV）
        ├── experiment_summary.csv                 # 18 组场景矩阵 × 3 策略统计汇总（当前为 --fast 结果，可用 --medium 刷新）
        ├── small_scale_opt.csv                    # 8 组小规模实例精确 OPT 对照表
        ├── random_curve_n20.csv                   # n=20 随机搜索收敛曲线（10^5 次迭代对数采样）
        ├── schedule_n500_ljf.csv                  # n=500 代表性实例 LJF 调度明细
        ├── schedule_n500_random.csv               # n=500 代表性实例 Random 调度明细
        └── schedule_n500_sjf.csv                  # n=500 代表性实例 SJF 调度明细
```

## 编译与运行

### 1. Visual Studio（推荐）

打开 `基于堆结构的车间调度方案对比实验/基于堆结构的车间调度方案对比实验.slnx`，选择 `Release` + `x64` 生成并运行。

> 当前工程使用 `VCProjectVersion 18.0` / `PlatformToolset v145` / `.slnx` 格式。若你的 Visual Studio 版本较旧打不开或提示工具集不匹配，可新建空白 C++ 控制台工程并将 7 个 `.h`/`.cpp` 与 `data/` 加入，编译选项设为 C++20 和 `/utf-8`；或直接使用下方命令行编译。

### 2. 命令行编译（纯 C++20 标准库，无第三方依赖）

在 `基于堆结构的车间调度方案对比实验/` 目录下执行：

- **MSVC（x64 Native Tools Command Prompt）**：
  ```powershell
  cl /std:c++20 /utf-8 /EHsc /O2 /Fe:workshop_sched.exe main.cpp heap.cpp scheduler.cpp experiment.cpp
  ```
- **MinGW / g++（Linux / macOS / Windows）**：
  ```bash
  g++ -std=c++20 -O2 -o workshop_sched main.cpp heap.cpp scheduler.cpp experiment.cpp
  ```
  （`main.cpp` 中的控制台 UTF-8 设置仅在 `_WIN32` 下编译。）

## 菜单与命令行参数

直接运行程序会进入交互菜单（1~7 项）。也支持命令行参数直接执行：

| 参数 | 作用 |
| --- | --- |
| `--check` | 边界退化自检 + `data/sample_n20_m4.txt` 调度与甘特图 + 小规模 OPT 对照与特例分析（不写文件） |
| `--fast` | 以上全部 + 快速演示档矩阵（180 组 × 5 种子 × $10^3$ 次迭代），并导出 `output/*.csv` |
| `--medium` | 以上全部 + 中配档矩阵（180 组 × 10 种子 × $10^4$ 次迭代），并导出 `output/*.csv` |
| `--max` | 顶配档矩阵（180 组 × 10 种子 × $10^5$ 次迭代），建议在 `Release x64` 下运行 |

> 请在包含 `data/` 的目录（或 VS 输出目录 `build/x64/Release/`）下运行，程序会自动向上定位 `data/` 并输出 CSV 到同级 `output/`。

## 输入实例文件格式

首行给出任务数 `n` 与设备数 `m`，其后每行给出一个非负加工时间 $p_i$。示例见 `data/sample_n20_m4.txt`：

```text
20 4
42
15
...
```

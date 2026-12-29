#pragma once
#include "heap.h"
#include <vector>

using namespace std;

// 单条任务调度记录（用于明细表、甘特图和 CSV 导出）
struct ScheduleItem
{
	int taskId;
	int machineId;
	double processTime;
	double startTime;
	double finishTime;
};

// 单次完整调度的输出结果
struct ScheduleResult
{
	double cmax;               // 总工期 C_max = max(C_i)
	double avgFinish;          // 平均完成时间 C_bar = sum(C_i) / n
	double avgProcess;         // 平均加工时间 sum(p_i) / n（用于计算归一化 C_bar）
	double elapsedMs;          // 本次运行耗时（毫秒）
	vector<ScheduleItem> items;
};

// 随机搜索收敛曲线上的采样点（按 1, 10, 100, ... 对数间隔记录）
struct CurvePoint
{
	int iter;
	double bestCmax;
};

// 多种子随机搜索的汇总结果
struct RandomSearchSummary
{
	ScheduleResult bestResult; // 所有种子中工期最短的那次调度方案
	double meanCmax;           // 多种子 C_max 均值
	double stdCmax;            // 多种子 C_max 样本标准差
	double worstCmax;          // 多种子中最差的 C_max
	double meanAvgFinish;      // 多种子平均完成时间 C_bar 的均值（与 meanCmax 同口径）
	double hitRate;            // 最优解命中率（达到该实例已知最好值的种子比例）
	double totalElapsedMs;     // 多种子总耗时（毫秒）
	vector<CurvePoint> curve;  // 第 1 个种子的收敛曲线
};

// --- 模块 2：确定性调度（SJF / LJF）与理论下界 ---
ScheduleResult RunSchedule(const vector<Task>& tasks, int m, TaskOrder order);
double ComputeLowerBound(const vector<Task>& tasks, int m);

// --- 模块 3：随机优先级搜索与收敛采样 ---
ScheduleResult RunSingleRandomSearch(
	const vector<Task>& tasks,
	int m,
	int iterCount,
	unsigned int seed,
	vector<CurvePoint>* outCurve = nullptr
);

RandomSearchSummary RunMultiSeedRandomSearch(
	const vector<Task>& tasks,
	int m,
	int iterCount,
	const vector<unsigned int>& seeds,
	double knownOtherBest
);

// --- 模块 4：小规模精确最优解 OPT 求解 ---
bool SolveExactOPT(
	const vector<Task>& tasks,
	int m,
	double& outOptCmax,
	double& outOptAvgFinish
);

double SolveExactTwoMachines(const vector<Task>& tasks);

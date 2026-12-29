#include "scheduler.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>

// ============================================================
// 模块 2：确定性调度引擎（双堆协同）与理论下界 LB
// ============================================================

// 轻量版评估函数：只算 C_max 不记录明细，用于随机搜索海量迭代时提速
static double EvaluateFast(
	const vector<Task>& tasks,
	int m,
	TaskOrder order,
	TaskHeap& th,
	MachineHeap& mh
)
{
	th.Build(tasks, order);
	mh.Build(m);

	while (!th.Empty())
	{
		Task t = th.Pop();
		Machine mach = mh.Pop();
		mach.availableTime += t.p;
		mh.Push(mach);
	}

	double cmax = 0.0;
	for (int i = 1; i <= mh.Size(); i++)
	{
		if (mh.data[i].availableTime > cmax)
			cmax = mh.data[i].availableTime;
	}
	return cmax;
}

// 完整车间调度模拟：
// 阶段 1（任务选择）：按策略从任务堆依次取出最高优先级任务
// 阶段 2（设备分配）：从设备最小堆取出最早空闲设备，更新完成时间后插回设备堆
// 总时间复杂度：O(n log n + n log m)
ScheduleResult RunSchedule(const vector<Task>& tasks, int m, TaskOrder order)
{
	auto tStart = chrono::steady_clock::now();

	ScheduleResult res;
	res.cmax = 0.0;
	res.avgFinish = 0.0;
	res.avgProcess = 0.0;

	int n = (int)tasks.size();
	if (n == 0 || m <= 0)
	{
		res.elapsedMs = 0.0;
		return res;
	}

	TaskHeap th;
	MachineHeap mh;
	th.Build(tasks, order);
	mh.Build(m);

	res.items.reserve(n);
	double sumFinish = 0.0;
	double sumProcess = 0.0;

	while (!th.Empty())
	{
		Task t = th.Pop();
		Machine mach = mh.Pop();

		double start = mach.availableTime;
		double finish = start + t.p;

		ScheduleItem item;
		item.taskId = t.id;
		item.machineId = mach.id;
		item.processTime = t.p;
		item.startTime = start;
		item.finishTime = finish;
		res.items.push_back(item);

		sumFinish += finish;
		sumProcess += t.p;

		mach.availableTime = finish;
		mh.Push(mach);
	}

	// 所有任务分配完毕后，最晚完工的设备时刻即为总工期 C_max
	for (int i = 1; i <= mh.Size(); i++)
	{
		if (mh.data[i].availableTime > res.cmax)
			res.cmax = mh.data[i].availableTime;
	}

	res.avgFinish = sumFinish / n;
	res.avgProcess = sumProcess / n;

	auto tEnd = chrono::steady_clock::now();
	res.elapsedMs = chrono::duration<double, milli>(tEnd - tStart).count();
	return res;
}

// 计算总工期的理论下界 LB：
// 任何调度都不可能小于最长单个任务 max(p_i)，也不可能小于平均负载 sum(p_i)/m；
// 当所有加工时间均为整数时，平均负载还可以向上取整 ceil(sum(p_i)/m)
double ComputeLowerBound(const vector<Task>& tasks, int m)
{
	if (tasks.empty() || m <= 0)
		return 0.0;

	double maxP = 0.0;
	double sumP = 0.0;
	bool allInteger = true;

	for (int i = 0; i < (int)tasks.size(); i++)
	{
		double p = tasks[i].p;
		if (p > maxP)
			maxP = p;
		sumP += p;
		if (fabs(p - round(p)) > 1e-9)
			allInteger = false;
	}

	double avgLoad = sumP / m;
	if (allInteger)
		avgLoad = ceil(avgLoad - 1e-12);
	return max(maxP, avgLoad);
}

// ============================================================
// 模块 3：随机优先级搜索与多种子收敛分析
// ============================================================

// 单种子随机搜索：每次迭代用 mt19937 为任务生成 U[0, 1) 随机权重并调度
// 若传入 outCurve，则按对数间隔（1, 10, 100, ...）记录当前最优 C_max
ScheduleResult RunSingleRandomSearch(
	const vector<Task>& tasks,
	int m,
	int iterCount,
	unsigned int seed,
	vector<CurvePoint>* outCurve
)
{
	auto tStart = chrono::steady_clock::now();

	if (outCurve != nullptr)
		outCurve->clear();

	mt19937 rng(seed);
	uniform_real_distribution<double> dist(0.0, 1.0);

	vector<Task> work = tasks;
	vector<Task> bestTasks = tasks;
	double bestCmax = 1e300;

	TaskHeap th;
	MachineHeap mh;

	int nextSample = 1;
	for (int iter = 1; iter <= iterCount; iter++)
	{
		for (int i = 0; i < (int)work.size(); i++)
			work[i].priority = dist(rng);

		double cmax = EvaluateFast(work, m, ORDER_RANDOM, th, mh);
		if (cmax < bestCmax - 1e-12)
		{
			bestCmax = cmax;
			bestTasks = work;
		}

		if (outCurve != nullptr)
		{
			if (iter == nextSample)
			{
				outCurve->push_back(CurvePoint{ iter, bestCmax });
				if (nextSample <= iterCount / 10)
					nextSample *= 10;
				else
					nextSample = -1;
			}
			else if (iter == iterCount && (outCurve->empty() || outCurve->back().iter != iter))
			{
				outCurve->push_back(CurvePoint{ iter, bestCmax });
			}
		}
	}

	// 只对找到的最佳优先级方案完整跑一遍 RunSchedule，以获得详细调度表
	ScheduleResult bestRes = RunSchedule(bestTasks, m, ORDER_RANDOM);
	auto tEnd = chrono::steady_clock::now();
	bestRes.elapsedMs = chrono::duration<double, milli>(tEnd - tStart).count();
	return bestRes;
}

// 多种子随机搜索汇总：用多个固定种子分别跑一次随机搜索，统计均值、标准差、最好值与命中率
RandomSearchSummary RunMultiSeedRandomSearch(
	const vector<Task>& tasks,
	int m,
	int iterCount,
	const vector<unsigned int>& seeds,
	double knownOtherBest
)
{
	RandomSearchSummary summary;
	summary.meanCmax = 0.0;
	summary.stdCmax = 0.0;
	summary.worstCmax = 0.0;
	summary.meanAvgFinish = 0.0;
	summary.hitRate = 0.0;
	summary.totalElapsedMs = 0.0;

	int k = (int)seeds.size();
	if (k == 0)
		return summary;

	vector<double> runCmax(k);
	double overallBest = 1e300;

	for (int i = 0; i < k; i++)
	{
		vector<CurvePoint> curve;
		ScheduleResult res = RunSingleRandomSearch(
			tasks,
			m,
			iterCount,
			seeds[i],
			i == 0 ? &curve : nullptr
		);
		if (i == 0)
			summary.curve = curve;

		runCmax[i] = res.cmax;
		summary.meanCmax += res.cmax;
		summary.meanAvgFinish += res.avgFinish;
		summary.totalElapsedMs += res.elapsedMs;
		if (res.cmax > summary.worstCmax)
			summary.worstCmax = res.cmax;
		if (res.cmax < overallBest - 1e-12)
		{
			overallBest = res.cmax;
			summary.bestResult = res;
		}
	}

	summary.meanCmax /= k;
	summary.meanAvgFinish /= k;

	if (k > 1)
	{
		double sqSum = 0.0;
		for (int i = 0; i < k; i++)
		{
			double d = runCmax[i] - summary.meanCmax;
			sqSum += d * d;
		}
		summary.stdCmax = sqrt(sqSum / (k - 1));
	}

	// 已知最好值 = 确定性策略（或 OPT）与本次多种子历次最好中的更小值
	double knownBest = min(knownOtherBest, overallBest);
	int hitCount = 0;
	for (int i = 0; i < k; i++)
	{
		if (runCmax[i] <= knownBest + 1e-9)
			hitCount++;
	}
	summary.hitRate = (double)hitCount / k;

	return summary;
}

// ============================================================
// 模块 4：小规模精确最优解 OPT 求解（仅用于 n <= 8 对照验证）
// ============================================================

// 全排列穷举求精确 OPT：
// 正确性依据（交换论证）：把任一最优调度里的任务按开始时间升序排好，
// 沿该顺序依次放给最早空闲设备，结果不会更差，因此 n! 个排列中必含精确最优解
bool SolveExactOPT(
	const vector<Task>& tasks,
	int m,
	double& outOptCmax,
	double& outOptAvgFinish
)
{
	int n = (int)tasks.size();
	if (n == 0 || m <= 0 || n > 8)
		return false;

	vector<int> perm(n);
	for (int i = 0; i < n; i++)
		perm[i] = i;

	outOptCmax = 1e300;
	outOptAvgFinish = 1e300;

	vector<double> machineAvail(m, 0.0);

	do
	{
		for (int j = 0; j < m; j++)
			machineAvail[j] = 0.0;

		double sumFinish = 0.0;
		for (int i = 0; i < n; i++)
		{
			// 找最早空闲设备（平局时由于严格用 <，自然选编号更小的设备）
			int bestMach = 0;
			for (int j = 1; j < m; j++)
			{
				if (machineAvail[j] < machineAvail[bestMach])
					bestMach = j;
			}
			machineAvail[bestMach] += tasks[perm[i]].p;
			sumFinish += machineAvail[bestMach];
		}

		double cmax = 0.0;
		for (int j = 0; j < m; j++)
		{
			if (machineAvail[j] > cmax)
				cmax = machineAvail[j];
		}
		double avgFin = sumFinish / n;

		if (cmax < outOptCmax - 1e-12)
		{
			outOptCmax = cmax;
			outOptAvgFinish = avgFin;
		}
		else if (fabs(cmax - outOptCmax) <= 1e-12 && avgFin < outOptAvgFinish)
		{
			outOptAvgFinish = avgFin;
		}
	}
	while (next_permutation(perm.begin(), perm.end()));

	return true;
}

// 双机特例校验（m = 2）：用整数 mask 的二进制 0/1 位枚举把 n 个任务分到两台机器（共 2^n 种划分）
double SolveExactTwoMachines(const vector<Task>& tasks)
{
	int n = (int)tasks.size();
	if (n == 0)
		return 0.0;

	int totalMasks = 1 << n; // 2^n
	double best = 1e300;
	for (int mask = 0; mask < totalMasks; mask++)
	{
		double load0 = 0.0;
		double load1 = 0.0;
		for (int i = 0; i < n; i++)
		{
			// 检查 mask 的第 i 个二进制位：为 1 分配到机器 2，为 0 分配到机器 1
			if (mask & (1 << i))
				load1 += tasks[i].p;
			else
				load0 += tasks[i].p;
		}
		double cur = max(load0, load1);
		if (cur < best)
			best = cur;
	}
	return best;
}

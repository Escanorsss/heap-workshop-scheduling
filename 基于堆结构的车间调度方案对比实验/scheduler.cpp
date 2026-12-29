#include "scheduler.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>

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

	ScheduleResult bestRes = RunSchedule(bestTasks, m, ORDER_RANDOM);
	auto tEnd = chrono::steady_clock::now();
	bestRes.elapsedMs = chrono::duration<double, milli>(tEnd - tStart).count();
	return bestRes;
}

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

double ComputeLowerBound(const vector<Task>& tasks, int m)
{
	double maxP = 0.0;
	double sumP = 0.0;
	for (int i = 0; i < (int)tasks.size(); i++)
	{
		if (tasks[i].p > maxP)
			maxP = tasks[i].p;
		sumP += tasks[i].p;
	}
	double avgLoadCeil = ceil(sumP / m - 1e-12);
	return max(maxP, avgLoadCeil);
}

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

double SolveExactTwoMachines(const vector<Task>& tasks)
{
	int n = (int)tasks.size();
	if (n == 0)
		return 0.0;
	int totalMasks = 1 << n;
	double best = 1e300;
	for (int mask = 0; mask < totalMasks; mask++)
	{
		double load0 = 0.0;
		double load1 = 0.0;
		for (int i = 0; i < n; i++)
		{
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

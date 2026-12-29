#pragma once
#include "heap.h"
#include <vector>
#include <utility>

using namespace std;

struct ScheduleItem
{
	int taskId;
	int machineId;
	double processTime;
	double startTime;
	double finishTime;
};

struct ScheduleResult
{
	double cmax;
	double avgFinish;
	double avgProcess;
	double elapsedMs;
	vector<ScheduleItem> items;
};

struct CurvePoint
{
	int iter;
	double bestCmax;
};

struct RandomSearchSummary
{
	ScheduleResult bestResult;
	double meanCmax;
	double stdCmax;
	double worstCmax;
	double hitRate;
	double totalElapsedMs;
	vector<CurvePoint> curve;
};

ScheduleResult RunSchedule(const vector<Task>& tasks, int m, TaskOrder order);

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

double ComputeLowerBound(const vector<Task>& tasks, int m);

bool SolveExactOPT(
	const vector<Task>& tasks,
	int m,
	double& outOptCmax,
	double& outOptAvgFinish
);

double SolveExactTwoMachines(const vector<Task>& tasks);

#include "experiment.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <sstream>

namespace fs = std::filesystem;

string ResolveInputPath(const string& relPath)
{
	if (fs::exists(relPath))
		return relPath;

	string alt1 = "../../" + relPath;
	if (fs::exists(alt1))
		return alt1;

	string alt2 = "../../基于堆结构的车间调度方案对比实验/" + relPath;
	if (fs::exists(alt2))
		return alt2;

	return relPath;
}

string PrepareOutputDir()
{
	string dir = "output";
	if (!fs::exists("data") && fs::exists("../../data"))
		dir = "../../output";
	fs::create_directories(dir);
	return dir;
}

bool LoadInstanceFromFile(const string& path, vector<Task>& tasks, int& m)
{
	string realPath = ResolveInputPath(path);
	ifstream fin(realPath);
	if (!fin.is_open())
		return false;

	int n = 0;
	if (!(fin >> n >> m) || n <= 0 || m <= 0)
		return false;

	tasks.clear();
	tasks.reserve(n);
	for (int i = 1; i <= n; i++)
	{
		double p = 0.0;
		if (!(fin >> p) || p < 0.0)
			return false;
		tasks.push_back(Task{ i, p, 0.0 });
	}
	return true;
}

static vector<Task> GenerateBalancedTasks(int n, mt19937& rng)
{
	uniform_int_distribution<int> dist(1, 100);
	vector<Task> tasks(n);
	for (int i = 0; i < n; i++)
	{
		tasks[i].id = i + 1;
		tasks[i].p = (double)dist(rng);
		tasks[i].priority = 0.0;
	}
	return tasks;
}

static vector<Task> GenerateSkewedTasks(int n, mt19937& rng)
{
	uniform_int_distribution<int> smallDist(1, 10);
	uniform_int_distribution<int> largeDist(80, 100);

	int smallCount = (n * 4) / 5;
	vector<double> pList(n);
	for (int i = 0; i < smallCount; i++)
		pList[i] = (double)smallDist(rng);
	for (int i = smallCount; i < n; i++)
		pList[i] = (double)largeDist(rng);

	shuffle(pList.begin(), pList.end(), rng);

	vector<Task> tasks(n);
	for (int i = 0; i < n; i++)
	{
		tasks[i].id = i + 1;
		tasks[i].p = pList[i];
		tasks[i].priority = 0.0;
	}
	return tasks;
}

static void CalcStats(const vector<double>& vals, double& outMean, double& outStd, double& outMin, double& outMax)
{
	int k = (int)vals.size();
	if (k == 0)
	{
		outMean = outStd = outMin = outMax = 0.0;
		return;
	}
	outMean = 0.0;
	outMin = vals[0];
	outMax = vals[0];
	for (int i = 0; i < k; i++)
	{
		outMean += vals[i];
		if (vals[i] < outMin)
			outMin = vals[i];
		if (vals[i] > outMax)
			outMax = vals[i];
	}
	outMean /= k;
	if (k > 1)
	{
		double sq = 0.0;
		for (int i = 0; i < k; i++)
		{
			double d = vals[i] - outMean;
			sq += d * d;
		}
		outStd = sqrt(sq / (k - 1));
	}
	else
	{
		outStd = 0.0;
	}
}

static int DisplayWidth(const string& s)
{
	int w = 0;
	for (size_t i = 0; i < s.size();)
	{
		unsigned char c = (unsigned char)s[i];
		if (c < 0x80)
		{
			w += 1;
			i += 1;
		}
		else if ((c & 0xE0) == 0xC0)
		{
			w += 2;
			i += 2;
		}
		else if ((c & 0xF0) == 0xE0)
		{
			w += 2;
			i += 3;
		}
		else
		{
			w += 2;
			i += 4;
		}
	}
	return w;
}

static string PadRight(const string& s, int width)
{
	int w = DisplayWidth(s);
	if (w >= width)
		return s + " ";
	return s + string(width - w, ' ');
}

void PrintScheduleTable(const ScheduleResult& res, int maxRows)
{
	int total = (int)res.items.size();
	int limit = (maxRows > 0 && total > maxRows) ? maxRows : total;

	cout << PadRight("任务ID", 9)
		<< PadRight("设备ID", 9)
		<< PadRight("加工时间", 12)
		<< PadRight("开始时间", 12)
		<< PadRight("完成时间", 12) << "\n";
	cout << string(54, '-') << "\n";

	cout << fixed << setprecision(2);
	for (int i = 0; i < limit; i++)
	{
		const ScheduleItem& it = res.items[i];
		cout << left << setw(9) << it.taskId
			<< setw(9) << it.machineId
			<< setw(12) << it.processTime
			<< setw(12) << it.startTime
			<< setw(12) << it.finishTime << "\n";
	}
	if (limit < total)
		cout << "...（共 " << total << " 条记录，已折叠显示前 " << limit << " 条）\n";
}

void PrintGanttChart(const ScheduleResult& res, int m, const string& title)
{
	cout << "\n[" << title << "] 字符甘特图 (Cmax = " << fixed << setprecision(2) << res.cmax
		<< ", 平均完成时间 C_bar = " << res.avgFinish << ")\n";

	const int barWidth = 60;
	double totalTime = res.cmax > 0.0 ? res.cmax : 1.0;

	vector<vector<ScheduleItem>> byMach(m + 1);
	for (int i = 0; i < (int)res.items.size(); i++)
	{
		int mid = res.items[i].machineId;
		if (mid >= 1 && mid <= m)
			byMach[mid].push_back(res.items[i]);
	}

	for (int mid = 1; mid <= m; mid++)
	{
		string bar(barWidth, '.');
		for (int i = 0; i < (int)byMach[mid].size(); i++)
		{
			const ScheduleItem& it = byMach[mid][i];
			int sPos = (int)floor((it.startTime / totalTime) * barWidth + 1e-9);
			int ePos = (int)ceil((it.finishTime / totalTime) * barWidth - 1e-9);
			if (sPos < 0)
				sPos = 0;
			if (ePos > barWidth)
				ePos = barWidth;
			if (ePos <= sPos && sPos < barWidth)
				ePos = sPos + 1;

			char ch = (i % 2 == 0) ? '#' : '=';
			for (int p = sPos; p < ePos; p++)
				bar[p] = ch;
			if (sPos < barWidth)
				bar[sPos] = '|';
		}

		cout << "M" << setw(2) << left << mid << " [" << bar << "] ";
		for (int i = 0; i < (int)byMach[mid].size(); i++)
		{
			const ScheduleItem& it = byMach[mid][i];
			cout << "T" << it.taskId << "(" << (int)round(it.startTime) << "-" << (int)round(it.finishTime) << ")";
			if (i + 1 < (int)byMach[mid].size())
				cout << " -> ";
		}
		cout << "\n";
	}
}

bool WriteScheduleCSV(const string& path, const ScheduleResult& res)
{
	ofstream fout(path, ios::binary);
	if (!fout.is_open())
		return false;

	// UTF-8 BOM，确保 Excel 打开中文表头不乱码
	const unsigned char bom[3] = { 0xEF, 0xBB, 0xBF };
	fout.write((const char*)bom, 3);

	fout << "任务编号,设备编号,加工时间,开始时间,完成时间\r\n";
	fout << fixed << setprecision(2);
	for (int i = 0; i < (int)res.items.size(); i++)
	{
		const ScheduleItem& it = res.items[i];
		fout << it.taskId << ","
			<< it.machineId << ","
			<< it.processTime << ","
			<< it.startTime << ","
			<< it.finishTime << "\r\n";
	}
	return true;
}

bool RunBoundaryTests()
{
	cout << "\n========== 1. 边界退化情形自检 ==========\n";
	bool allPass = true;

	// (1) m = 1 时三种策略结果完全相同，且 Cmax = sum(p_i)
	{
		vector<Task> tasks = {
			{ 1, 12.0, 0.0 },
			{ 2, 5.0, 0.0 },
			{ 3, 8.0, 0.0 },
			{ 4, 3.0, 0.0 },
			{ 5, 7.0, 0.0 }
		};
		double sumP = 35.0;
		ScheduleResult sjf = RunSchedule(tasks, 1, ORDER_SJF);
		ScheduleResult ljf = RunSchedule(tasks, 1, ORDER_LJF);
		ScheduleResult rnd = RunSingleRandomSearch(tasks, 1, 200, 42);
		bool ok = fabs(sjf.cmax - sumP) < 1e-9
			&& fabs(ljf.cmax - sumP) < 1e-9
			&& fabs(rnd.cmax - sumP) < 1e-9;
		if (!ok)
			allPass = false;
		cout << "[测试 1] m = 1 退化为单机: SJF=" << sjf.cmax
			<< ", LJF=" << ljf.cmax << ", Random=" << rnd.cmax
			<< ", 理论 sum(p)=" << sumP << " -> " << (ok ? "PASS" : "FAIL") << "\n";
	}

	// (2) n <= m 时每台设备至多一个任务，Cmax = max(p_i) = LB
	{
		vector<Task> tasks = {
			{ 1, 14.0, 0.0 },
			{ 2, 9.0, 0.0 },
			{ 3, 22.0, 0.0 }
		};
		int m = 5;
		double lb = ComputeLowerBound(tasks, m);
		ScheduleResult sjf = RunSchedule(tasks, m, ORDER_SJF);
		ScheduleResult ljf = RunSchedule(tasks, m, ORDER_LJF);
		ScheduleResult rnd = RunSingleRandomSearch(tasks, m, 200, 42);

		vector<int> machCount(m + 1, 0);
		for (int i = 0; i < (int)ljf.items.size(); i++)
			machCount[ljf.items[i].machineId]++;
		bool onePerMach = true;
		for (int j = 1; j <= m; j++)
		{
			if (machCount[j] > 1)
				onePerMach = false;
		}
		bool ok = onePerMach
			&& fabs(sjf.cmax - 22.0) < 1e-9
			&& fabs(ljf.cmax - 22.0) < 1e-9
			&& fabs(rnd.cmax - 22.0) < 1e-9
			&& fabs(lb - 22.0) < 1e-9;
		if (!ok)
			allPass = false;
		cout << "[测试 2] n <= m (n=3, m=5): SJF=" << sjf.cmax
			<< ", LJF=" << ljf.cmax << ", Random=" << rnd.cmax
			<< ", LB=" << lb << " -> " << (ok ? "PASS" : "FAIL") << "\n";
	}

	// (3) 所有任务加工时间相等时三种策略结果一致
	{
		vector<Task> tasks;
		for (int i = 1; i <= 7; i++)
			tasks.push_back(Task{ i, 10.0, 0.0 });
		int m = 3;
		ScheduleResult sjf = RunSchedule(tasks, m, ORDER_SJF);
		ScheduleResult ljf = RunSchedule(tasks, m, ORDER_LJF);
		ScheduleResult rnd = RunSingleRandomSearch(tasks, m, 200, 42);
		bool ok = fabs(sjf.cmax - ljf.cmax) < 1e-9
			&& fabs(ljf.cmax - rnd.cmax) < 1e-9
			&& fabs(sjf.avgFinish - ljf.avgFinish) < 1e-9;
		if (!ok)
			allPass = false;
		cout << "[测试 3] 等长任务 (n=7, m=3, p=10): SJF=" << sjf.cmax
			<< ", LJF=" << ljf.cmax << ", Random=" << rnd.cmax
			<< " -> " << (ok ? "PASS" : "FAIL") << "\n";
	}

	cout << "边界测试总结果: " << (allPass ? "全部通过 (ALL PASS)" : "存在失败 (FAILED)") << "\n";
	return allPass;
}

void RunFileScheduleDemo(const string& filePath)
{
	cout << "\n========== 2. 文本文件读入实例调度演示 ==========\n";
	vector<Task> tasks;
	int m = 0;
	if (!LoadInstanceFromFile(filePath, tasks, m))
	{
		cout << "读取文件失败: " << filePath << "\n";
		return;
	}

	cout << "成功读入实例: " << ResolveInputPath(filePath)
		<< " (n = " << tasks.size() << ", m = " << m << ")\n";
	double lb = ComputeLowerBound(tasks, m);
	cout << "理论下界 LB = " << fixed << setprecision(2) << lb << "\n\n";

	ScheduleResult sjf = RunSchedule(tasks, m, ORDER_SJF);
	ScheduleResult ljf = RunSchedule(tasks, m, ORDER_LJF);
	vector<unsigned int> seeds = { 101, 202, 303, 404, 505, 606, 707, 808, 909, 1010 };
	double detBest = min(sjf.cmax, ljf.cmax);
	RandomSearchSummary rnd = RunMultiSeedRandomSearch(tasks, m, 2000, seeds, detBest);

	cout << PadRight("策略", 16)
		<< PadRight("Cmax", 12)
		<< PadRight("C_bar", 12)
		<< PadRight("归一化C_bar", 14)
		<< PadRight("相对LB间隙", 14)
		<< PadRight("耗时(ms)", 12) << "\n";
	cout << string(82, '-') << "\n";

	auto printRow = [&](const string& name, const ScheduleResult& r, double ms)
	{
		double normC = r.avgFinish / r.avgProcess;
		double gapLB = (r.cmax - lb) / lb;
		cout << left << setw(16) << name
			<< fixed << setprecision(2)
			<< setw(12) << r.cmax
			<< setw(12) << r.avgFinish
			<< setprecision(4)
			<< setw(14) << normC
			<< setw(14) << gapLB
			<< setprecision(3)
			<< setw(12) << ms << "\n";
	};

	printRow("SJF (SPT)", sjf, sjf.elapsedMs);
	printRow("LJF (LPT)", ljf, ljf.elapsedMs);
	printRow("Random (Best)", rnd.bestResult, rnd.totalElapsedMs);
	cout << "随机搜索 (10种子 x 2000次): 均值=" << fixed << setprecision(2) << rnd.meanCmax
		<< ", 标准差=" << rnd.stdCmax
		<< ", 已知最好值命中率=" << setprecision(1) << (rnd.hitRate * 100.0) << "%\n";

	if ((int)tasks.size() <= 30)
	{
		PrintGanttChart(sjf, m, "SJF");
		PrintGanttChart(ljf, m, "LJF");
		PrintGanttChart(rnd.bestResult, m, "Random Best");
	}

	cout << "\n[LJF 调度明细表]\n";
	PrintScheduleTable(ljf, 25);
}

void RunSmallScaleAndWorstCaseAnalysis()
{
	cout << "\n========== 3. 小规模精确最优解 OPT 对照与特例分析 ==========\n";

	// 特例 1: m=2, p=[4, 4, 8] 验证 SJF 最坏情况比值 1.5
	{
		vector<Task> tasks = { { 1, 4.0, 0.0 }, { 2, 4.0, 0.0 }, { 3, 8.0, 0.0 } };
		double optCmax = 0.0, optAvg = 0.0;
		SolveExactOPT(tasks, 2, optCmax, optAvg);
		double opt2M = SolveExactTwoMachines(tasks);
		ScheduleResult sjf = RunSchedule(tasks, 2, ORDER_SJF);
		ScheduleResult ljf = RunSchedule(tasks, 2, ORDER_LJF);

		cout << "[特例 A: m=2, p=[4,4,8]]\n";
		cout << "  全排列 OPT = " << optCmax << " (2^n划分校验=" << opt2M << ")\n";
		cout << "  SJF: Cmax = " << sjf.cmax << " (Cmax/OPT = " << fixed << setprecision(3) << sjf.cmax / optCmax
			<< "), 平均完成时间 C_bar = " << sjf.avgFinish << "\n";
		cout << "  LJF: Cmax = " << ljf.cmax << " (Cmax/OPT = " << ljf.cmax / optCmax
			<< "), 平均完成时间 C_bar = " << ljf.avgFinish << "\n";
		cout << "  结论验证: SJF 工期达到最坏界 1.5 倍 (12 vs 8)；本例两者 C_bar 恰相等，下方多组实例对比将进一步验证“SJF 输了工期、赢了平均完成时间”。\n\n";
	}

	// 特例 2: m=2, p=[3, 3, 3] 验证 LB 不可达与 LPT/LB 对比
	{
		vector<Task> tasks = { { 1, 3.0, 0.0 }, { 2, 3.0, 0.0 }, { 3, 3.0, 0.0 } };
		double lb = ComputeLowerBound(tasks, 2);
		double optCmax = 0.0, optAvg = 0.0;
		SolveExactOPT(tasks, 2, optCmax, optAvg);
		ScheduleResult ljf = RunSchedule(tasks, 2, ORDER_LJF);

		cout << "[特例 B: m=2, p=[3,3,3]]\n";
		cout << "  LB = " << fixed << setprecision(2) << lb << ", 精确 OPT = " << optCmax
			<< ", LJF(LPT) = " << ljf.cmax << "\n";
		cout << "  LPT/OPT = " << setprecision(4) << ljf.cmax / optCmax
			<< " (未超理论界 7/6=1.1667), 而 LPT/LB = " << ljf.cmax / lb
			<< " (超过 7/6, 说明不可用 LB 替代 OPT 验证 LPT 理论界)\n\n";
	}

	// 8 组小规模随机实例 (n<=8) 精确 OPT 对照
	mt19937 gen(42);
	struct SmallCase
	{
		string label;
		int m;
		int n;
		bool skewed;
	};
	vector<SmallCase> specs = {
		{ "均衡_m2_n6", 2, 6, false },
		{ "偏态_m2_n6", 2, 6, true },
		{ "均衡_m2_n8_#1", 2, 8, false },
		{ "均衡_m2_n8_#2", 2, 8, false },
		{ "偏态_m2_n8", 2, 8, true },
		{ "均衡_m3_n8", 3, 8, false },
		{ "偏态_m3_n8", 3, 8, true },
		{ "均衡_m4_n8", 4, 8, false }
	};

	vector<unsigned int> seeds = { 101, 202, 303, 404, 505, 606, 707, 808, 909, 1010 };

	cout << PadRight("实例", 17)
		<< PadRight("OPT", 8)
		<< PadRight("SJF(GapOPT)", 14)
		<< PadRight("LJF(GapOPT)", 14)
		<< PadRight("Rnd(GapOPT)", 14)
		<< PadRight("Rnd命中", 10)
		<< PadRight("SJF_Cbar", 10)
		<< PadRight("LJF_Cbar", 10) << "\n";
	cout << string(97, '-') << "\n";

	double sumSjfCmax = 0.0, sumLjfCmax = 0.0, sumSjfCbar = 0.0, sumLjfCbar = 0.0;
	for (int i = 0; i < (int)specs.size(); i++)
	{
		const SmallCase& sc = specs[i];
		vector<Task> tasks = sc.skewed ? GenerateSkewedTasks(sc.n, gen) : GenerateBalancedTasks(sc.n, gen);

		double optCmax = 0.0, optAvg = 0.0;
		SolveExactOPT(tasks, sc.m, optCmax, optAvg);

		ScheduleResult sjf = RunSchedule(tasks, sc.m, ORDER_SJF);
		ScheduleResult ljf = RunSchedule(tasks, sc.m, ORDER_LJF);
		RandomSearchSummary rnd = RunMultiSeedRandomSearch(tasks, sc.m, 1000, seeds, optCmax);

		double gapSjf = (sjf.cmax - optCmax) / optCmax;
		double gapLjf = (ljf.cmax - optCmax) / optCmax;
		double gapRnd = (rnd.bestResult.cmax - optCmax) / optCmax;

		sumSjfCmax += sjf.cmax;
		sumLjfCmax += ljf.cmax;
		sumSjfCbar += sjf.avgFinish;
		sumLjfCbar += ljf.avgFinish;

		ostringstream sSjf, sLjf, sRnd;
		sSjf << (int)round(sjf.cmax) << "(" << fixed << setprecision(3) << gapSjf << ")";
		sLjf << (int)round(ljf.cmax) << "(" << fixed << setprecision(3) << gapLjf << ")";
		sRnd << (int)round(rnd.bestResult.cmax) << "(" << fixed << setprecision(3) << gapRnd << ")";

		cout << PadRight(sc.label, 17)
			<< setw(8) << (int)round(optCmax)
			<< setw(14) << sSjf.str()
			<< setw(14) << sLjf.str()
			<< setw(14) << sRnd.str()
			<< setw(10) << (to_string((int)round(rnd.hitRate * 100)) + "%")
			<< fixed << setprecision(2)
			<< setw(10) << sjf.avgFinish
			<< setw(10) << ljf.avgFinish << "\n";
	}

	int k = (int)specs.size();
	cout << string(97, '-') << "\n";
	cout << "小规模汇总均值: SJF 平均 Cmax = " << fixed << setprecision(2) << sumSjfCmax / k
		<< " vs LJF = " << sumLjfCmax / k
		<< " | SJF 平均 C_bar = " << sumSjfCbar / k
		<< " vs LJF = " << sumLjfCbar / k << "\n";
}

void RunFullExperimentMatrix(int numSeeds, int iterPerSeed, const string& presetName)
{
	cout << "\n========== 4. 实验场景矩阵对比 (" << presetName << ": "
		<< numSeeds << " 种子 x " << iterPerSeed << " 次迭代) ==========\n";

	string outDir = PrepareOutputDir();
	string summaryPath = outDir + "/experiment_summary.csv";
	ofstream fsum(summaryPath, ios::binary);
	if (fsum.is_open())
	{
		const unsigned char bom[3] = { 0xEF, 0xBB, 0xBF };
		fsum.write((const char*)bom, 3);
		fsum << "场景分布,设备数m,任务数n,策略,Cmax均值,Cmax标准差,Cmax最好,Cmax最差,"
			<< "平均完成时间Cbar,归一化Cbar,相对下界LB间隙均值,单实例耗时ms,随机搜索最优解命中率\r\n";
	}

	mt19937 gen(42);
	vector<unsigned int> allSeeds = { 101, 202, 303, 404, 505, 606, 707, 808, 909, 1010 };
	if (numSeeds < 1)
		numSeeds = 1;
	if (numSeeds > (int)allSeeds.size())
		numSeeds = (int)allSeeds.size();
	vector<unsigned int> seeds(allSeeds.begin(), allSeeds.begin() + numSeeds);

	int mList[3] = { 2, 4, 8 };
	int nList[3] = { 20, 100, 500 };
	int instPerScenario = 10;

	bool capturedN20 = false;
	vector<Task> repN20Tasks;
	int repN20M = 4;
	ScheduleResult repN20Sjf, repN20Ljf, repN20Rnd;

	bool capturedN500 = false;
	ScheduleResult repN500Sjf, repN500Ljf, repN500Rnd;

	cout << PadRight("场景", 8)
		<< PadRight("m", 5)
		<< PadRight("n", 6)
		<< PadRight("策略", 10)
		<< PadRight("Cmax均值", 12)
		<< PadRight("标准差", 10)
		<< PadRight("C_bar", 10)
		<< PadRight("归一Cbar", 10)
		<< PadRight("Gap(LB)", 12)
		<< PadRight("耗时ms", 10)
		<< PadRight("命中率", 10) << "\n";
	cout << string(103, '-') << "\n";

	int scenarioIdx = 0;
	int totalScenarios = 2 * 3 * 3;
	auto matrixStart = chrono::steady_clock::now();

	for (int dType = 0; dType < 2; dType++)
	{
		bool isSkewed = (dType == 1);
		string distName = isSkewed ? "偏态" : "均衡";

		for (int mi = 0; mi < 3; mi++)
		{
			int m = mList[mi];
			for (int ni = 0; ni < 3; ni++)
			{
				int n = nList[ni];
				scenarioIdx++;

				vector<double> sjfCmax(instPerScenario), sjfCbar(instPerScenario), sjfNorm(instPerScenario), sjfGap(instPerScenario), sjfMs(instPerScenario);
				vector<double> ljfCmax(instPerScenario), ljfCbar(instPerScenario), ljfNorm(instPerScenario), ljfGap(instPerScenario), ljfMs(instPerScenario);
				vector<double> rndBestCmax(instPerScenario), rndMeanCmax(instPerScenario), rndWorstCmax(instPerScenario);
				vector<double> rndCbar(instPerScenario), rndNorm(instPerScenario), rndGap(instPerScenario), rndMs(instPerScenario), rndHit(instPerScenario);

				for (int idx = 0; idx < instPerScenario; idx++)
				{
					vector<Task> tasks = isSkewed ? GenerateSkewedTasks(n, gen) : GenerateBalancedTasks(n, gen);
					double lb = ComputeLowerBound(tasks, m);

					ScheduleResult sjf = RunSchedule(tasks, m, ORDER_SJF);
					ScheduleResult ljf = RunSchedule(tasks, m, ORDER_LJF);
					double detBest = min(sjf.cmax, ljf.cmax);
					RandomSearchSummary rnd = RunMultiSeedRandomSearch(tasks, m, iterPerSeed, seeds, detBest);

					sjfCmax[idx] = sjf.cmax;
					sjfCbar[idx] = sjf.avgFinish;
					sjfNorm[idx] = sjf.avgFinish / sjf.avgProcess;
					sjfGap[idx] = (sjf.cmax - lb) / lb;
					sjfMs[idx] = sjf.elapsedMs;

					ljfCmax[idx] = ljf.cmax;
					ljfCbar[idx] = ljf.avgFinish;
					ljfNorm[idx] = ljf.avgFinish / ljf.avgProcess;
					ljfGap[idx] = (ljf.cmax - lb) / lb;
					ljfMs[idx] = ljf.elapsedMs;

					rndBestCmax[idx] = rnd.bestResult.cmax;
					rndMeanCmax[idx] = rnd.meanCmax;
					rndWorstCmax[idx] = rnd.worstCmax;
					rndCbar[idx] = rnd.bestResult.avgFinish;
					rndNorm[idx] = rnd.bestResult.avgFinish / rnd.bestResult.avgProcess;
					rndGap[idx] = (rnd.bestResult.cmax - lb) / lb;
					rndMs[idx] = rnd.totalElapsedMs / numSeeds;
					rndHit[idx] = rnd.hitRate;

					if (!capturedN20 && !isSkewed && m == 4 && n == 20 && idx == 0)
					{
						capturedN20 = true;
						repN20Tasks = tasks;
						repN20Sjf = sjf;
						repN20Ljf = ljf;
						repN20Rnd = rnd.bestResult;
					}
					if (!capturedN500 && !isSkewed && m == 4 && n == 500 && idx == 0)
					{
						capturedN500 = true;
						repN500Sjf = sjf;
						repN500Ljf = ljf;
						repN500Rnd = rnd.bestResult;
					}
				}

				auto reportStrat = [&](
					const string& stratName,
					const vector<double>& cmaxVec,
					const vector<double>& cbarVec,
					const vector<double>& normVec,
					const vector<double>& gapVec,
					const vector<double>& msVec,
					double bestMeanVal,
					double worstOverride,
					double hitMeanVal,
					bool hasRandomExtras
				)
				{
					double mCmax, sCmax, minCmax, maxCmax;
					double mCbar, sTmp, mnTmp, mxTmp;
					double mNorm, mGap, mMs;
					CalcStats(cmaxVec, mCmax, sCmax, minCmax, maxCmax);
					CalcStats(cbarVec, mCbar, sTmp, mnTmp, mxTmp);
					CalcStats(normVec, mNorm, sTmp, mnTmp, mxTmp);
					CalcStats(gapVec, mGap, sTmp, mnTmp, mxTmp);
					CalcStats(msVec, mMs, sTmp, mnTmp, mxTmp);

					double finalMin = minCmax;
					double finalWorst = maxCmax;
					if (hasRandomExtras)
					{
						finalMin = bestMeanVal;
						finalWorst = worstOverride;
					}
					string hitStr = hasRandomExtras ? (to_string((int)round(hitMeanVal * 100)) + "%") : "-";

					cout << PadRight(distName, 8)
						<< left << setw(5) << m
						<< setw(6) << n
						<< setw(10) << stratName
						<< fixed << setprecision(2)
						<< setw(12) << mCmax
						<< setw(10) << sCmax
						<< setw(10) << mCbar
						<< setprecision(3)
						<< setw(10) << mNorm
						<< setprecision(4)
						<< setw(12) << mGap
						<< setprecision(3)
						<< setw(10) << mMs
						<< setw(10) << hitStr << "\n";

					if (fsum.is_open())
					{
						fsum << distName << "," << m << "," << n << "," << stratName << ","
							<< fixed << setprecision(4)
							<< mCmax << "," << sCmax << "," << finalMin << "," << finalWorst << ","
							<< mCbar << "," << mNorm << "," << mGap << "," << mMs << ",";
						if (hasRandomExtras)
							fsum << hitMeanVal << "\r\n";
						else
							fsum << "-\r\n";
					}
				};

				double rBestMean, rTmp1, rBestMin, rTmp3;
				double rTmp2, rWorstMax, rHitMean;
				CalcStats(rndBestCmax, rBestMean, rTmp1, rBestMin, rTmp3);
				CalcStats(rndWorstCmax, rTmp2, rTmp1, rTmp3, rWorstMax);
				CalcStats(rndHit, rHitMean, rTmp1, rTmp2, rTmp3);

				reportStrat("SJF", sjfCmax, sjfCbar, sjfNorm, sjfGap, sjfMs, 0.0, 0.0, 0.0, false);
				reportStrat("LJF", ljfCmax, ljfCbar, ljfNorm, ljfGap, ljfMs, 0.0, 0.0, 0.0, false);
				reportStrat("Random", rndMeanCmax, rndCbar, rndNorm, rndGap, rndMs, rBestMin, rWorstMax, rHitMean, true);

				cout << "[进度 " << scenarioIdx << "/" << totalScenarios << "] "
					<< distName << " m=" << m << " n=" << n << " 完成 (随机历次最好均值="
					<< fixed << setprecision(2) << rBestMean << ")\n";
			}
		}
	}

	auto matrixEnd = chrono::steady_clock::now();
	double totalSec = chrono::duration<double>(matrixEnd - matrixStart).count();
	cout << string(107, '-') << "\n";
	cout << "注：上表 Gap(LB) = (Cmax - LB) / LB 为相对理论下界的间隙，并非相对最优解 OPT 的间隙。\n";
	cout << "全矩阵 180 组实例总耗时: " << fixed << setprecision(2) << totalSec << " 秒\n";

	if (fsum.is_open())
	{
		fsum.close();
		cout << "已导出统计汇总表: " << summaryPath << "\n";
	}

	if (capturedN20)
	{
		cout << "\n---------- 代表性实例 (均衡, m=4, n=20, 第1组) 甘特图与收敛曲线 ----------\n";
		PrintGanttChart(repN20Sjf, repN20M, "代表性实例 n=20 - SJF");
		PrintGanttChart(repN20Ljf, repN20M, "代表性实例 n=20 - LJF");
		PrintGanttChart(repN20Rnd, repN20M, "代表性实例 n=20 - Random Best");

		vector<CurvePoint> curve;
		ScheduleResult curveBest = RunSingleRandomSearch(repN20Tasks, repN20M, 100000, 2026, &curve);
		cout << "\n[代表性实例 n=20 随机搜索 10^5 次迭代收敛曲线 (种子=2026, LJF="
			<< fixed << setprecision(2) << repN20Ljf.cmax << ")]\n";
		cout << PadRight("迭代次数", 14) << PadRight("当前最优Cmax", 14) << "\n";
		cout << string(28, '-') << "\n";

		string curvePath = outDir + "/random_curve_n20.csv";
		ofstream fcurve(curvePath, ios::binary);
		if (fcurve.is_open())
		{
			const unsigned char bom[3] = { 0xEF, 0xBB, 0xBF };
			fcurve.write((const char*)bom, 3);
			fcurve << "迭代次数,当前最优Cmax\r\n";
		}

		for (int i = 0; i < (int)curve.size(); i++)
		{
			cout << left << setw(14) << curve[i].iter
				<< fixed << setprecision(2) << setw(14) << curve[i].bestCmax << "\n";
			if (fcurve.is_open())
				fcurve << curve[i].iter << "," << fixed << setprecision(2) << curve[i].bestCmax << "\r\n";
		}
		if (fcurve.is_open())
		{
			fcurve.close();
			cout << "已导出收敛曲线 CSV: " << curvePath << " (最终最好=" << curveBest.cmax << ")\n";
		}
	}

	if (capturedN500)
	{
		string pSjf = outDir + "/schedule_n500_sjf.csv";
		string pLjf = outDir + "/schedule_n500_ljf.csv";
		string pRnd = outDir + "/schedule_n500_random.csv";
		WriteScheduleCSV(pSjf, repN500Sjf);
		WriteScheduleCSV(pLjf, repN500Ljf);
		WriteScheduleCSV(pRnd, repN500Rnd);
		cout << "已导出 n=500 代表性实例调度方案明细 CSV:\n"
			<< "  - " << pSjf << "\n"
			<< "  - " << pLjf << "\n"
			<< "  - " << pRnd << "\n";
	}
}

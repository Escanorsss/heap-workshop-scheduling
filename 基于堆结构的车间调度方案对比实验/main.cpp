#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

#include "experiment.h"
#include <iostream>
#include <sstream>
#include <string>

using namespace std;

// Windows 控制台切到 UTF-8（代码页 65001），避免中文输出乱码
static void SetupConsoleUTF8()
{
#ifdef _WIN32
	SetConsoleOutputCP(65001);
	SetConsoleCP(65001);
#endif
}

static void PrintMenu()
{
	cout << "\n==========================================================\n";
	cout << "       基于堆结构的车间调度方案对比实验系统 (题目 4)\n";
	cout << "==========================================================\n";
	cout << "  1. 运行边界退化情形自检 (m=1, n<=m, 等长任务)\n";
	cout << "  2. 从文本文件读入实例并调度 (输入路径或回车使用默认示例)\n";
	cout << "  3. 运行小规模精确最优解 OPT 对照与特例分析\n";
	cout << "  4. 运行实验场景矩阵 - 中配档 (180组 x 10种子 x 10^4次迭代)\n";
	cout << "  5. 运行实验场景矩阵 - 顶配档 (180组 x 10种子 x 10^5次迭代)\n";
	cout << "  6. 运行实验场景矩阵 - 快速演示档 (180组 x 5种子 x 10^3次迭代)\n";
	cout << "  7. 一键运行全部验证 + 中配档完整实验\n";
	cout << "  0. 退出程序\n";
	cout << "----------------------------------------------------------\n";
	cout << "请选择操作编号: ";
}

static void PrintUsage()
{
	cout << "支持的命令行参数:\n"
		<< "  --check   运行边界自检 + 示例文件调度 + 小规模 OPT 对照\n"
		<< "  --fast    以上全部 + 快速演示档矩阵 (5种子 x 10^3次迭代)\n"
		<< "  --medium  以上全部 + 中配档矩阵 (10种子 x 10^4次迭代，推荐)\n"
		<< "  --max     仅运行顶配档矩阵 (10种子 x 10^5次迭代，建议 Release)\n"
		<< "  --help    显示本帮助信息\n";
}

// 解析菜单输入编号，非法输入返回 -1（避免程序因输错字符崩溃）
static int ParseMenuChoice(const string& line)
{
	istringstream iss(line);
	int choice = -1;
	char extra = '\0';
	if (!(iss >> choice) || (iss >> extra))
		return -1;
	return choice;
}

int main(int argc, char* argv[])
{
	SetupConsoleUTF8();

	// 支持命令行参数直跑（方便脚本验证或录演示视频）
	if (argc > 1)
	{
		string arg = argv[1];
		if (arg == "--help" || arg == "-h")
		{
			PrintUsage();
			return 0;
		}
		else if (arg == "--check")
		{
			bool ok = RunBoundaryTests();
			RunFileScheduleDemo("data/sample_n20_m4.txt");
			RunSmallScaleAndWorstCaseAnalysis();
			return ok ? 0 : 1;
		}
		else if (arg == "--fast")
		{
			bool ok = RunBoundaryTests();
			RunFileScheduleDemo("data/sample_n20_m4.txt");
			RunSmallScaleAndWorstCaseAnalysis();
			RunFullExperimentMatrix(5, 1000, "快速演示档");
			return ok ? 0 : 1;
		}
		else if (arg == "--medium")
		{
			bool ok = RunBoundaryTests();
			RunFileScheduleDemo("data/sample_n20_m4.txt");
			RunSmallScaleAndWorstCaseAnalysis();
			RunFullExperimentMatrix(10, 10000, "中配档");
			return ok ? 0 : 1;
		}
		else if (arg == "--max")
		{
			RunFullExperimentMatrix(10, 100000, "顶配档");
			return 0;
		}
		else
		{
			cout << "未知参数: " << arg << "\n";
			PrintUsage();
			return 1;
		}
	}

	// 交互式菜单主循环
	while (true)
	{
		PrintMenu();
		string choiceLine;
		if (!getline(cin, choiceLine))
			break;
		if (choiceLine.empty())
			continue;

		int choice = ParseMenuChoice(choiceLine);
		if (choice == 0)
		{
			cout << "已退出程序。\n";
			break;
		}
		else if (choice == 1)
		{
			RunBoundaryTests();
		}
		else if (choice == 2)
		{
			cout << "请输入实例文件路径 (直接回车默认读取 data/sample_n20_m4.txt): ";
			string path;
			getline(cin, path);
			if (path.empty())
				path = "data/sample_n20_m4.txt";
			RunFileScheduleDemo(path);
		}
		else if (choice == 3)
		{
			RunSmallScaleAndWorstCaseAnalysis();
		}
		else if (choice == 4)
		{
			RunFullExperimentMatrix(10, 10000, "中配档");
		}
		else if (choice == 5)
		{
			cout << "提示：顶配档将执行 1.8 亿次调度，建议在 Release x64 下运行。\n";
			RunFullExperimentMatrix(10, 100000, "顶配档");
		}
		else if (choice == 6)
		{
			RunFullExperimentMatrix(5, 1000, "快速演示档");
		}
		else if (choice == 7)
		{
			RunBoundaryTests();
			RunFileScheduleDemo("data/sample_n20_m4.txt");
			RunSmallScaleAndWorstCaseAnalysis();
			RunFullExperimentMatrix(10, 10000, "中配档");
		}
		else
		{
			cout << "无效选项，请重新输入。\n";
		}
	}

	return 0;
}

#pragma once
#include "scheduler.h"
#include <string>
#include <vector>

using namespace std;

// 文件路径定位与文本实例读入
string ResolveInputPath(const string& relPath);
string PrepareOutputDir();
bool LoadInstanceFromFile(const string& path, vector<Task>& tasks, int& m);

// 调度明细打印、字符甘特图与 CSV 导出
void PrintScheduleTable(const ScheduleResult& res, int maxRows = 30);
void PrintGanttChart(const ScheduleResult& res, int m, const string& title);
bool WriteScheduleCSV(const string& path, const ScheduleResult& res);

// 四大演示与实验入口
bool RunBoundaryTests();
void RunFileScheduleDemo(const string& filePath);
void RunSmallScaleAndWorstCaseAnalysis();
void RunFullExperimentMatrix(int numSeeds, int iterPerSeed, const string& presetName);

#pragma once
#include "scheduler.h"
#include <string>
#include <vector>

using namespace std;

string ResolveInputPath(const string& relPath);
string PrepareOutputDir();

bool LoadInstanceFromFile(const string& path, vector<Task>& tasks, int& m);

void PrintScheduleTable(const ScheduleResult& res, int maxRows = 30);
void PrintGanttChart(const ScheduleResult& res, int m, const string& title);
bool WriteScheduleCSV(const string& path, const ScheduleResult& res);

bool RunBoundaryTests();
void RunFileScheduleDemo(const string& filePath);
void RunSmallScaleAndWorstCaseAnalysis();
void RunFullExperimentMatrix(int numSeeds, int iterPerSeed, const string& presetName);

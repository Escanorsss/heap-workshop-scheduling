#pragma once
#include <vector>

using namespace std;

struct Task
{
	int id;
	double p;
	double priority;
};

struct Machine
{
	int id;
	double availableTime;
};

enum TaskOrder
{
	ORDER_SJF,
	ORDER_LJF,
	ORDER_RANDOM
};

struct TaskHeap
{
	vector<Task> data;
	TaskOrder order;

	void Init(TaskOrder ord);
	void Build(const vector<Task>& tasks, TaskOrder ord);
	bool Empty() const;
	int Size() const;
	void Push(const Task& t);
	Task Pop();

	void SiftUp(int idx);
	void SiftDown(int idx);
};

struct MachineHeap
{
	vector<Machine> data;

	void Init();
	void Build(int m);
	bool Empty() const;
	int Size() const;
	void Push(const Machine& mach);
	Machine Pop();

	void SiftUp(int idx);
	void SiftDown(int idx);
};

#include "heap.h"

static bool TaskBetter(const Task& a, const Task& b, TaskOrder order)
{
	if (order == ORDER_SJF)
	{
		if (a.p != b.p)
			return a.p < b.p;
		return a.id < b.id;
	}
	else if (order == ORDER_LJF)
	{
		if (a.p != b.p)
			return a.p > b.p;
		return a.id < b.id;
	}
	else
	{
		if (a.priority != b.priority)
			return a.priority > b.priority;
		return a.id < b.id;
	}
}

static bool MachineBetter(const Machine& a, const Machine& b)
{
	if (a.availableTime != b.availableTime)
		return a.availableTime < b.availableTime;
	return a.id < b.id;
}

void TaskHeap::Init(TaskOrder ord)
{
	order = ord;
	data.clear();
	data.push_back(Task{ 0, 0.0, 0.0 });
}

void TaskHeap::Build(const vector<Task>& tasks, TaskOrder ord)
{
	Init(ord);
	for (int i = 0; i < (int)tasks.size(); i++)
		data.push_back(tasks[i]);
	int n = Size();
	for (int i = n / 2; i >= 1; i--)
		SiftDown(i);
}

bool TaskHeap::Empty() const
{
	return Size() == 0;
}

int TaskHeap::Size() const
{
	return (int)data.size() - 1;
}

void TaskHeap::Push(const Task& t)
{
	data.push_back(t);
	SiftUp(Size());
}

Task TaskHeap::Pop()
{
	Task top = data[1];
	int n = Size();
	data[1] = data[n];
	data.pop_back();
	if (Size() > 0)
		SiftDown(1);
	return top;
}

void TaskHeap::SiftUp(int idx)
{
	while (idx > 1)
	{
		int parent = idx / 2;
		if (TaskBetter(data[idx], data[parent], order))
		{
			Task tmp = data[idx];
			data[idx] = data[parent];
			data[parent] = tmp;
			idx = parent;
		}
		else
			break;
	}
}

void TaskHeap::SiftDown(int idx)
{
	int n = Size();
	while (idx * 2 <= n)
	{
		int left = idx * 2;
		int right = left + 1;
		int best = left;
		if (right <= n && TaskBetter(data[right], data[left], order))
			best = right;
		if (TaskBetter(data[best], data[idx], order))
		{
			Task tmp = data[idx];
			data[idx] = data[best];
			data[best] = tmp;
			idx = best;
		}
		else
			break;
	}
}

void MachineHeap::Init()
{
	data.clear();
	data.push_back(Machine{ 0, 0.0 });
}

void MachineHeap::Build(int m)
{
	Init();
	for (int i = 1; i <= m; i++)
		data.push_back(Machine{ i, 0.0 });
	for (int i = m / 2; i >= 1; i--)
		SiftDown(i);
}

bool MachineHeap::Empty() const
{
	return Size() == 0;
}

int MachineHeap::Size() const
{
	return (int)data.size() - 1;
}

void MachineHeap::Push(const Machine& mach)
{
	data.push_back(mach);
	SiftUp(Size());
}

Machine MachineHeap::Pop()
{
	Machine top = data[1];
	int n = Size();
	data[1] = data[n];
	data.pop_back();
	if (Size() > 0)
		SiftDown(1);
	return top;
}

void MachineHeap::SiftUp(int idx)
{
	while (idx > 1)
	{
		int parent = idx / 2;
		if (MachineBetter(data[idx], data[parent]))
		{
			Machine tmp = data[idx];
			data[idx] = data[parent];
			data[parent] = tmp;
			idx = parent;
		}
		else
			break;
	}
}

void MachineHeap::SiftDown(int idx)
{
	int n = Size();
	while (idx * 2 <= n)
	{
		int left = idx * 2;
		int right = left + 1;
		int best = left;
		if (right <= n && MachineBetter(data[right], data[left]))
			best = right;
		if (MachineBetter(data[best], data[idx]))
		{
			Machine tmp = data[idx];
			data[idx] = data[best];
			data[best] = tmp;
			idx = best;
		}
		else
			break;
	}
}

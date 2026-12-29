#include "heap.h"

// ============================================================
// 比较规则（含平局打破规则）：返回 true 表示 a 应该排在 b 前面
// 固定平局规则后，相同输入下的调度结果才能严格复现
// ============================================================

static bool TaskBetter(const Task& a, const Task& b, TaskOrder order)
{
	if (order == ORDER_SJF)
	{
		if (a.p != b.p)
			return a.p < b.p; // 加工时间短者优先
		return a.id < b.id;   // 平局时任务编号小者优先
	}
	else if (order == ORDER_LJF)
	{
		if (a.p != b.p)
			return a.p > b.p; // 加工时间长者优先
		return a.id < b.id;
	}
	else
	{
		if (a.priority != b.priority)
			return a.priority > b.priority; // 随机权重高者优先
		return a.id < b.id;
	}
}

static bool MachineBetter(const Machine& a, const Machine& b)
{
	if (a.availableTime != b.availableTime)
		return a.availableTime < b.availableTime; // 空闲时刻早者优先
	return a.id < b.id;                           // 平局时设备编号小者优先
}

// ============================================================
// TaskHeap 实现（1-based 完全二叉树：父=idx/2，左子=2*idx，右子=2*idx+1）
// ============================================================

void TaskHeap::Init(TaskOrder ord)
{
	order = ord;
	data.clear();
	data.push_back(Task{ 0, 0.0, 0.0 }); // data[0] 作为占位哨兵，有效元素从下标 1 开始
}

void TaskHeap::Build(const vector<Task>& tasks, TaskOrder ord)
{
	Init(ord);
	data.reserve(tasks.size() + 1);
	for (int i = 0; i < (int)tasks.size(); i++)
		data.push_back(tasks[i]);

	// Floyd 建堆：从最后一个非叶子节点 n/2 逆序向下调整，总时间复杂度 O(n)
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
	if (Empty())
		return Task{ 0, 0.0, 0.0 };

	Task top = data[1];
	int n = Size();
	data[1] = data[n]; // 用最后一个元素填补堆顶，再向下调整恢复堆性质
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

// ============================================================
// MachineHeap 实现（设备最小堆：始终保持 m 台设备）
// ============================================================

void MachineHeap::Init()
{
	data.clear();
	data.push_back(Machine{ 0, 0.0 }); // data[0] 占位
}

void MachineHeap::Build(int m)
{
	Init();
	data.reserve(m + 1);
	for (int i = 1; i <= m; i++)
		data.push_back(Machine{ i, 0.0 }); // 初始时刻所有设备均在 0 时刻空闲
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
	if (Empty())
		return Machine{ 0, 0.0 };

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

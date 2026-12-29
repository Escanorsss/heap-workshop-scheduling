#pragma once
#include <vector>

using namespace std;

// ============================================================
// 模块 1：底层堆数据结构（任务堆 TaskHeap + 设备最小堆 MachineHeap）
// 说明：均采用 1-based 动态数组实现完全二叉树（下标 0 作为哨兵占位）
// ============================================================

struct Task
{
	int id;          // 任务编号（从 1 开始，用于平局次级排序）
	double p;        // 加工时间 p_i
	double priority; // 随机搜索时赋予的优先级权重 U[0, 1)
};

struct Machine
{
	int id;               // 设备编号（从 1 开始，平局时选编号更小的设备）
	double availableTime; // 当前最早空闲时刻 A_j
};

// 任务出堆顺序（三种调度策略的唯一区别）
enum TaskOrder
{
	ORDER_SJF,    // 短任务优先（最小堆，按 p_i 从小到大）
	ORDER_LJF,    // 长任务优先（最大堆，按 p_i 从大到小）
	ORDER_RANDOM  // 随机优先级（最大堆，按 priority 从大到小）
};

struct TaskHeap
{
	vector<Task> data; // 堆数组：data[1..n] 存放有效元素，data[0] 占位
	TaskOrder order;

	void Init(TaskOrder ord);
	void Build(const vector<Task>& tasks, TaskOrder ord); // Floyd 自底向上 O(n) 建堆
	bool Empty() const;
	int Size() const;
	void Push(const Task& t);
	Task Pop();

	void SiftUp(int idx);   // 向上调整（插入后维护堆性质）
	void SiftDown(int idx); // 向下调整（建堆/删除堆顶后维护堆性质）
};

struct MachineHeap
{
	vector<Machine> data; // 设备最小堆：堆顶永远是最早空闲的设备

	void Init();
	void Build(int m); // 初始化 m 台设备（空闲时刻均为 0）并建堆
	bool Empty() const;
	int Size() const;
	void Push(const Machine& mach);
	Machine Pop();

	void SiftUp(int idx);
	void SiftDown(int idx);
};

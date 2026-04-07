#include <iostream>
#include <cassert>
#include <chrono>
#include <vector>

#include "MemoryPool.h"
#include "StackAlloc.h"

#define ELEMS 1000000   // 单个测试周期的总操作次数（push+pop各一百万）
#define REPS 50         // 重复测试轮数，取平均性能

int main()
{
    // 测试1：StackAlloc 使用默认 std::allocator
    StackAlloc<int> stackDefault;
    std::cout << "StackAlloc默认分配器测试" << std::endl;
    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < REPS; ++i)
    {
        assert(stackDefault.empty());
        // 交替执行 push 和 pop，保持栈最终为空
        for (int j = 0; j < ELEMS / 4; ++j)
        {
            stackDefault.push(j);
            stackDefault.push(j);
            stackDefault.push(j);
            stackDefault.push(j);
        }
        for (int k = 0; k < ELEMS / 4; ++k)
        {
            stackDefault.pop();
            stackDefault.pop();
            stackDefault.pop();
            stackDefault.pop();
        }
    }
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    std::cout << "StackAlloc默认分配器用时" << std::endl;
    std::cout << elapsed.count() << std::endl;

    // 测试2：StackAlloc 使用自定义 MemoryPool 分配器
    StackAlloc<int, MemoryPool<int>> stackpool;
    std::cout << "StackAlloc内存池分配器测试" << std::endl;
    start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < REPS; ++i)
    {
        assert(stackpool.empty());
        for (int j = 0; j < ELEMS / 4; ++j)
        {
            stackpool.push(j);
            stackpool.push(j);
            stackpool.push(j);
            stackpool.push(j);
        }
        for (int k = 0; k < ELEMS / 4; ++k)
        {
            stackpool.pop();
            stackpool.pop();
            stackpool.pop();
            stackpool.pop();
        }
    }
    end = std::chrono::high_resolution_clock::now();
    elapsed = end - start;
    std::cout << "StackAlloc内存池分配器用时" << std::endl;
    std::cout << elapsed.count() << std::endl;

    // 测试3：std::vector 默认分配器（作为性能基准）
    std::vector<int> stackVector;
    std::cout << "Vector默认分配器测试" << std::endl;
    start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < REPS; ++i)
    {
        assert(stackVector.empty());
        for (int j = 0; j < ELEMS / 4; ++j)
        {
            stackVector.push_back(i);
            stackVector.push_back(i);
            stackVector.push_back(i);
            stackVector.push_back(i);
        }
        for (int k = 0; k < ELEMS / 4; ++k)
        {
            stackVector.pop_back();
            stackVector.pop_back();
            stackVector.pop_back();
            stackVector.pop_back();
        }
    }
    end = std::chrono::high_resolution_clock::now();
    elapsed = end - start;
    std::cout << "Vector默认分配器用时" << std::endl;
    std::cout << elapsed.count() << std::endl;

    return 0;
}
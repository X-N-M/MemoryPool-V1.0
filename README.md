# MemoryPool

C++11 定长内存池，可作为 STL 分配器，通过自由链表复用槽位，减少系统调用。

## 特性

- 定长分配，无内存碎片
- 自由链表复用，分配/释放 O(1)
- 内存自动对齐
- 兼容 C++ 分配器接口（单对象分配），适用于节点式容器（如 std::list、std::map、自定义 StackAlloc）
- 单次内存块申请，减少 `new`/`delete` 调用

## 快速开始

### 编译（CMake）

```bash
git clone https://github.com/X-N-M/MemoryPool-V1.0.git
cd MemoryPool
mkdir build && cd build
cmake ..
cmake --build . --config Release
./Release/benchmark.exe
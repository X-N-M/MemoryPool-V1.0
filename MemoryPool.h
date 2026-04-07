#pragma once

#include <climits>
#include <cstddef>
#include <algorithm>

// 定长对象内存池，减少系统调用，配合自由链表复用槽位
template<class T, size_t Blocksize = 4096>
class MemoryPool
{
public:
    // 标准分配器接口 (符合 C++ Allocator 要求)
    using value_type = T;
    using pointer = T*;
    using reference = T&;
    using const_pointer = const T*;
    using const_reference = const T&;
    using size_type = size_t;
    using difference_type = ptrdiff_t;
    using propagate_on_container_copy_assignment = std::false_type;
    using propagate_on_container_move_assignment = std::true_type;
    using propagate_on_container_swap = std::true_type;

  
    MemoryPool() noexcept;
    MemoryPool(const MemoryPool& memorypool) noexcept;
    MemoryPool(MemoryPool&& memorypool) noexcept;
    template<class U> MemoryPool(const MemoryPool<U>& memorypool) noexcept;
    ~MemoryPool() noexcept;

    MemoryPool& operator=(const MemoryPool& memorypool) = delete;
    MemoryPool& operator=(MemoryPool&& memorypool) noexcept;

    template<typename U>
    struct rebind
    {
        using other = MemoryPool<U>;
    };

    pointer address(reference x) const noexcept;
    const_pointer address(const_reference x) const noexcept;

    // 分配 n 个元素的内存（实际只支持 n==1，但保持标准分配器接口）
    pointer allocate(size_type n = 1, const_pointer hint = 0);
    // 归还内存到空闲链表，不真正释放块
    void deallocate(pointer p, size_type n = 1);

    size_type max_size() noexcept;

    template<class U, class... Args>
    void construct(U* p, Args&&... args);
    template<class U>
    void destroy(U* p);

    // 便利接口：分配+构造
    template<class... Args>
    pointer newElement(Args&&... args);
    // 便利接口：析构+释放
    void deleteElement(pointer p);

private:
    // 槽位联合体：已分配时存放对象，空闲时存放 next 指针，避免额外内存开销，实现内存的复用
    union Slot_ {
        value_type element;
        Slot_* next;
    };

    using slot_type = Slot_;
    using slot_pointer = Slot_*;
    using data_pointer = char*;

    slot_pointer currentBlock_;   // 当前内存块首地址（用于析构时释放）
    slot_pointer currentSlot_;    // 当前块中下一个可分配槽位
    slot_pointer freeSlot_;       // 空闲槽链表头
    slot_pointer lastSlot_;       // 当前块末尾（用于判断是否需新块）

    // 计算为了对齐到 align 所需填充的字节数
    size_type padPointer(data_pointer p, size_type align) const noexcept;
    // 分配一个新内存块，分割成槽位并加入空闲链表
    void allocateBlock();

    static_assert(Blocksize >= 2 * sizeof(slot_type), "Blocksize too small");
};

#include "MemoryPool.tcc"

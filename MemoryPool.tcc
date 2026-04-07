#pragma once

// 默认构造函数：所有指针置空
template<class T, size_t Blocksize>
inline MemoryPool<T, Blocksize>::MemoryPool() noexcept
{
    currentBlock_ = nullptr;
    currentSlot_ = nullptr;
    freeSlot_ = nullptr;
    lastSlot_ = nullptr;
}

// 拷贝构造：委托给默认构造（内存池通常不拷贝，这里只是占位）
template<class T, size_t Blocksize>
inline MemoryPool<T, Blocksize>::MemoryPool(const MemoryPool& memorypool) noexcept
    : MemoryPool()
{
}

// 异构拷贝构造：同样委托默认构造
template<class T, size_t Blocksize>
template<class U>
inline MemoryPool<T, Blocksize>::MemoryPool(const MemoryPool<U>& memorypool) noexcept
    : MemoryPool()
{
}

// 移动构造：窃取原内存池的资源
template<class T, size_t Blocksize>
MemoryPool<T, Blocksize>::MemoryPool(MemoryPool&& memorypool) noexcept
{
    currentBlock_ = memorypool.currentBlock_;
    memorypool.currentBlock_ = nullptr;
    currentSlot_ = memorypool.currentSlot_;
    freeSlot_ = memorypool.freeSlot_;
    lastSlot_ = memorypool.lastSlot_;
}

// 移动赋值：交换资源，原对象置空
template<class T, size_t Blocksize>
MemoryPool<T, Blocksize>&
MemoryPool<T, Blocksize>::operator=(MemoryPool&& memorypool) noexcept
{
    if (&memorypool != this)
    {
        std::swap(currentBlock_, memorypool.currentBlock_);
        currentSlot_ = memorypool.currentSlot_;
        freeSlot_ = memorypool.freeSlot_;
        lastSlot_ = memorypool.lastSlot_;
    }
    return *this;
}

// 计算从 p 开始到满足对齐边界所需的填充字节数
template<class T, size_t Blocksize>
inline typename MemoryPool<T, Blocksize>::size_type
MemoryPool<T, Blocksize>::padPointer(data_pointer p, size_type align) const noexcept
{
    uintptr_t result = reinterpret_cast<uintptr_t>(p);
    return ((align - result) % align);
}

// 分配一个新内存块，插入 block 链表头部，并初始化槽位范围
template<class T, size_t Blocksize>
void MemoryPool<T, Blocksize>::allocateBlock()
{
    data_pointer newBlock = reinterpret_cast<data_pointer>(operator new(Blocksize));
    // 块首存储指向下一个块的指针（头插法）
    reinterpret_cast<slot_pointer>(newBlock)->next = currentBlock_;
    currentBlock_ = reinterpret_cast<slot_pointer>(newBlock);

    data_pointer bodyBlock = newBlock + sizeof(slot_pointer);
    size_type bodyPadding = padPointer(bodyBlock, alignof(slot_type));
    currentSlot_ = reinterpret_cast<slot_pointer>(bodyBlock + bodyPadding);
    lastSlot_ = reinterpret_cast<slot_pointer>(newBlock + Blocksize - sizeof(slot_type) + 1);
}

// 分配一个槽位：优先从自由链表取，否则从当前块取，块用尽则分配新块
template<class T, size_t Blocksize>
typename MemoryPool<T, Blocksize>::pointer
MemoryPool<T, Blocksize>::allocate(size_type n, const_pointer hint)
{
    if (freeSlot_ != nullptr)
    {
        pointer result = reinterpret_cast<pointer>(freeSlot_);
        freeSlot_ = freeSlot_->next;
        return result;
    }
    else
    {
        if (currentSlot_ >= lastSlot_) allocateBlock();
        return reinterpret_cast<pointer>(currentSlot_++);
    }
}

// 释放槽位：头插回自由链表（不真正释放内存块）
template<class T, size_t Blocksize>
inline void MemoryPool<T, Blocksize>::deallocate(pointer p, size_type n)
{
    if (p != nullptr)
    {
        reinterpret_cast<slot_pointer>(p)->next = freeSlot_;
        freeSlot_ = reinterpret_cast<slot_pointer>(p);
    }
}

// 在已分配内存上构造对象（placement new）
template<class T, size_t Blocksize>
template<class U, class... Args>
inline void MemoryPool<T, Blocksize>::construct(U* p, Args&&... args)
{
    new (p) U(std::forward<Args>(args)...);
}

// 显式调用析构函数
template<class T, size_t Blocksize>
template<class U>
inline void MemoryPool<T, Blocksize>::destroy(U* p)
{
    p->~U();
}

// 便利函数：分配 + 构造
template<class T, size_t Blocksize>
template<class... Args>
inline typename MemoryPool<T, Blocksize>::pointer
MemoryPool<T, Blocksize>::newElement(Args&&... args)
{
    pointer result = allocate();
    construct<value_type>(result, std::forward<Args>(args)...);
    return result;
}

// 便利函数：析构 + 释放
template <class T, size_t Blocksize>
inline void MemoryPool<T, Blocksize>::deleteElement(pointer p)
{
    if (p != nullptr)
    {
        destroy(p);
        deallocate(p);
    }
}

// 估算最大可分配对象数（受地址空间限制）
template <class T, size_t Blocksize>
inline typename MemoryPool<T, Blocksize>::size_type
MemoryPool<T, Blocksize>::max_size() noexcept
{
    size_type maxBlocks = -1 / Blocksize;
    return (Blocksize - sizeof(data_pointer)) / sizeof(slot_type) * maxBlocks;
}

// 获取对象地址
template <class T, size_t Blocksize>
inline typename MemoryPool<T, Blocksize>::pointer
MemoryPool<T, Blocksize>::address(reference x) const noexcept
{
    return &x;
}

template <class T, size_t Blocksize>
inline typename MemoryPool<T, Blocksize>::const_pointer
MemoryPool<T, Blocksize>::address(const_reference x) const noexcept
{
    return &x;
}

// 析构：释放所有内存块
template<class T, size_t Blocksize>
MemoryPool<T, Blocksize>::~MemoryPool() noexcept
{
    while (currentBlock_ != nullptr)
    {
        slot_pointer prev = currentBlock_;
        currentBlock_ = currentBlock_->next;
        operator delete(reinterpret_cast<void*>(prev));
    }
}
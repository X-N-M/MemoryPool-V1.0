#pragma once
#include <memory>

// 栈节点，单向链接前驱节点
template <typename T>
struct StackNode_
{
    T data;
    StackNode_* prev;
};

// 基于分配器的链式栈，可自定义内存分配策略（默认 std::allocator）
template <class T, class Alloc = std::allocator<T>>
class StackAlloc
{
public:
    using Node = StackNode_<T>;
    // rebind 将元素分配器转换为节点分配器
    using allocator = typename Alloc::template rebind<Node>::other;

    StackAlloc() : head_(nullptr) {}

    ~StackAlloc() { clear(); }

    bool empty() const { return head_ == nullptr; }

    // 释放所有节点
    void clear()
    {
        Node* curr = head_;
        while (curr != nullptr)
        {
            Node* tmp = curr->prev;
            allocator_.destroy(curr);
            allocator_.deallocate(curr, 1);
            curr = tmp;
        }
        head_ = nullptr;
    }

    // 入栈：分配并构造新节点
    void push(T element)
    {
        Node* newNode = allocator_.allocate(1);
        allocator_.construct(newNode, Node{});
        newNode->data = element;
        newNode->prev = head_;
        head_ = newNode;
    }

    // 出栈：返回栈顶元素，释放节点
    T pop()
    {
        T result = head_->data;
        Node* tmp = head_->prev;
        allocator_.destroy(head_);
        allocator_.deallocate(head_, 1);
        head_ = tmp;
        return result;
    }

    T top() const { return head_->data; }

private:
    allocator allocator_;
    Node* head_;
};
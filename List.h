#pragma once
#include <cstddef>
#include <initializer_list>
#include <type_traits>
#include <utility>
#include <iostream>
#include <stdexcept>
#include <iterator>
#include <concepts>

template <typename T>
class List;

template <typename T, bool IsConst = false>
class ListIterator;

struct NodeBase {
    NodeBase* prev = nullptr;
    NodeBase* next = nullptr;
};

template<typename T>
struct Node : NodeBase {
    T data;
};

template <typename T>
class List
{
private:
    std::size_t size_;
    NodeBase endNode;
    
public:
    using iterator = ListIterator<T, false>;
    using const_iterator = ListIterator<T, true>;

    // конструкторы //


    // конструктор по умолчанию
    List() : size_(0) {
        endNode.prev = &endNode;
        endNode.next = &endNode;
    }

    // конструктор по размеру
    explicit List(std::size_t size) :  List() {
        for (std::size_t i = 0; i < size; ++i) {
            push_back(T());
        }
    }
    explicit List(std::size_t size, const T& value) :  List() {
        for (std::size_t i = 0; i < size; ++i) {
            push_back(value);
        }
    }

    // конструктор при передаче списка элементов
    List(std::initializer_list<T> list) : List() {
        for (const auto& el : list) push_back(el);
    }

    // swap
    void swap(List& other) noexcept
    {
        std::swap(endNode, other.endNode);          // обмениваем два узла
        std::swap(size_, other.size_);          // обмениваем размеры

        if (size_ == 0) {
        endNode.next = &endNode;
        endNode.prev = &endNode;
    } else {
        endNode.next->prev = &endNode;
        endNode.prev->next = &endNode;
    }

    if (other.size_ == 0) {
        other.endNode.next = &other.endNode;
        other.endNode.prev = &other.endNode;
    } else {
        other.endNode.next->prev = &other.endNode;
        other.endNode.prev->next = &other.endNode;
    }
    }

    // конструктор копирования
    List(const List<T>& list) : List() {
        std::size_t i=0;
        auto it = list.begin();
        for (; i < list.size_; ++i) {
            push_back(*it);
            it++;
        }
    }

    // конструктор перемещения
    List(List<T>&& list) noexcept : List() {
        swap(list);
    }

    // конструктор копирования присваивания
    List& operator=(const List<T>& list) {
        if (this == &list) {
            return *this;
        }
        List<T> copy{list};
        swap(copy);
        return *this;
    }

    // конструктор перемещения присваивания
    List& operator=(List&& list) noexcept {
        if (this == &list) {
            return *this;
        }
        swap(list);
        list.clear();
        return *this;
    }

    // Деструктор //
    ~List() {
        clear();
    }
    void clear() noexcept {
    NodeBase* curr = endNode.next;
        while (curr != &endNode) {
            NodeBase* next_node = curr->next;
            delete static_cast<Node<T>*>(curr);
            curr = next_node;
        }
        endNode.prev = &endNode;
        endNode.next = &endNode;
        size_ = 0;
    }

    std::size_t size() const {return size_;}
    bool empty() const {return size_ == 0;}
    

    // добавление и удаление элементов //

    iterator begin() noexcept { return iterator(endNode.next); }
    iterator end() noexcept { return iterator(&endNode); }
    const_iterator begin() const noexcept { return const_iterator(endNode.next); }
    const_iterator end() const noexcept { return const_iterator(&endNode); }
    const_iterator cbegin() const noexcept { return begin(); }
    const_iterator cend() const noexcept { return end(); }

    T& front() {
        if (empty()) throw std::out_of_range("List::front(): empty list");
        return *begin();
    }

    const T& front() const {
        if (empty()) throw std::out_of_range("List::front(): empty list");
        return *begin();
    }

    T& back() {
        if (empty()) throw std::out_of_range("List::back(): empty list");
        return *std::prev(end());
    }

    const T& back() const {
        if (empty()) throw std::out_of_range("List::back(): empty list");
        return *std::prev(end());
    }

    iterator insert(const_iterator pos, const T& value) {
        return insert_node(pos, value);
    }

    iterator insert(const_iterator pos, T&& value) {
        return insert_node(pos, std::move(value));
    }

    iterator erase(const_iterator pos) {
        if (pos == end()) throw std::out_of_range("List::erase(): end iterator");
        NodeBase* curr = const_cast<NodeBase*>(pos.ptr_);
        NodeBase* next = curr->next;
        curr->prev->next = next;
        next->prev = curr->prev;
        delete static_cast<Node<T>*>(curr);
        --size_;
        return iterator(next);
    }

    void push_front(const T& value) { insert(begin(), value); }
    void push_front(T&& value) { insert(begin(), std::move(value)); }
    void push_back(const T& value) { insert(end(), value); }
    void push_back(T&& value) { insert(end(), std::move(value)); }

    T pop_front() {
        if (empty()) throw std::out_of_range("List::pop_front(): empty list");
        T value = std::move(front());
        erase(begin());
        return value;
    }

    T pop_back() {
        if (empty()) throw std::out_of_range("List::pop_back(): empty list");
        T value = std::move(back());
        erase(std::prev(end()));
        return value;
    }

    void resize(std::size_t new_size) {
        while (size_ > new_size) erase(std::prev(end()));
        while (size_ < new_size) insert_node(end());
    }

private:
    template<typename... Args>
    iterator insert_node(const_iterator pos, Args&&... args) {
        NodeBase* next = const_cast<NodeBase*>(pos.ptr_);
        NodeBase* prev = next->prev;
        auto* node = new Node<T>{{prev, next}, T(std::forward<Args>(args)...)};
        prev->next = node;
        next->prev = node;
        ++size_;
        return iterator(node);
    }
};

template <typename T, bool IsConst>
class ListIterator
{
    private:
    using node_pointer = std::conditional_t<IsConst, const NodeBase*, NodeBase*>;
    using data_pointer = std::conditional_t<IsConst, const Node<T>*, Node<T>*>;

    node_pointer ptr_;
    template <typename, bool> friend class ListIterator;
    friend class List<T>;

    public:
    using value_type = T;
    using difference_type = std::ptrdiff_t;
    using pointer = std::conditional_t<IsConst, const T*, T*>;
    using reference = std::conditional_t<IsConst, const T&, T&>;
    using iterator_category = std::bidirectional_iterator_tag;


    template<bool OtherConst>
    requires (IsConst && !OtherConst)
    ListIterator(const ListIterator<T, OtherConst>& other) noexcept
    : ptr_(other.ptr_) {}


    ListIterator() : ptr_(nullptr) {}
    explicit ListIterator(node_pointer ptr) : ptr_(ptr) {}
    reference operator*() const {return static_cast<data_pointer>(ptr_)->data;}
    pointer operator->() const {return &(static_cast<data_pointer>(ptr_)->data);}

    ListIterator& operator++() { ptr_ = ptr_->next; return *this; }
    ListIterator operator++(int) { ListIterator tmp = *this; ++(*this); return tmp; }

    ListIterator& operator--() { ptr_ = ptr_->prev; return *this; }
    ListIterator operator--(int) { ListIterator tmp = *this; --(*this); return tmp; }


    template<bool OtherConst>
    bool operator==(const ListIterator<T, OtherConst>& other) const { return ptr_ == other.ptr_; }
    template<bool OtherConst>
    bool operator!=(const ListIterator<T, OtherConst>& other) const { return ptr_ != other.ptr_; }

};

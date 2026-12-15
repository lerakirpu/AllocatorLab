#ifndef MY_CONTAINER_H
#define MY_CONTAINER_H

#include <memory>
#include <iterator>
#include <initializer_list>
#include <type_traits>
#include <cstddef>

template <typename T, typename Allocator = std::allocator<T>>
class my_container {
private:
    struct Node {
        T data;
        Node* next;

        template <typename... Args>
        explicit Node(Args&&... args)
            : data(std::forward<Args>(args)...), next(nullptr) {}
    };

    using node_allocator_type = typename std::allocator_traits<Allocator>::
        template rebind_alloc<Node>;
    using node_traits = std::allocator_traits<node_allocator_type>;

    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
    node_allocator_type allocator_;

    template <typename... Args>
    Node* make_node(Args&&... args) {
        Node* n = node_traits::allocate(allocator_, 1);
        try {
            node_traits::construct(allocator_, n, std::forward<Args>(args)...);
        } catch (...) {
            node_traits::deallocate(allocator_, n, 1);
            throw;
        }
        return n;
    }

    void link_back(Node* n) noexcept {
        if (!head_) {
            head_ = tail_ = n;
        } else {
            tail_->next = n;
            tail_ = n;
        }
        ++size_;
    }

public:
    class iterator {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type        = T;
        using difference_type   = std::ptrdiff_t;
        using pointer           = T*;
        using reference         = T&;

        iterator() = default;
        explicit iterator(Node* node) : current_(node) {}

        reference operator*() const { return current_->data; }
        pointer operator->() const { return &current_->data; }

        iterator& operator++() { current_ = current_->next; return *this; }
        iterator operator++(int) { iterator tmp = *this; ++(*this); return tmp; }

        bool operator==(const iterator& other) const { return current_ == other.current_; }
        bool operator!=(const iterator& other) const { return !(*this == other); }

    private:
        Node* current_ = nullptr;
        friend class my_container;
        friend class const_iterator;   // ← доступ к current_ для конвертации
    };

    class const_iterator {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type        = const T;
        using difference_type   = std::ptrdiff_t;
        using pointer           = const T*;
        using reference         = const T&;

        const_iterator() = default;
        explicit const_iterator(const Node* node) : current_(node) {}
        const_iterator(const iterator& it) : current_(it.current_) {} // ok: friend

        reference operator*() const { return current_->data; }
        pointer operator->() const { return &current_->data; }

        const_iterator& operator++() { current_ = current_->next; return *this; }
        const_iterator operator++(int) { const_iterator tmp = *this; ++(*this); return tmp; }

        bool operator==(const const_iterator& other) const { return current_ == other.current_; }
        bool operator!=(const const_iterator& other) const { return !(*this == other); }

    private:
        const Node* current_ = nullptr;
    };

    // ---- Конструкторы ----
    my_container() = default;

    explicit my_container(const Allocator& alloc) : allocator_(alloc) {}

    my_container(std::initializer_list<T> init, const Allocator& alloc = Allocator())
        : allocator_(alloc) {
        for (const auto& item : init) push_back(item);
    }

    my_container(const my_container& other)
        : allocator_(node_traits::select_on_container_copy_construction(other.allocator_)) {
        for (const auto& item : other) push_back(item);
    }

    my_container(my_container&& other) noexcept
        : head_(other.head_), tail_(other.tail_), size_(other.size_),
          allocator_(std::move(other.allocator_)) {
        other.head_ = other.tail_ = nullptr;
        other.size_ = 0;
    }

    my_container& operator=(const my_container& other) {
        if (this != &other) {
            clear();
            allocator_ = other.allocator_;
            for (const auto& item : other) push_back(item);
        }
        return *this;
    }

    my_container& operator=(my_container&& other) noexcept {
        if (this != &other) {
            clear();
            head_ = other.head_;
            tail_ = other.tail_;
            size_ = other.size_;
            allocator_ = std::move(other.allocator_);
            other.head_ = other.tail_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    ~my_container() { clear(); }

    // ---- Модификаторы ----
    void push_back(const T& value) { link_back(make_node(value)); }

    template <typename... Args>
    void emplace_back(Args&&... args) { link_back(make_node(std::forward<Args>(args)...)); }

    void clear() noexcept {
        while (head_) {
            Node* next = head_->next;
            node_traits::destroy(allocator_, head_);
            node_traits::deallocate(allocator_, head_, 1);
            head_ = next;
        }
        head_ = tail_ = nullptr;
        size_ = 0;
    }

    // ---- Наблюдатели ----
    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }

    iterator begin() noexcept { return iterator(head_); }
    iterator end()   noexcept { return iterator(nullptr); }
    const_iterator begin() const noexcept { return const_iterator(head_); }
    const_iterator end()   const noexcept { return const_iterator(nullptr); }
    const_iterator cbegin() const noexcept { return const_iterator(head_); }
    const_iterator cend()   const noexcept { return const_iterator(nullptr); }

    // ---- Сравнение ----
    bool operator==(const my_container& other) const {
        if (size_ != other.size_) return false;
        auto a = begin(), b = other.begin();
        for (; a != end(); ++a, ++b) {
            if (!(*a == *b)) return false;
        }
        return true;
    }
    bool operator!=(const my_container& other) const { return !(*this == other); }
};

#endif // MY_CONTAINER_H
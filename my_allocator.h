#ifndef MY_ALLOCATOR_H
#define MY_ALLOCATOR_H

#include <memory>
#include <vector>
#include <cstddef>
#include <type_traits>
#include <limits>
#include <stdexcept>
#include <algorithm>
#include <mutex>

// ============================================================================
// Пул памяти: общий для всех ребиндов и копий аллокатора.
// Хранит чанки сырой памяти и bitmap занятости блоков.
// ============================================================================
class memory_pool {
public:
    struct Chunk {
        std::byte* data = nullptr;   // сырая память
        std::size_t block_size = 0;  // размер одного блока (sizeof(T))
        std::size_t block_count = 0; // число блоков в чанке
        std::vector<bool> used;      // bitmap: true = блок занят
    };

    explicit memory_pool(std::size_t chunk_size) : chunk_size_(chunk_size) {}

    ~memory_pool() {
        // Только освобождаем сырую память. Деструкторы объектов — обязанность контейнера.
        for (auto& c : chunks_) {
            ::operator delete(c.data);
        }
    }

    memory_pool(const memory_pool&) = delete;
    memory_pool& operator=(const memory_pool&) = delete;

    // Выделить n блоков размера block_size. Возвращает указатель на первый блок.
    void* allocate(std::size_t n, std::size_t block_size) {
        std::lock_guard<std::mutex> lock(mtx_);

        if (n == 0) return nullptr;
        if (n > max_blocks(block_size)) throw std::bad_alloc();

        // 1) Ищем чанк с подходящим block_size и достаточным числом свободных блоков
        for (auto& c : chunks_) {
            if (c.block_size != block_size) continue;
            if (auto pos = find_free_run(c, n); pos != npos) {
                mark(c, pos, n, true);
                return c.data + pos * block_size;
            }
        }

        // 2) Не нашли — создаём новый чанк. Размер кратен chunk_size_, но не меньше n.
        std::size_t count = std::max(chunk_size_, n);
        // Округляем вверх до кратного chunk_size_ (расширяемость «за раз»)
        if (count % chunk_size_ != 0) {
            count = ((count / chunk_size_) + 1) * chunk_size_;
        }

        void* raw = ::operator new(count * block_size);
        Chunk c;
        c.data = static_cast<std::byte*>(raw);
        c.block_size = block_size;
        c.block_count = count;
        c.used.assign(count, false);

        try {
            chunks_.push_back(std::move(c));
        } catch (...) {
            ::operator delete(raw);
            throw;
        }

        auto& back = chunks_.back();
        mark(back, 0, n, true);
        return back.data;
    }

    // Освободить n блоков, начиная с p (поэлементное освобождение).
    void deallocate(void* p, std::size_t n, std::size_t block_size) noexcept {
        if (!p || n == 0) return;
        std::lock_guard<std::mutex> lock(mtx_);

        for (auto& c : chunks_) {
            if (c.block_size != block_size) continue;
            auto* begin = c.data;
            auto* end   = c.data + c.block_count * block_size;
            auto* ptr   = static_cast<std::byte*>(p);
            if (ptr >= begin && ptr < end) {
                std::size_t pos = static_cast<std::size_t>(ptr - begin) / block_size;
                if (pos + n <= c.block_count) {
                    mark(c, pos, n, false);
                }
                return;
            }
        }
    }

    std::size_t chunk_size() const noexcept { return chunk_size_; }

private:
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    static std::size_t max_blocks(std::size_t block_size) {
        return std::numeric_limits<std::size_t>::max() / block_size;
    }

    // Ищем непрерывный участок из n свободных блоков.
    static std::size_t find_free_run(const Chunk& c, std::size_t n) {
        std::size_t run = 0;
        for (std::size_t i = 0; i < c.block_count; ++i) {
            if (!c.used[i]) {
                if (++run == n) return i + 1 - n;
            } else {
                run = 0;
            }
        }
        return npos;
    }

    static void mark(Chunk& c, std::size_t pos, std::size_t n, bool value) {
        for (std::size_t i = 0; i < n; ++i) {
            c.used[pos + i] = value;
        }
    }

    std::size_t chunk_size_;
    std::vector<Chunk> chunks_;
    mutable std::mutex mtx_;
};

// ============================================================================
// Аллокатор. Параметризуется типом T и количеством элементов за раз (ChunkSize).
// Stateful: хранит shared_ptr на общий пул, который переживает rebind и копии.
// ============================================================================
template <typename T, std::size_t ChunkSize = 10>
class my_allocator {
public:
    using value_type      = T;
    using pointer         = T*;
    using const_pointer   = const T*;
    using reference       = T&;
    using const_reference = const T&;
    using size_type       = std::size_t;
    using difference_type = std::ptrdiff_t;
    using is_always_equal = std::false_type;

    template <typename U>
    struct rebind {
        using other = my_allocator<U, ChunkSize>;
    };

    // Конструктор по умолчанию — создаёт собственный пул.
    my_allocator() : pool_(std::make_shared<memory_pool>(ChunkSize)) {}

    // Конструктор с явным пулом (для ребиндов/копий).
    explicit my_allocator(std::shared_ptr<memory_pool> pool) noexcept
        : pool_(std::move(pool)) {}

    // Копирование — разделяем пул.
    my_allocator(const my_allocator&) noexcept = default;
    my_allocator& operator=(const my_allocator&) noexcept = default;

    // Rebind-конструктор — разделяем тот же пул (ключевой момент!).
    template <typename U>
    my_allocator(const my_allocator<U, ChunkSize>& other) noexcept
        : pool_(other.pool()) {}

    template <typename U>
    my_allocator& operator=(const my_allocator<U, ChunkSize>& other) noexcept {
        pool_ = other.pool();
        return *this;
    }

    ~my_allocator() = default;

    pointer allocate(size_type n) {
        if (n == 0) return nullptr;
        void* p = pool_->allocate(n, sizeof(T));
        return static_cast<pointer>(p);
    }

    void deallocate(pointer p, size_type n) noexcept {
        pool_->deallocate(p, n, sizeof(T));
    }

    template <typename U, typename... Args>
    void construct(U* p, Args&&... args) {
        ::new (static_cast<void*>(p)) U(std::forward<Args>(args)...);
    }

    template <typename U>
    void destroy(U* p) noexcept {
        p->~U();
    }

    size_type max_size() const noexcept {
        return std::numeric_limits<size_type>::max() / sizeof(T);
    }

    std::shared_ptr<memory_pool> pool() const noexcept { return pool_; }

    // Сравнение по состоянию (указатель на пул).
    template <typename U>
    bool operator==(const my_allocator<U, ChunkSize>& other) const noexcept {
        return pool_ == other.pool();
    }

    template <typename U>
    bool operator!=(const my_allocator<U, ChunkSize>& other) const noexcept {
        return !(*this == other);
    }

private:
    std::shared_ptr<memory_pool> pool_;
};

#endif // MY_ALLOCATOR_H
#include <memory_resource>
#include <vector>
#include <concepts>
#include <memory>
#include <exception>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <iostream>

class CustomMemoryResource : public std::pmr::memory_resource {
public:
    struct MemoryBlock {
        size_t offset{0};
        size_t size{0};
        MemoryBlock() = default;
        MemoryBlock(size_t o, size_t s) : offset(o), size(s) {}
    };

    static constexpr size_t BUFFER_SIZE = 1024;
private:
    alignas(std::max_align_t) char memory_buffer[BUFFER_SIZE];
    std::vector<MemoryBlock> used_blocks;

public:
    CustomMemoryResource() {
        used_blocks.clear();
        std::cout << "[CMR] Created with buffer " << BUFFER_SIZE << " bytes\n";
    }

    ~CustomMemoryResource() override {
        std::cout << "[CMR] Destroyed, remaining blocks: " << used_blocks.size() << "\n";
    }

protected:
    void* do_allocate(size_t bytes, size_t alignment) override {
        if (bytes == 0)
            bytes = 1;
        if (alignment == 0)
            alignment = alignof(std::max_align_t);
        size_t alloc_offset = 0;

        std::sort(used_blocks.begin(), used_blocks.end(),
                  [](const MemoryBlock& a, const MemoryBlock& b){ return a.offset < b.offset; });

        if (used_blocks.empty()) {
            alloc_offset = align_up(0, alignment);
            if (alloc_offset + bytes <= BUFFER_SIZE) {
                used_blocks.emplace_back(alloc_offset, bytes);
                log_alloc(alloc_offset, bytes);
                return memory_buffer + alloc_offset;
            }
        }
        else {
            size_t first_off = used_blocks.front().offset;
            size_t candidate = align_up(0, alignment);
            if (candidate + bytes <= first_off) {
                alloc_offset = candidate;
                used_blocks.emplace_back(alloc_offset, bytes);
                std::sort(used_blocks.begin(), used_blocks.end(),
                          [](const MemoryBlock& a, const MemoryBlock& b){ return a.offset < b.offset; });
                log_alloc(alloc_offset, bytes);
                return memory_buffer + alloc_offset;
            }
            for (size_t i = 0; i + 1 < used_blocks.size(); ++i) {
                size_t gap_start = used_blocks[i].offset + used_blocks[i].size;
                size_t gap_end = used_blocks[i+1].offset;
                size_t candidate_off = align_up(gap_start, alignment);
                if (candidate_off + bytes <= gap_end) {
                    alloc_offset = candidate_off;
                    used_blocks.emplace_back(alloc_offset, bytes);
                    std::sort(used_blocks.begin(), used_blocks.end(),
                              [](const MemoryBlock& a, const MemoryBlock& b){ return a.offset < b.offset; });
                              log_alloc(alloc_offset, bytes);
                    return memory_buffer + alloc_offset;
                }
            }
            size_t last_end = used_blocks.back().offset + used_blocks.back().size;
            size_t cand = align_up(last_end, alignment);
            if (cand + bytes <= BUFFER_SIZE) {
                alloc_offset = cand;
                used_blocks.emplace_back(alloc_offset, bytes);
                std::sort(used_blocks.begin(), used_blocks.end(),
                          [](const MemoryBlock& a, const MemoryBlock& b){ return a.offset < b.offset; });
                log_alloc(alloc_offset, bytes);
                return memory_buffer + alloc_offset;
            }
        }

        throw std::bad_alloc();
    }

    void do_deallocate(void* p, size_t bytes, size_t alignment) override {
        if (!p) return;
        uintptr_t base = reinterpret_cast<uintptr_t>(memory_buffer);
        uintptr_t addr = reinterpret_cast<uintptr_t>(p);
        if (addr < base || addr >= base + BUFFER_SIZE) {
            throw std::logic_error("Pointer not from this memory resource");
        }
        size_t off = static_cast<size_t>(addr - base);
        for (size_t i = 0; i < used_blocks.size(); ++i) {
            if (used_blocks[i].offset == off && used_blocks[i].size == bytes) {
                std::cout << "   Освобождение: смещение " << off << ", размер " << bytes << " байт\n";
                used_blocks.erase(used_blocks.begin() + i);
                return;
            }
        }
        for (size_t i = 0; i < used_blocks.size(); ++i) {
            if (used_blocks[i].offset == off) {
                std::cout << "   Освобождение (mismatch size): смещение " << off << ", заявлен размер " << bytes
                          << ", реальный " << used_blocks[i].size << "\n";
                used_blocks.erase(used_blocks.begin() + i);
                return;
            }
        }

        throw std::logic_error("Попытка освобождения не выделенного блока");
    }

    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }

private:
    static size_t align_up(size_t offset, size_t alignment) {
        size_t mask = alignment - 1;
        if ((alignment & mask) != 0) {
            size_t rem = offset % alignment;
            return rem == 0 ? offset : offset + (alignment - rem);
        }
        return (offset + mask) & ~mask;
    }

    void log_alloc(size_t off, size_t bytes) {
        std::cout << "   Выделение: смещение " << off << ", размер " << bytes << " байт\n";
    }
};

template <class T, class allocator_type>
    requires std::is_same_v<allocator_type, std::pmr::polymorphic_allocator<T>>

    class Queue {
    private:
        struct Node {
            T value;
            Node* next = nullptr;
        };

        using node_alloc_type = std::pmr::polymorphic_allocator<Node>;

        const node_alloc_type alloc;

        Node* head = nullptr;
        Node* tail = nullptr;
        size_t cnt = 0;

public:
    class iterator {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

        iterator(Node* n = nullptr) noexcept : node(n) {}
        reference operator*() const noexcept { return node->value; }
        pointer operator->() const noexcept { return std::addressof(node->value); }

        iterator& operator++() noexcept { node = node->next; return *this; }
        iterator operator++(int) noexcept { iterator tmp = *this; ++(*this); return tmp; }

        friend bool operator==(const iterator& a, const iterator& b) noexcept { return a.node == b.node; }
        friend bool operator!=(const iterator& a, const iterator& b) noexcept { return a.node != b.node; }

    private:
        Node* node;
    };

    explicit Queue(allocator_type a = allocator_type{})
        : alloc(a.resource())
    {}

    ~Queue() {
        clear();
    }

    void push(const T& value) {
        node_alloc_type nodeAlloc(alloc.resource());
        Node* n = nodeAlloc.allocate(1);
        std::allocator_traits<node_alloc_type>::construct(nodeAlloc, n, Node{value, nullptr});
        if (!head) head = tail = n;
        else {
            tail->next = n;
            tail = n;
        }
        ++cnt;
    }

    void push(T&& value) {
        node_alloc_type nodeAlloc(alloc.resource());
        Node* n = nodeAlloc.allocate(1);
        std::allocator_traits<node_alloc_type>::construct(nodeAlloc, n, Node{std::move(value), nullptr});
        if (!head) head = tail = n;
        else {
            tail->next = n;
            tail = n;
        }
        ++cnt;
    }

    void pop() {
        if (!head) return;
        Node* old = head;
        head = head->next;
        if (!head) tail = nullptr;

        node_alloc_type nodeAlloc(alloc.resource());
        std::allocator_traits<node_alloc_type>::destroy(nodeAlloc, old);
        nodeAlloc.deallocate(old, 1);
        --cnt;
    }

    T& front() {
        if (!head) throw std::out_of_range("Queue is empty");
        return head->value;
    }
    const T& front() const {
        if (!head) throw std::out_of_range("Queue is empty");
        return head->value;
    }

    bool empty() const noexcept { return cnt == 0; }
    size_t size() const noexcept { return cnt; }

    iterator begin() noexcept { return iterator(head); }
    iterator end() noexcept { return iterator(nullptr); }

    void clear() {
        while (head) pop();
    }
};

struct random_struct {
    int a;
    double b;
    char c[16];
    random_struct() : a(0), b(0.0) { std::memset(c, 0, sizeof(c)); }
    random_struct(int aa, double bb, const char* s) : a(aa), b(bb) {
        std::strncpy(c, s, sizeof(c)); c[sizeof(c)-1] = '\0';
    }
    friend std::ostream& operator<<(std::ostream& os, const random_struct& x) {
        os << "{a:" << x.a << ", b:" << x.b << ", c:" << x.c << "}";
        return os;
    }
};
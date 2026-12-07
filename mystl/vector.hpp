#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>

namespace mystl {

template<class T>
class Vector {
    using Allocator = std::allocator<T>;
    using Traits = std::allocator_traits<Allocator>;

    Allocator allocator_;
    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;

    void release() noexcept {
        clear();
        if (data_) Traits::deallocate(allocator_, data_, capacity_);
    }

public:
    Vector() = default;

    explicit Vector(std::size_t count, const T& value = T{}) : Vector() {
        reserve(count);
        while (size_ < count) push_back(value);
    }

    Vector(const Vector& other) : Vector() {
        reserve(other.size_);
        for (const auto& item : other) push_back(item);
    }

    Vector(Vector&& other) noexcept { swap(other); }

    Vector& operator=(Vector other) noexcept {
        swap(other);
        return *this;
    }

    ~Vector() { release(); }

    void swap(Vector& other) noexcept {
        using std::swap;
        swap(data_, other.data_);
        swap(size_, other.size_);
        swap(capacity_, other.capacity_);
    }

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    T* begin() noexcept { return data_; }
    const T* begin() const noexcept { return data_; }
    T* end() noexcept { return size_ ? data_ + size_ : data_; }
    const T* end() const noexcept { return size_ ? data_ + size_ : data_; }
    T& operator[](std::size_t i) noexcept { return data_[i]; }
    const T& operator[](std::size_t i) const noexcept { return data_[i]; }
    T& back() noexcept { return data_[size_ - 1]; }
    const T& back() const noexcept { return data_[size_ - 1]; }

    void clear() noexcept {
        while (size_) pop_back();
    }

    void pop_back() noexcept { Traits::destroy(allocator_, data_ + --size_); }

    void reserve(std::size_t count) {
        if (count <= capacity_) return;
        if (count > Traits::max_size(allocator_)) throw std::length_error("vector capacity");
        T* replacement = Traits::allocate(allocator_, count);
        std::size_t constructed = 0;
        try {
            for (; constructed < size_; ++constructed) {
                Traits::construct(allocator_, replacement + constructed,
                                  std::move_if_noexcept(data_[constructed]));
            }
        } catch (...) {
            while (constructed) Traits::destroy(allocator_, replacement + --constructed);
            Traits::deallocate(allocator_, replacement, count);
            throw;
        }
        const auto old_size = size_;
        release();
        data_ = replacement;
        size_ = old_size;
        capacity_ = count;
    }

    template<class... Args>
    T& emplace_back(Args&&... args) {
        if (size_ == capacity_) {
            // Save arguments before reallocating in case they refer to an existing element.
            T pending(std::forward<Args>(args)...);
            const auto limit = Traits::max_size(allocator_);
            if (capacity_ == limit) throw std::length_error("vector capacity");
            reserve(capacity_ == 0 ? 1 : capacity_ > limit / 2 ? limit : capacity_ * 2);
            Traits::construct(allocator_, data_ + size_, std::move_if_noexcept(pending));
        } else {
            Traits::construct(allocator_, data_ + size_, std::forward<Args>(args)...);
        }
        return data_[size_++];
    }

    void push_back(const T& value) { emplace_back(value); }
    void push_back(T&& value) { emplace_back(std::move(value)); }
};

}

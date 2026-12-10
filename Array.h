#pragma once

#include <cstdlib>
#include <new>
#include <utility> 
#include <cassert>
#include <type_traits>

template<typename T> 
class Array final
{
private:
    T* data_ = nullptr;
    int size_ = 0;
    int capacity_ = 0;
    static constexpr int DEFAULT_CAPACITY = 8;

    void reallocate(int new_capacity) {
        T* new_data = static_cast<T*>(std::malloc(sizeof(T) * new_capacity));
        if (!new_data) {
            throw std::bad_alloc();
        }
        
        int i = 0
        try {
            for (; i < size_; ++i) {
                new (new_data + i) T(std::move_if_noexcept(data_[i]));
            }
        }
        catch (...) {
            for (int j = 0; j < i; ++j) {
                new_data[j].~T();
            }
            std::free(new_data);
            throw;
        }

        for (int j = 0; j < size_; ++j) {
            data_[j].~T();
        }

        std::free(data_);
        data_ = new_data;
        capacity_ = new_capacity;
    }


public:
    Array() : Array(DEFAULT_CAPACITY) {}

    explicit Array(int capacity) {
        assert(capacity > 0);
        capacity_ = capacity;
        data_ = static_cast<T*>(std::malloc(sizeof(T) * capacity_));
        if (!data_) {
            throw std::bad_alloc();
        }
    }

    ~Array() {
        for (int i = 0; i < size_; i++) {
            data_[i].~T();
        }
        std::free(data_);
    }

    Array(const Array& other) : size_(other.size_), capacity_(other.capacity_) {
        if (capacity_ > 0) {
            data_ = static_cast<T*>(std::malloc(sizeof(T) * capacity_));
            if (!data_) {
                throw std::bad_alloc();
            }
        }

        int i = 0;
        try {
            for (; i < size_; ++i) {
                new (data_ + i) T(other.data_[i]);
            }
        }
        catch (...) {
            for (int j = 0; j < i; ++j) {
                data_[j].~T();
            }
            std::free(data_);
            throw;
        }
    }


    Array(Array&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    Array& operator=(Array other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
        return *this;
    }

    int insert(const T& value) {
        return insert(size_, value);
    }

    int insert(int index, const T& value) {
        assert(index >= 0 && index <= size_);

        T value_copy(value);

        if (size_ == capacity_) {
            int new_cap = (capacity_ == 0) ? DEFAULT_CAPACITY : capacity_ * 2;
            reallocate(new_cap);
        }

        for (int i = size_; i > index; --i) {
            new (data_ + i) T(std::move_if_noexcept(data_[i - 1]));
            data_[i - 1].~T();
        }

        new (data_ + index) T(std::move(value_copy));
        ++size_;
        return index;
    }

    void remove(int index) {
        assert(index >= 0 && index < size_);
        data_[index].~T();

        for (int i = index; i < size_ - 1; ++i) {
            new (data_ + i) T(std::move_if_noexcept(data_[i + 1]));
            data_[i + 1].~T();
        }

        --size_;
    }

    const T& operator[](int index) const {
        assert(index >= 0 && index < size_);
        return data_[index];
    }

    T& operator[](int index) {
        assert(index >= 0 && index < size_);
        return data_[index];
    }

    int size() const {
        return size_;
    }

    template<bool IsConst>
    class BaseIterator {
    private:
        using ArrayPtr = std::conditional_t<IsConst, const Array*, Array*>;
        ArrayPtr array_;
        int current_;
        int step_;

    public:
        BaseIterator(ArrayPtr array, int start, int step)
            : array_(array), current_(start), step_(step) {}

        const T& get() const {
            return (*array_)[current_];
        }

        template<bool C = IsConst, typename = std::enable_if_t<!C>>
        void set(const T& value) {
            (*array_)[current_] = value;
        }

        void next() {
            current_ += step_;
        }

        bool hasNext() const {
            return current_ >= 0 && current_ < array_->size();
        }
    };

    using Iterator = BaseIterator<false>;
    using ConstIterator = BaseIterator<true>;

    Iterator iterator() {
        return Iterator(this, 0, 1);
    }

    ConstIterator iterator() const {
        return ConstIterator(this, 0, 1);
    }

    Iterator reverseIterator() {
        return Iterator(this, size_ - 1, -1);
    }

    ConstIterator reverseIterator() const {
        return ConstIterator(this, size_ - 1, -1);
    }
};

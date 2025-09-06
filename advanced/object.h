#pragma once

#include <cstdint>
#include <memory>

class Object : public std::enable_shared_from_this<Object> {
public:
    virtual ~Object() = default;
};

class Number : public Object {
public:
    explicit Number(int64_t value) : value_(value) {
    }

    int64_t GetValue() const noexcept {
        return value_;
    }

private:
    int64_t value_;
};

class Symbol : public Object {
public:
    Symbol(const std::string& name) : name_(name) {
    }

    const std::string& GetName() const noexcept {
        return name_;
    }

private:
    std::string name_;
};

class Cell : public Object {
public:
    Cell() : first_(nullptr), second_(nullptr) {}

    Cell(const std::shared_ptr<Object>& f, const std::shared_ptr<Object>& s) : first_(f), second_(s) {}

    std::shared_ptr<Object>& GetFirst() noexcept {
        return first_;
    }

    std::shared_ptr<Object>& GetSecond() noexcept {
        return second_;
    }

    Cell& operator=(const Cell& other) {
        first_ = other.first_;
        second_ = other.second_;
        return *this;
    }

private:
    std::shared_ptr<Object> first_;
    std::shared_ptr<Object> second_;
};

///////////////////////////////////////////////////////////////////////////////

// Runtime type checking and conversion.
// This can be helpful: https://en.cppreference.com/w/cpp/memory/shared_ptr/pointer_cast

template <class T>
std::shared_ptr<T> As(const std::shared_ptr<Object>& obj) {
    return std::dynamic_pointer_cast<T>(obj);
}

template <class T>
bool Is(const std::shared_ptr<Object>& obj) {
    return std::dynamic_pointer_cast<T>(obj) != nullptr;
}
/**
 * @file        smrtptrs.hpp
 * @brief       simple smart pointer library
 */

#include <cstdint>
#include <cassert>
#include <mutex>
#include <ostream>
#include <unordered_map>
#include <atomic>

/*** Smart Pointer Class ***/
template <typename T>
class SmartPointer 
{
public:
    SmartPointer(T* ptr);
    ~SmartPointer();

    // Copy 
    SmartPointer(const SmartPointer& other) noexcept;
    SmartPointer& operator=(const SmartPointer& other) noexcept;

    // Move
    SmartPointer(SmartPointer&& other) noexcept;
    SmartPointer& operator=(SmartPointer&& other) noexcept;

    // Dereferencing
    T& operator*() const noexcept
    {
        assert(ptr_ != nullptr);
        return *ptr_;
    }

    T* operator->() const noexcept
    {
        assert(ptr_ != nullptr);
        return ptr_;
    }

    explicit operator bool() const noexcept 
    {
        return ptr_ != nullptr;
    }

    friend std::ostream& operator<<(std::ostream& out, SmartPointer& ptr)
    {
        auto it = ptr.map_.find(reinterpret_cast<std::uintptr_t>(ptr.ptr_));
        out 
        << ptr.ptr_
        << "("
        << it->second
        << " refs)"
        << '\n';
        return out;
    }

private:
    static std::unordered_map<std::uintptr_t, std::atomic_size_t> map_;
    static std::mutex mutex_;
    T* ptr_;

    // Drop/Add reference
    void release();
    void acquire(T* ptr);
};

/*** Static member initialization ***/
template <typename T>
std::unordered_map<std::uintptr_t, std::atomic_size_t> SmartPointer<T>::map_;

template <typename T>
std::mutex SmartPointer<T>::mutex_;

/*** Method Definitions ***/
template <typename T>
SmartPointer<T>::SmartPointer(T* ptr) 
{
    acquire(ptr);
    ptr_ = ptr;
}

template <typename T>
SmartPointer<T>::~SmartPointer() 
{
    release();
}

template <typename T>
void SmartPointer<T>::release() 
{

    if(ptr_ == nullptr) return;

    std::unique_lock lock(mutex_);

    auto it = map_.find(reinterpret_cast<std::uintptr_t>(ptr_));

    if(it != map_.end())
    {
        if(it->second.fetch_sub(1, std::memory_order_acq_rel) == 1)
        {
            map_.erase(it);
            lock.unlock();
            delete ptr_;
        }
    }
    ptr_ = nullptr;
}

template <typename T>
void SmartPointer<T>::acquire(T* ptr) {

    if(ptr == nullptr) return;

    std::unique_lock lock(mutex_);

    auto [it, inserted] = map_.try_emplace(reinterpret_cast<std::uintptr_t>(ptr), 1);

    if(!inserted) // If it was already there than just increment
    {
        it->second.fetch_add(1, std::memory_order_acq_rel);
    } 
}

/*** Copy/Move Semantics ***/

// Copy Constructor
template <typename T>
SmartPointer<T>::SmartPointer(const SmartPointer& other) noexcept :
ptr_(other.ptr_)
{
    acquire(ptr_);
}

// Copy Assignment
template <typename T>
SmartPointer<T>& SmartPointer<T>::operator=(const SmartPointer& other) noexcept
{
    if(this == &other) return *this;
    acquire(other.ptr_);
    release();

    ptr_ = other.ptr_;
    return *this;
}

// Move Constructor
template <typename T>
SmartPointer<T>::SmartPointer(SmartPointer&& other) noexcept :
ptr_(other.ptr_)
{
    other.ptr_ = nullptr;
}

// Move Assignment
template <typename T>
SmartPointer<T>& SmartPointer<T>::operator=(SmartPointer&& other) noexcept
{
    if(this == &other) return *this;

    release();
    ptr_ = other.ptr_;
    other.ptr_ = nullptr;
    return *this;
}


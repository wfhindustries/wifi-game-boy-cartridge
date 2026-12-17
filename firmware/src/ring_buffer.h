#pragma once

#include <cstdint>
#include <cstddef>

// Single-producer / single-consumer lock-free ring buffer.
// Safe for ISR (producer) + task (consumer) or vice versa,
// as long as only one side pushes and one side pops.
template<typename T, size_t N>
class RingBuffer {
public:
    bool push(T val) {
        size_t next = (head_ + 1) % N;
        if (next == tail_) return false;
        buf_[head_] = val;
        head_ = next;
        return true;
    }

    bool pop(T& val) {
        if (head_ == tail_) return false;
        val = buf_[tail_];
        tail_ = (tail_ + 1) % N;
        return true;
    }

    bool empty() const { return head_ == tail_; }

    size_t available() const {
        if (head_ >= tail_) return head_ - tail_;
        return N - tail_ + head_;
    }

    void clear() { head_ = tail_ = 0; }

private:
    volatile T buf_[N];
    volatile size_t head_ = 0;
    volatile size_t tail_ = 0;
};

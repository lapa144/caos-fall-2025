#pragma once

#include <condition_variable>
#include <deque>
#include <mutex>
#include <optional>

template <class T>
struct Queue {
    void Push(T value) {
        std::lock_guard<std::mutex> lg(m_);
        q_.push_back(std::move(value));
        cv_.notify_one();
    }

    std::optional<T> Pop() {
        std::unique_lock<std::mutex> lk(m_);

        cv_.wait(lk, [&] {
            return !q_.empty() || closed_;
        });

        if (!q_.empty()) {
            T value = std::move(q_.front());
            q_.pop_front();
            return value;
        }

        return std::nullopt;
    }

    void Close() {
        std::lock_guard<std::mutex> lg(m_);
        closed_ = true;
        cv_.notify_all();
    }

  private:
    std::mutex m_;
    std::condition_variable cv_;
    std::deque<T> q_;
    bool closed_ = false;
};

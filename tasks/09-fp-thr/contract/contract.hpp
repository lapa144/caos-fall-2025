#pragma once

#include <condition_variable>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>

#include <unused.hpp>

template <class T>
struct State {
    std::mutex m;
    std::condition_variable cv;
    bool ready = false;
    std::optional<T> value;
};

template <class T>
struct Future;

template <class T>
struct Promise {
    template <class U>
    friend std::pair<Future<U>, Promise<U>> CreateContract();

    Promise() = default;
    Promise(const Promise&) = delete;
    Promise& operator=(const Promise&) = delete;

    Promise(Promise&&) = default;
    Promise& operator=(Promise&&) = default;

    void Set(T value) && {
        auto st = state_;

        {
            std::lock_guard<std::mutex> lg(st->m);
            st->value = std::move(value);
            st->ready = true;
        }

        st->cv.notify_one();
    }

  private:
    std::shared_ptr<State<T>> state_;
};

template <class T>
struct Future {
    template <class U>
    friend std::pair<Future<U>, Promise<U>> CreateContract();

    Future() = default;
    Future(const Future&) = delete;
    Future& operator=(const Future&) = delete;

    Future(Future&&) = default;
    Future& operator=(Future&&) = default;

    T Get() && {
        auto st = state_;

        std::unique_lock<std::mutex> lk(st->m);
        st->cv.wait(lk, [&] {
            return st->ready;
        });

        T result = std::move(*(st->value));
        return result;
    }

  private:
    std::shared_ptr<State<T>> state_;
};

template <class T>
std::pair<Future<T>, Promise<T>> CreateContract() {
    auto state = std::make_shared<State<T>>();

    Future<T> f;
    Promise<T> p;

    f.state_ = state;
    p.state_ = std::move(state);

    return {std::move(f), std::move(p)};
}

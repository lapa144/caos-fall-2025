#pragma once

#include <algorithm>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <vector>

struct Limbo {
    Limbo() {
        heap_.reserve(4096);
        notify_.reserve(4096);
    }

    void Wait(int h) {
        auto w = std::make_shared<Waiter>(h);
        {
            std::unique_lock<std::mutex> lock(m_);
            if (height_ >= h) {
                return;
            }
            heap_.push_back(w);
            std::push_heap(heap_.begin(), heap_.end(), Cmp);
        }

        std::unique_lock<std::mutex> lock(w->m);
        while (!w->ready) {
            w->cv.wait(lock);
        }
    }

    void Raise(int h) {
        notify_.clear();
        {
            std::unique_lock<std::mutex> lock(m_);
            height_ = h;
            while (!heap_.empty()) {
                const auto& top = heap_.front();
                if (top->h > height_) {
                    break;
                }
                std::pop_heap(heap_.begin(), heap_.end(), Cmp);
                notify_.push_back(std::move(heap_.back()));
                heap_.pop_back();
            }
        }

        for (auto& w : notify_) {
            {
                std::lock_guard<std::mutex> lk(w->m);
                w->ready = true;
            }
            w->cv.notify_one();
        }
    }

  private:
    struct Waiter {
        explicit Waiter(int hh) : h(hh) {
        }

        int h;
        std::mutex m;
        std::condition_variable cv;
        bool ready = false;
    };

    static bool Cmp(const std::shared_ptr<Waiter>& a,
                    const std::shared_ptr<Waiter>& b) {
        return a->h > b->h;
    }

    std::mutex m_;
    int height_ = 0;
    std::vector<std::shared_ptr<Waiter>> heap_;
    std::vector<std::shared_ptr<Waiter>> notify_;
};

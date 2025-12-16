#pragma once

#include <algorithm>
#include <condition_variable>
#include <mutex>
#include <vector>

struct Limbo {
    Limbo() {
        heap_.reserve(4096);
        notify_.reserve(4096);
    }

    void Wait(int h) {
        Waiter w(h);
        {
            std::unique_lock<std::mutex> lock(m_);
            if (height_ >= h) {
                return;
            }
            heap_.push_back(&w);
            std::push_heap(heap_.begin(), heap_.end(), Cmp);
        }

        std::unique_lock<std::mutex> lock(w.m);
        while (!w.ready) {
            w.cv.wait(lock);
        }
    }

    void Raise(int h) {
        notify_.clear();
        {
            std::unique_lock<std::mutex> lock(m_);
            height_ = h;
            while (!heap_.empty()) {
                Waiter* top = heap_.front();
                if (top->h > height_) {
                    break;
                }
                std::pop_heap(heap_.begin(), heap_.end(), Cmp);
                notify_.push_back(heap_.back());
                heap_.pop_back();
            }
        }

        for (Waiter* w : notify_) {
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

    static bool Cmp(Waiter* a, Waiter* b) {
        return a->h > b->h;
    }

    std::mutex m_;
    int height_ = 0;
    std::vector<Waiter*> heap_;
    std::vector<Waiter*> notify_;
};

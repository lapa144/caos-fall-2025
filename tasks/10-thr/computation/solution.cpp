#include <condition_variable>
#include <iostream>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

struct Task {
    int id;
    uint32_t a;
    uint32_t n;
    uint32_t m;
};

std::queue<Task> tasks;
std::mutex q_mutex;
std::condition_variable cv;
bool finished = false;

std::mutex io_mutex;

uint32_t solve(uint32_t a, uint32_t n, uint32_t m) {
    if (m == 1) {
        return 0;
    }
    uint64_t res = a % m;
    for (uint32_t i = 0; i < n; ++i) {
        res = (res * res) % m;
    }
    return static_cast<uint32_t>(res);
}

void worker() {
    while (true) {
        Task current_task;
        {
            std::unique_lock<std::mutex> lock(q_mutex);
            cv.wait(lock, [] {
                return !tasks.empty() || finished;
            });

            if (tasks.empty() && finished) {
                return;
            }

            current_task = tasks.front();
            tasks.pop();
        }

        uint32_t ans = solve(current_task.a, current_task.n, current_task.m);

        {
            std::lock_guard<std::mutex> lock(io_mutex);
            std::cout << "<" << current_task.id << "> " << ans << std::endl;
        }
    }
}

int main() {
    std::ios_base::sync_with_stdio(false);
    std::cin.tie(nullptr);

    unsigned int num_threads = std::thread::hardware_concurrency();
    if (num_threads == 0 || num_threads > 4) {
        num_threads = 4;
    }

    std::vector<std::thread> workers;
    workers.reserve(num_threads);

    for (unsigned int i = 0; i < num_threads; ++i) {
        workers.emplace_back(worker);
    }

    int id = 1;
    uint32_t a, n, m;
    while (std::cin >> a >> n >> m) {
        {
            std::lock_guard<std::mutex> lock(q_mutex);
            tasks.push({id, a, n, m});
        }
        id++;
        cv.notify_one();
    }

    {
        std::lock_guard<std::mutex> lock(q_mutex);
        finished = true;
    }
    cv.notify_all();

    for (auto& t : workers) {
        if (t.joinable()) {
            t.join();
        }
    }

    return 0;
}
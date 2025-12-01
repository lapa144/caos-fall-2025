#include "table.hpp"

void Table::StartEating(size_t i) {
    size_t left = LeftFork(i);
    size_t right = RightFork(i);

    if (left < right) {
        forks_[left].lock();
        forks_[right].lock();
    } else {
        forks_[right].lock();
        forks_[left].lock();
    }
}

void Table::StopEating(size_t i) {
    size_t left = LeftFork(i);
    size_t right = RightFork(i);

    forks_[left].unlock();
    forks_[right].unlock();
}

size_t Table::RightFork(size_t i) const {
    ++i;
    if (i == forks_.size()) {
        i = 0;
    }
    return i;
}

size_t Table::LeftFork(size_t i) const {
    return i;
}

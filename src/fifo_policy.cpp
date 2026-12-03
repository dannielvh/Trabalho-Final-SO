#include "fifo_policy.hpp"

#include <algorithm>

void FifoPolicy::onLoad(int frame) {
    order_.push_back(frame);
}

void FifoPolicy::onAccess(int) {
    // FIFO nao reordena em funcao dos acessos.
}

void FifoPolicy::onFree(int frame) {
    order_.erase(std::remove(order_.begin(), order_.end(), frame), order_.end());
}

int FifoPolicy::pickVictim() {
    if (order_.empty()) return -1;
    return order_.front();
}

void FifoPolicy::reset() {
    order_.clear();
}

std::string FifoPolicy::name() const {
    return "fifo";
}

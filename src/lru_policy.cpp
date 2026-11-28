#include "lru_policy.hpp"

#include <limits>

void LruPolicy::onLoad(int frame) {
    lastAccess_[frame] = ++tick_;
}

void LruPolicy::onAccess(int frame) {
    lastAccess_[frame] = ++tick_;
}

void LruPolicy::onFree(int frame) {
    lastAccess_.erase(frame);
}

int LruPolicy::pickVictim() {
    int victim = -1;
    uint64_t oldest = std::numeric_limits<uint64_t>::max();
    for (const auto& entry : lastAccess_) {
        if (entry.second < oldest) {
            oldest = entry.second;
            victim = entry.first;
        }
    }
    return victim;
}

void LruPolicy::reset() {
    lastAccess_.clear();
    tick_ = 0;
}

std::string LruPolicy::name() const {
    return "lru";
}

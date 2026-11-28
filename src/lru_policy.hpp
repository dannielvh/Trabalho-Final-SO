#ifndef LRU_POLICY_HPP
#define LRU_POLICY_HPP

#include "replacement_policy.hpp"

#include <cstdint>
#include <unordered_map>

class LruPolicy : public ReplacementPolicy {
public:
    void onLoad(int frame) override;
    void onAccess(int frame) override;
    void onFree(int frame) override;
    int pickVictim() override;
    void reset() override;
    std::string name() const override;

private:
    std::unordered_map<int, uint64_t> lastAccess_;
    uint64_t tick_ = 0;
};

#endif // LRU_POLICY_HPP

#ifndef FIFO_POLICY_HPP
#define FIFO_POLICY_HPP

#include "replacement_policy.hpp"

#include <deque>

class FifoPolicy : public ReplacementPolicy {
public:
    void onLoad(int frame) override;
    void onAccess(int frame) override;
    void onFree(int frame) override;
    int pickVictim() override;
    void reset() override;
    std::string name() const override;

private:
    std::deque<int> order_;
};

#endif // FIFO_POLICY_HPP

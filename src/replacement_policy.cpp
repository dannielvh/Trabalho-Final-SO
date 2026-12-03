#include "replacement_policy.hpp"
#include "fifo_policy.hpp"
#include "lru_policy.hpp"

#include <stdexcept>

ReplacementPolicy* ReplacementPolicy::create(const std::string& name) {
    if (name == "fifo") return new FifoPolicy();
    if (name == "lru") return new LruPolicy();
    throw std::invalid_argument("Politica de substituicao desconhecida: " + name);
}

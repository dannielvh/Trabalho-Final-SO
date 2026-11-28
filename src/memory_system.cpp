#include "memory_system.hpp"

#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace {

[[noreturn]] void throwSegfault(int pid, uint16_t address, size_t limit, bool write) {
    std::ostringstream oss;
    oss << "SEGFAULT: " << (write ? "escrita" : "leitura")
        << " em endereco logico invalido 0x" << std::hex << std::uppercase << address
        << " (pid=" << std::dec << pid << ", limite=0x" << std::hex << std::uppercase
        << limit << ")";
    throw std::runtime_error(oss.str());
}

} // namespace

MemorySystem::MemorySystem(size_t frames, size_t pageSize, const std::string& policyName)
    : pageSize_(pageSize),
      physical_(frames, pageSize),
      policy_(ReplacementPolicy::create(policyName)),
      frameOwners_(frames) {
    if (pageSize_ == 0) {
        throw std::invalid_argument("MemorySystem: tamanho de pagina deve ser positivo");
    }
}

void MemorySystem::registerProcess(int pid, PageTable* table,
                                   std::shared_ptr<ProcessMemory> backing) {
    if (table == nullptr) {
        throw std::invalid_argument("MemorySystem::registerProcess - tabela de paginas nula");
    }
    if (!backing) {
        throw std::invalid_argument("MemorySystem::registerProcess - backing store nulo");
    }

    const size_t numPages = (backing->size() + pageSize_ - 1) / pageSize_;
    table->entradas.assign(numPages, PageTableEntry{});
    processes_[pid] = ProcessEntry{table, std::move(backing)};
}

MemorySystem::ProcessEntry& MemorySystem::entryFor(int pid) {
    const auto found = processes_.find(pid);
    if (found == processes_.end()) {
        throw std::out_of_range("MemorySystem: processo nao registrado: " +
                                std::to_string(pid));
    }
    return found->second;
}

void MemorySystem::loadPage(int pid, int page, uint32_t& cycles) {
    ProcessEntry& process = entryFor(pid);
    const size_t logicalSize = process.backing->size();
    const size_t pageBase = static_cast<size_t>(page) * pageSize_;
    if (pageBase >= logicalSize) {
        throwSegfault(pid, static_cast<uint16_t>(pageBase), logicalSize, false);
    }

    int frame = physical_.allocateFrame();
    if (frame < 0) {
        frame = policy_->pickVictim();
        if (frame < 0) {
            throw std::runtime_error("MemorySystem: sem quadros livres e sem vitima de substituicao");
        }

        FrameOwner& owner = frameOwners_[static_cast<size_t>(frame)];
        if (owner.valid) {
            ProcessEntry& victim = entryFor(owner.pid);
            if (victim.table != nullptr &&
                static_cast<size_t>(owner.page) < victim.table->entradas.size()) {
                PageTableEntry& victimPte = victim.table->entradas[static_cast<size_t>(owner.page)];
                if (victimPte.dirty) {
                    const size_t victimBase = static_cast<size_t>(owner.page) * pageSize_;
                    for (size_t i = 0; i < pageSize_; ++i) {
                        if (victimBase + i >= victim.backing->size()) break;
                        victim.backing->rawWrite(victimBase + i,
                                                 physical_.read(frame, i));
                    }
                }
                victimPte.valido = false;
                victimPte.dirty = false;
            }
            ++stats_.replacements;
            ++stats_.perProcess[owner.pid].replacements;
            policy_->onFree(frame);
        }
    }

    const size_t bytesToCopy = std::min(pageSize_, logicalSize - pageBase);
    physical_.copyFromFrame(frame, process.backing->getStorage(), pageBase, bytesToCopy);

    PageTableEntry& pte = process.table->entradas[static_cast<size_t>(page)];
    pte.valido = true;
    pte.quadro = static_cast<uint16_t>(frame);
    pte.dirty = false;
    pte.lastAccess = 0;

    frameOwners_[static_cast<size_t>(frame)] = FrameOwner{pid, page, true};
    policy_->onLoad(frame);

    ++stats_.faults;
    ++stats_.perProcess[pid].faults;
    cycles += PAGE_FAULT_COST;
}

uint16_t MemorySystem::read(int pid, uint16_t logicalAddress, uint32_t& cycles) {
    ProcessEntry& process = entryFor(pid);
    if (logicalAddress >= process.backing->size()) {
        throwSegfault(pid, logicalAddress, process.backing->size(), false);
    }

    const size_t page = logicalAddress / pageSize_;
    const size_t offset = logicalAddress % pageSize_;
    if (page >= process.table->entradas.size()) {
        throwSegfault(pid, logicalAddress, process.backing->size(), false);
    }

    PageTableEntry& pte = process.table->entradas[page];
    if (!pte.valido) {
        loadPage(pid, static_cast<int>(page), cycles);
    } else {
        ++stats_.hits;
        ++stats_.perProcess[pid].hits;
    }

    const int frame = pte.quadro;
    policy_->onAccess(frame);
    ++pte.lastAccess;
    cycles += RAM_ACCESS_COST;
    return physical_.read(frame, offset);
}

void MemorySystem::write(int pid, uint16_t logicalAddress, uint16_t value, uint32_t& cycles) {
    ProcessEntry& process = entryFor(pid);
    if (logicalAddress >= process.backing->size()) {
        throwSegfault(pid, logicalAddress, process.backing->size(), true);
    }

    const size_t page = logicalAddress / pageSize_;
    const size_t offset = logicalAddress % pageSize_;
    if (page >= process.table->entradas.size()) {
        throwSegfault(pid, logicalAddress, process.backing->size(), true);
    }

    PageTableEntry& pte = process.table->entradas[page];
    if (!pte.valido) {
        loadPage(pid, static_cast<int>(page), cycles);
    } else {
        ++stats_.hits;
        ++stats_.perProcess[pid].hits;
    }

    const int frame = pte.quadro;
    physical_.write(frame, offset, value);
    process.backing->rawWrite(logicalAddress, value);
    pte.dirty = true;
    policy_->onAccess(frame);
    ++pte.lastAccess;
    cycles += RAM_ACCESS_COST;
}

const MemoryStats& MemorySystem::getStats() const {
    return stats_;
}

void MemorySystem::resetStats() {
    stats_.reset();
}

size_t MemorySystem::pageSize() const {
    return pageSize_;
}

size_t MemorySystem::frames() const {
    return physical_.frameCount();
}

std::string MemorySystem::replacementName() const {
    return policy_->name();
}

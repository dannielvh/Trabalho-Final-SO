#include "physical_memory.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

PhysicalMemory::PhysicalMemory(size_t frames, size_t frameSize)
    : frames_(frames), frameSize_(frameSize),
      data_(frames * frameSize, 0), free_(frames, true) {
    if (frames_ == 0 || frameSize_ == 0) {
        throw std::invalid_argument("PhysicalMemory: quadros e tamanho de quadro devem ser positivos");
    }
}

size_t PhysicalMemory::frameCount() const {
    return frames_;
}

size_t PhysicalMemory::frameSize() const {
    return frameSize_;
}

size_t PhysicalMemory::frameBase(int frame) const {
    if (frame < 0 || static_cast<size_t>(frame) >= frames_) {
        throw std::out_of_range("PhysicalMemory: quadro fisico invalido: " +
                                std::to_string(frame));
    }
    return static_cast<size_t>(frame) * frameSize_;
}

int PhysicalMemory::allocateFrame() {
    for (size_t i = 0; i < frames_; ++i) {
        if (free_[i]) {
            free_[i] = false;
            std::fill_n(data_.begin() + static_cast<std::ptrdiff_t>(i * frameSize_),
                        frameSize_, static_cast<uint16_t>(0));
            return static_cast<int>(i);
        }
    }
    return -1;
}

void PhysicalMemory::freeFrame(int frame) {
    if (frame < 0 || static_cast<size_t>(frame) >= frames_) {
        throw std::out_of_range("PhysicalMemory: quadro fisico invalido: " +
                                std::to_string(frame));
    }
    free_[static_cast<size_t>(frame)] = true;
}

bool PhysicalMemory::isFrameFree(int frame) const {
    if (frame < 0 || static_cast<size_t>(frame) >= frames_) return false;
    return free_[static_cast<size_t>(frame)];
}

uint16_t PhysicalMemory::read(int frame, size_t offset) const {
    if (offset >= frameSize_) {
        throw std::out_of_range("PhysicalMemory: offset fora do quadro: " +
                                std::to_string(offset));
    }
    return data_[frameBase(frame) + offset];
}

void PhysicalMemory::write(int frame, size_t offset, uint16_t value) {
    if (offset >= frameSize_) {
        throw std::out_of_range("PhysicalMemory: offset fora do quadro: " +
                                std::to_string(offset));
    }
    data_[frameBase(frame) + offset] = value;
}

void PhysicalMemory::copyFromFrame(int frame, const std::vector<uint16_t>& source,
                                   size_t sourceOffset, size_t count) {
    const size_t base = frameBase(frame);
    const size_t available = (sourceOffset < source.size()) ? source.size() - sourceOffset : 0;
    const size_t toCopy = std::min({count, frameSize_, available});
    for (size_t i = 0; i < toCopy; ++i) {
        data_[base + i] = source[sourceOffset + i];
    }
    for (size_t i = toCopy; i < frameSize_; ++i) {
        data_[base + i] = 0;
    }
}

void PhysicalMemory::copyToVector(int frame, std::vector<uint16_t>& destination,
                                  size_t destinationOffset, size_t count) const {
    const size_t base = frameBase(frame);
    const size_t available = (destinationOffset < destination.size())
        ? destination.size() - destinationOffset : 0;
    const size_t toCopy = std::min({count, frameSize_, available});
    for (size_t i = 0; i < toCopy; ++i) {
        destination[destinationOffset + i] = data_[base + i];
    }
}

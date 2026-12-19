#pragma once

#include <array>
#include <atomic>
#include <cstdint>

namespace vtb3
{

/** Lock-free, wait-free exchange of the latest value between one writer and one reader thread
    (classic triple buffer). The writer fills writeBuffer() and calls publish(); the reader calls
    acquire() and then reads readBuffer(). Neither side ever waits for the other.

    If several threads act as writer (or as reader), the caller serialises them on that side; the
    other side stays lock-free. */
template <typename T>
class TripleBuffer
{
public:
    explicit TripleBuffer(const T& initial = T {}) : buffers { initial, initial, initial } {}

    // ---- writer side ----
    T& writeBuffer() noexcept { return buffers[backIndex]; }

    void publish() noexcept
    {
        const auto previous = middle.exchange(static_cast<std::uint8_t>(backIndex | dirtyBit), std::memory_order_acq_rel);
        backIndex = previous & indexMask;
    }

    // ---- reader side ----
    /** Takes the latest published value, if there is a new one. Returns true if it changed. */
    bool acquire() noexcept
    {
        if ((middle.load(std::memory_order_acquire) & dirtyBit) == 0)
            return false;
        const auto previous = middle.exchange(frontIndex, std::memory_order_acq_rel);
        frontIndex = previous & indexMask;
        return true;
    }

    const T& readBuffer() const noexcept { return buffers[frontIndex]; }
    T& readBufferForUpdate() noexcept { return buffers[frontIndex]; }

private:
    static constexpr std::uint8_t dirtyBit = 4;
    static constexpr std::uint8_t indexMask = 3;

    std::array<T, 3> buffers;
    std::uint8_t backIndex = 0;
    std::atomic<std::uint8_t> middle { 1 };
    std::uint8_t frontIndex = 2;

    static_assert(std::atomic<std::uint8_t>::is_always_lock_free);
};

} // namespace vtb3

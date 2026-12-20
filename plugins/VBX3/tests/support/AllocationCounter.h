#pragma once

// Global operator new/delete replacement for VBX3Tests (AC-N-3.1). Every allocation goes through
// malloc/free; allocations are counted only on a thread whose counting flag is on.

#include <cstdint>

namespace vbx3::test
{

/** Allocations counted on this thread since the last reset. */
std::int64_t allocationCount() noexcept;
void resetAllocationCount() noexcept;
void setAllocationCounting(bool enabled) noexcept;

/** Counts allocations on this thread while it exists. */
class AllocationCountingScope
{
public:
    AllocationCountingScope() noexcept { setAllocationCounting(true); }
    ~AllocationCountingScope() { setAllocationCounting(false); }
    AllocationCountingScope(const AllocationCountingScope&) = delete;
    AllocationCountingScope& operator=(const AllocationCountingScope&) = delete;
};

} // namespace vbx3::test

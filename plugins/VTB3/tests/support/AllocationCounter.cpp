#include "AllocationCounter.h"

#include <cstdlib>
#include <new>

namespace
{
thread_local bool counting = false;
thread_local std::int64_t count = 0;

void* allocate(std::size_t size)
{
    if (counting)
        ++count;
    if (size == 0)
        size = 1;
    return std::malloc(size);
}

void* allocateAligned(std::size_t size, std::align_val_t alignment)
{
    if (counting)
        ++count;
    const auto align = static_cast<std::size_t>(alignment);
    if (size == 0)
        size = 1;
    size = (size + align - 1) / align * align; // aligned_alloc needs a multiple of the alignment
    return std::aligned_alloc(align, size);
}
} // namespace

namespace vtb3::test
{
std::int64_t allocationCount() noexcept { return count; }
void resetAllocationCount() noexcept { count = 0; }
void setAllocationCounting(bool enabled) noexcept { counting = enabled; }
} // namespace vtb3::test

// ---- Replacements of every form of operator new and delete ------------------------------------------

void* operator new(std::size_t size)
{
    if (auto* p = allocate(size))
        return p;
    throw std::bad_alloc();
}

void* operator new[](std::size_t size)
{
    if (auto* p = allocate(size))
        return p;
    throw std::bad_alloc();
}

void* operator new(std::size_t size, const std::nothrow_t&) noexcept { return allocate(size); }
void* operator new[](std::size_t size, const std::nothrow_t&) noexcept { return allocate(size); }

void* operator new(std::size_t size, std::align_val_t alignment)
{
    if (auto* p = allocateAligned(size, alignment))
        return p;
    throw std::bad_alloc();
}

void* operator new[](std::size_t size, std::align_val_t alignment)
{
    if (auto* p = allocateAligned(size, alignment))
        return p;
    throw std::bad_alloc();
}

void* operator new(std::size_t size, std::align_val_t alignment, const std::nothrow_t&) noexcept
{
    return allocateAligned(size, alignment);
}

void* operator new[](std::size_t size, std::align_val_t alignment, const std::nothrow_t&) noexcept
{
    return allocateAligned(size, alignment);
}

void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }
void operator delete(void* p, const std::nothrow_t&) noexcept { std::free(p); }
void operator delete[](void* p, const std::nothrow_t&) noexcept { std::free(p); }
void operator delete(void* p, std::align_val_t) noexcept { std::free(p); }
void operator delete[](void* p, std::align_val_t) noexcept { std::free(p); }
void operator delete(void* p, std::size_t, std::align_val_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t, std::align_val_t) noexcept { std::free(p); }
void operator delete(void* p, std::align_val_t, const std::nothrow_t&) noexcept { std::free(p); }
void operator delete[](void* p, std::align_val_t, const std::nothrow_t&) noexcept { std::free(p); }

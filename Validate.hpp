
#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

// Describes the loaded executable image.
// Valid address range: [base, base + size).
struct ModuleRange {
    std::uint64_t base{0};
    std::uint64_t size{0};

    [[nodiscard]] bool contains(
        std::uint64_t address,
        std::size_t length = 1
    ) const noexcept {

        if (size == 0 || length == 0 || address < base) {
            return false;
        }

        // Prevent integer overflow.
        if (base > std::numeric_limits<std::uint64_t>::max() - size) {
            return false;
        }

        const std::uint64_t end = base + size;
        const std::uint64_t requested =
            static_cast<std::uint64_t>(length);

        if (address >= end ||
            address > std::numeric_limits<std::uint64_t>::max() - requested) {
            return false;
        }

        return address + requested <= end;
    }
};

// Validates pointers against configured address bounds.
struct PtrPolicy {
    std::uint64_t lo{0};
    std::uint64_t hi{0};

    [[nodiscard]] bool plausible(
        std::uint64_t address
    ) const noexcept {

        return lo != 0 &&
               hi >= lo &&
               address >= lo &&
               address <= hi;
    }
};

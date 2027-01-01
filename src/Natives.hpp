#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <optional>
#include "BuildConfig.hpp"
#include "Validate.hpp"

// ASSUMED ABI, unverified: reverse the real invoker on 1.57 and adapt THIS type only.
// results[0] = scalar/bool/handle/pointer; Vector3 results = results[0..2], float in the low 32 bits.
using InvokeFn = void (*)(std::uint64_t hash, const std::uint64_t* args,
                          std::uint32_t argc, std::uint64_t* results);

struct NativeResult { std::array<std::uint64_t, 4> slot{}; };

[[nodiscard]] inline std::uint64_t argI(std::int64_t v) { return static_cast<std::uint64_t>(v); }
[[nodiscard]] inline std::uint64_t argF(float f) { std::uint32_t b; std::memcpy(&b, &f, 4); return b; }
[[nodiscard]] inline std::uint64_t argP(const void* p) { return reinterpret_cast<std::uint64_t>(p); }
[[nodiscard]] inline float resF(std::uint64_t s) {
    const auto b = static_cast<std::uint32_t>(s); float f; std::memcpy(&f, &b, 4); return f;
}

[[nodiscard]] inline std::optional<std::uint64_t>
resolveInModule(const Resolved& r, const ModuleRange& m) {
    if (!r.set()) return std::nullopt;
    std::uint64_t va = 0;
    switch (r.kind) {
    case AddrKind::RuntimeVa: va = *r.value; break;
    case AddrKind::Rva:
        if (*r.value > m.size) return std::nullopt;
        va = m.base + *r.value;
        break;
    case AddrKind::FileOffset: return std::nullopt;   // needs a section map
    }
    if (!m.contains(va, 1)) return std::nullopt;
    return va;
}

class Natives {
public:
    Natives(const BuildConfig& c, ModuleRange eboot) : cfg_(c), eboot_(eboot) {}
    [[nodiscard]] std::optional<NativeResult>
    call(const NativeRef& n, std::initializer_list<std::uint64_t> args) const {
        if (!n.set() || args.size() > kMaxArgs) return std::nullopt;
        const auto fn = resolveInModule(cfg_.NativeInvoker, eboot_);
        if (!fn) return std::nullopt;
        std::array<std::uint64_t, kMaxArgs> a{};
        std::size_t i = 0;
        for (const std::uint64_t v : args) a[i++] = v;
        NativeResult r{};
        reinterpret_cast<InvokeFn>(*fn)(*n.hash, a.data(),
                                        static_cast<std::uint32_t>(args.size()), r.slot.data());
        return r;
    }
private:
    static constexpr std::size_t kMaxArgs = 16;
    const BuildConfig& cfg_;
    ModuleRange eboot_;
};

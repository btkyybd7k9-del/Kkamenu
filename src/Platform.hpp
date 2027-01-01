#pragma once
#include <cstdint>
#include <optional>
#include "Validate.hpp"

namespace plat {
void log(const char* msg);
std::optional<ModuleRange> ebootRange();
bool installHook(std::uint64_t target, void* detour, void** original);
}

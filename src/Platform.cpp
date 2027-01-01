#include "Platform.hpp"
#include <optional>
#include "BuildConfig.hpp"
#include "Natives.hpp"
#include "Runtime.hpp"

// UNVERIFIED: header name, attribute macros, entry names and signatures below are recalled from the
// GoldHEN plugin_template and the module_start -> plugin_load rename. The compiler will tell you.
extern "C" {
#include <plugin_common.h>
}

namespace plat {
void log(const char* msg) { final_printf("[gtav_menu] %s\n", msg); }   // SDK logger, name recalled

// UNKNOWN (API, not a game value): wire this from the SDK's detour facility, copying how
// plugin_template / game_patch create a hook. Until then it reports failure and nothing is patched.
bool installHook(std::uint64_t, void*, void**) {
    log("installHook not wired to the SDK detour API yet");
    return false;
}

// UNKNOWN (API): fill from libkernel module info for the eboot (base + image size).
std::optional<ModuleRange> ebootRange() {
    log("ebootRange not wired yet");
    return std::nullopt;
}
}  // namespace plat

namespace {
BuildConfig g_cfg;
std::optional<Runtime> g_rt;
void (*g_orig)() = nullptr;     // ASSUMED: tick function is void(void)

void onTick() {
    if (g_rt) g_rt->tick();
    if (g_orig) g_orig();
}
}  // namespace

extern "C" {
attr_public const char* g_pluginName = "gtav_menu";
attr_public const char* g_pluginDesc = "GTA V CUSA00419 1.57 menu";
attr_public const char* g_pluginAuth = "you";
attr_public uint32_t g_pluginVersion = 0x00000100;

int32_t attr_module_hidden plugin_load(int32_t, const char*[]) {
    const auto range = plat::ebootRange();
    if (!range) return 0;                                   // stay loaded, inert
    if (g_cfg.EbootImageSize.set() && range->size != *g_cfg.EbootImageSize.value) {
        plat::log("eboot image size mismatch, refusing to hook");
        return 0;
    }
    const PtrPolicy ptrs{g_cfg.PtrRangeLo.value.value_or(0), g_cfg.PtrRangeHi.value.value_or(0)};
    g_rt.emplace(g_cfg, *range, ptrs);
    const auto target = resolveInModule(g_cfg.ScriptTickHook, *range);
    if (!target) { plat::log("ScriptTickHook unset, no hook installed"); return 0; }
    if (!plat::installHook(*target, reinterpret_cast<void*>(&onTick),
                           reinterpret_cast<void**>(&g_orig))) return 0;
    plat::log("loaded");
    return 0;
}

int32_t attr_module_hidden plugin_unload(int32_t, const char*[]) {
    // Hooks may still be reachable, so state is kept alive on purpose.
    plat::log("unload requested: staying resident");
    return 0;
}
}

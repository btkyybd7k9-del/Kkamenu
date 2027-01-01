
extern "C" {
attr_public const char* g_pluginName = "gtav_menu";
attr_public const char* g_pluginDesc = "GTA V CUSA00419 1.57 menu";
attr_public const char* g_pluginAuth = "you";
attr_public uint32_t g_pluginVersion = 0x00000100;

int32_t attr_module_hidden plugin_load(int32_t argc, const char* argv[]) {
    const auto range = plat::ebootRange();
    if (!range) return 0;

    if (g_cfg.EbootImageSize.set() &&
        range->size != *g_cfg.EbootImageSize.value) {
        plat::log("eboot image size mismatch, refusing to hook");
        return 0;
    }

    const PtrPolicy ptrs{
        g_cfg.PtrRangeLo.value.value_or(0),
        g_cfg.PtrRangeHi.value.value_or(0)
    };

    g_rt.emplace(g_cfg, *range, ptrs);

    const auto target = resolveInModule(g_cfg.ScriptTickHook, *range);
    if (!target) {
        plat::log("ScriptTickHook unset, no hook installed");
        return 0;
    }

    if (!plat::installHook(
            *target,
            reinterpret_cast<void*>(&onTick),
            reinterpret_cast<void**>(&g_orig))) {
        return 0;
    }

    plat::log("loaded");
    return 0;
}

int32_t attr_module_hidden plugin_unload(int32_t argc, const char* argv[]) {
    (void)argc;
    (void)argv;
    plat::log("unload requested");
    return 0;
}

// Entry points expected by the current crtprx.o.
int32_t module_start(size_t argc, const void* args) {
    (void)argc;
    (void)args;
    return plugin_load(0, nullptr);
}

int32_t module_stop(size_t argc, const void* args) {
    (void)argc;
    (void)args;
    return plugin_unload(0, nullptr);
}
}

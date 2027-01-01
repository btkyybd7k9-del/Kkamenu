#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include "BuildConfig.hpp"
#include "Model.hpp"
#include "Natives.hpp"
#include "Validate.hpp"

class Runtime {
public:
    Runtime(const BuildConfig& cfg, ModuleRange eboot, PtrPolicy ptrs)
        : cfg_(cfg), nat_(cfg_, eboot), ptrs_(ptrs) {}
    Runtime(const Runtime&) = delete;
    Runtime& operator=(const Runtime&) = delete;
    void tick();   // call once per game script tick

private:
    struct Teleport { bool active{false}; Vec3 target{}; std::uint32_t ticks{0}; };
    struct Drop { bool active{false}; Vec3 pos{}; std::uint32_t ticks{0}; };

    bool ready(Feature f);
    std::optional<std::uint64_t> selfPed();
    std::optional<std::uint64_t> selfPlayer();
    std::optional<Vec3> posOf(std::uint64_t entity);
    std::optional<Vec3> waypoint();
    std::optional<std::uint64_t> entityToMove();
    void move(std::uint64_t entity, Vec3 p);

    void pollInput();
    void refreshPlayers();
    void applyToggles();
    void execute(const Menu::Event& ev);
    void startTeleport(Vec3 p);
    void tickTeleport();
    void tickAutoTp();
    void startDrop(Vec3 p);
    void tickDrop();
    void applyHeist();

    void drawMenu();
    void drawRect(float x, float y, float w, float h, int r, int g, int b, int a);
    void drawText(const char* s, float x, float y, float scale, int r, int g, int b);
    void rowLabel(int i, char* out, std::size_t n) const;

    BuildConfig cfg_;
    Natives nat_;
    PtrPolicy ptrs_;
    Menu menu_;
    PlayerList players_;
    Teleport tp_;
    Drop drop_;
    std::optional<Vec3> lastWp_;
    std::array<bool, static_cast<std::size_t>(Action::Count)> prev_{};
    std::array<bool, static_cast<std::size_t>(Feature::Count)> warned_{};
};

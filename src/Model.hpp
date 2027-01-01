#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>

constexpr std::uint32_t joaat(const char* s) {
    std::uint32_t h = 0;
    for (; *s; ++s) {
        char ch = *s;
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch + 32);
        h += static_cast<std::uint8_t>(ch);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;  h ^= h >> 11;  h += h << 15;
    return h;
}

struct Vec3 { float x{}, y{}, z{}; };

// Assumption: map coordinates stay inside +-10000. Confirm on the build.
[[nodiscard]] inline bool plausibleWorldPos(const Vec3& p) {
    constexpr float kLimit = 10000.0f;
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) &&
           std::fabs(p.x) <= kLimit && std::fabs(p.y) <= kLimit && std::fabs(p.z) <= kLimit;
}

constexpr std::int32_t kMaxPlayers = 32;   // assumption: session slot count
constexpr std::size_t  kNameMax    = 32;

struct PlayerSlot { std::int32_t index{}; char name[kNameMax]{}; };
struct PlayerList { std::array<PlayerSlot, kMaxPlayers> slots{}; std::size_t count{0}; };

enum class Action : std::uint8_t {
    Godmode, NoRagdoll, NoWanted, AutoTpWaypoint, TpWaypointNow, MoneyDropSelf,
    HeistApply, OpenPlayers, TeleportToPlayer, DropMoneyOnPlayer, Count
};
enum class Screen : std::uint8_t { Closed, Self, Players, PlayerOptions };
enum class Input  : std::uint8_t { Open, Up, Down, Left, Right, Select, Back };

struct Item { const char* label; Action action; };
inline constexpr std::array<Item, 8> kSelfItems{{
    {"God mode", Action::Godmode}, {"No ragdoll", Action::NoRagdoll},
    {"No wanted level", Action::NoWanted}, {"Auto TP to waypoint", Action::AutoTpWaypoint},
    {"TP to waypoint now", Action::TpWaypointNow}, {"Money drop (self)", Action::MoneyDropSelf},
    {"Heist cut (left/right, select applies)", Action::HeistApply},
    {"Player list", Action::OpenPlayers}}};
inline constexpr std::array<Item, 2> kPlayerItems{{
    {"Teleport to player", Action::TeleportToPlayer},
    {"Drop money on player", Action::DropMoneyOnPlayer}}};

class Menu {
public:
    struct Event { Action action; std::int32_t player; };

    [[nodiscard]] Screen screen() const { return screen_; }
    [[nodiscard]] int cursor() const { return cursor_; }
    [[nodiscard]] int heistCut() const { return heistCut_; }
    [[nodiscard]] bool isOn(Action a) const { return on_[static_cast<std::size_t>(a)]; }

    [[nodiscard]] int rows(const PlayerList& pl) const {
        switch (screen_) {
        case Screen::Self: return static_cast<int>(kSelfItems.size());
        case Screen::Players: return static_cast<int>(pl.count);
        case Screen::PlayerOptions: return static_cast<int>(kPlayerItems.size());
        default: return 0;
        }
    }

    std::optional<Event> handle(Input in, const PlayerList& pl) {
        if (in == Input::Open) {
            screen_ = (screen_ == Screen::Closed) ? Screen::Self : Screen::Closed;
            cursor_ = 0;
            return std::nullopt;
        }
        if (screen_ == Screen::Closed) return std::nullopt;
        const int n = rows(pl);
        if (cursor_ >= n) cursor_ = n > 0 ? n - 1 : 0;
        switch (in) {
        case Input::Up:    if (n > 0) cursor_ = (cursor_ + n - 1) % n; break;
        case Input::Down:  if (n > 0) cursor_ = (cursor_ + 1) % n; break;
        case Input::Left:  adjustHeist(-5); break;
        case Input::Right: adjustHeist(+5); break;
        case Input::Back:  back(); break;
        case Input::Select: return select(pl);
        default: break;
        }
        return std::nullopt;
    }

private:
    void adjustHeist(int d) {
        if (screen_ != Screen::Self || kSelfItems[static_cast<std::size_t>(cursor_)].action != Action::HeistApply) return;
        heistCut_ += d;
        if (heistCut_ < 0) heistCut_ = 0;
        if (heistCut_ > 100) heistCut_ = 100;
    }
    void back() {
        if (screen_ == Screen::PlayerOptions) { screen_ = Screen::Players; cursor_ = 0; }
        else if (screen_ == Screen::Players) { screen_ = Screen::Self; cursor_ = static_cast<int>(kSelfItems.size()) - 1; }
        else screen_ = Screen::Closed;
    }
    std::optional<Event> select(const PlayerList& pl) {
        const std::size_t c = static_cast<std::size_t>(cursor_);
        switch (screen_) {
        case Screen::Self: {
            const Action a = kSelfItems[c].action;
            switch (a) {
            case Action::Godmode: case Action::NoRagdoll: case Action::NoWanted:
            case Action::AutoTpWaypoint:
                on_[static_cast<std::size_t>(a)] = !on_[static_cast<std::size_t>(a)];
                return std::nullopt;
            case Action::OpenPlayers: screen_ = Screen::Players; cursor_ = 0; return std::nullopt;
            default: return Event{a, -1};
            }
        }
        case Screen::Players:
            if (c >= pl.count) return std::nullopt;
            target_ = pl.slots[c].index; screen_ = Screen::PlayerOptions; cursor_ = 0;
            return std::nullopt;
        case Screen::PlayerOptions:
            return Event{kPlayerItems[c].action, target_};
        default: return std::nullopt;
        }
    }

    Screen screen_{Screen::Closed};
    int cursor_{0};
    std::int32_t target_{-1};
    int heistCut_{50};   // untuned default
    std::array<bool, static_cast<std::size_t>(Action::Count)> on_{};
};

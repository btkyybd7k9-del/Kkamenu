#include "Runtime.hpp"
#include <cmath>
#include <cstdio>
#include "Platform.hpp"

namespace {
constexpr float kProbeZ = 1000.0f;
constexpr std::uint32_t kTpMaxTicks = 180;
constexpr std::uint32_t kDropMaxTicks = 60;
constexpr std::int32_t kMoneyValue = 2000;

constexpr std::uint32_t kPickupHash = joaat("PICKUP_MONEY_VARIABLE");
constexpr std::uint32_t kModelHash = joaat("prop_money_bag_01");
constexpr const char* kTextLabel = "STRING";

bool flag(const std::optional<NativeResult>& r) {
    return r && (r->slot[0] & 1u) != 0;
}

char printable(char c) {
    return (c >= 32 && c < 127) ? c : '?';
}

bool nearXY(const Vec3& a, const Vec3& b) {
    return std::fabs(a.x - b.x) < 0.5f &&
           std::fabs(a.y - b.y) < 0.5f;
}

// Validates that a floating-point value is finite and within bounds.
bool finiteInRange(float value, float minimum, float maximum) noexcept {
    return std::isfinite(value) &&
           value >= minimum &&
           value <= maximum;
}

} // namespace

bool Runtime::ready(Feature f) {
    const char* miss = firstMissing(cfg_, f);
    if (!miss) return true;

    bool& w = warned_[static_cast<std::size_t>(f)];

    if (!w) {
        w = true;
        char buf[128];

        std::snprintf(
            buf,
            sizeof buf,
            "gated %s: missing %s",
            featureName(f),
            miss
        );

        plat::log(buf);
    }

    return false;
}

std::optional<std::uint64_t> Runtime::selfPed() {
    const auto r = nat_.call(cfg_.PlayerPedId, {});

    if (!r || r->slot[0] == 0)
        return std::nullopt;

    return r->slot[0];
}

std::optional<std::uint64_t> Runtime::selfPlayer() {
    const auto r = nat_.call(cfg_.PlayerId, {});

    if (!r)
        return std::nullopt;

    return r->slot[0];
}

std::optional<Vec3> Runtime::posOf(std::uint64_t entity) {
    const auto r = nat_.call(cfg_.GetEntityCoords, {entity, 1});

    if (!r)
        return std::nullopt;

    const Vec3 p{
        resF(r->slot[0]),
        resF(r->slot[1]),
        resF(r->slot[2])
    };

    if (!plausibleWorldPos(p))
        return std::nullopt;

    return p;
}

std::optional<Vec3> Runtime::waypoint() {
    const auto sprite = nat_.call(cfg_.GetWaypointBlipEnumId, {});

    if (!sprite)
        return std::nullopt;

    const auto blip = nat_.call(
        cfg_.GetFirstBlipInfoId,
        {sprite->slot[0]}
    );

    if (!blip || blip->slot[0] == 0)
        return std::nullopt;

    if (!flag(nat_.call(cfg_.DoesBlipExist, {blip->slot[0]})))
        return std::nullopt;

    const auto c = nat_.call(
        cfg_.GetBlipInfoIdCoord,
        {blip->slot[0]}
    );

    if (!c)
        return std::nullopt;

    const Vec3 p{
        resF(c->slot[0]),
        resF(c->slot[1]),
        resF(c->slot[2])
    };

    if (!plausibleWorldPos(p))
        return std::nullopt;

    return p;
}

std::optional<std::uint64_t> Runtime::entityToMove() {
    const auto ped = selfPed();

    if (!ped)
        return std::nullopt;

    if (flag(nat_.call(cfg_.IsPedInAnyVehicle, {*ped, 0}))) {
        const auto v = nat_.call(
            cfg_.GetVehiclePedIsIn,
            {*ped, 0}
        );

        if (v && v->slot[0] != 0)
            return v->slot[0];
    }

    return ped;
}

void Runtime::move(std::uint64_t e, Vec3 p) {
    (void)nat_.call(
        cfg_.SetEntityCoords,
        {e, argF(p.x), argF(p.y), argF(p.z), 0, 0, 0, 1}
    );
}

void Runtime::pollInput() {
    struct Map {
        const ControlRef* c;
        Input in;
    };

    const Map maps[] = {
        {&cfg_.CtrlOpen, Input::Open},
        {&cfg_.CtrlUp, Input::Up},
        {&cfg_.CtrlDown, Input::Down},
        {&cfg_.CtrlLeft, Input::Left},
        {&cfg_.CtrlRight, Input::Right},
        {&cfg_.CtrlSelect, Input::Select},
        {&cfg_.CtrlBack, Input::Back}
    };

    for (const Map& m : maps) {
        if (!m.c->id)
            continue;

        if (!flag(nat_.call(
            cfg_.IsDisabledControlJustPressed,
            {0, argI(*m.c->id)}
        )))
            continue;

        if (const auto ev = menu_.handle(m.in, players_))
            execute(*ev);
    }
}

void Runtime::refreshPlayers() {
    players_.count = 0;

    if (!ready(Feature::PlayerList))
        return;

    for (std::int32_t i = 0; i < kMaxPlayers; ++i) {
        if (!flag(nat_.call(
            cfg_.NetworkIsPlayerActive,
            {argI(i)}
        )))
            continue;

        const auto r = nat_.call(
            cfg_.GetPlayerName,
            {argI(i)}
        );

        if (!r || !ptrs_.plausible(r->slot[0]))
            continue;

        PlayerSlot& s = players_.slots[players_.count];

        s.index = i;

        const char* src =
            reinterpret_cast<const char*>(r->slot[0]);

        std::size_t n = 0;

        for (; n + 1 < kNameMax && src[n] != '\0'; ++n)
            s.name[n] = printable(src[n]);

        s.name[n] = '\0';

        ++players_.count;
    }
}

void Runtime::applyToggles() {
    auto run = [&](Action act, Feature f, auto&& apply) {
        const std::size_t i = static_cast<std::size_t>(act);
        const bool want = menu_.isOn(act);

        if (!want && !prev_[i])
            return;

        if (!ready(f))
            return;

        apply(want);
        prev_[i] = want;
    };

    run(Action::Godmode, Feature::Godmode, [&](bool on) {
        const auto ped = selfPed();
        const auto pl = selfPlayer();

        if (!ped || !pl)
            return;

        (void)nat_.call(
            cfg_.SetEntityInvincible,
            {*ped, on ? 1u : 0u}
        );

        (void)nat_.call(
            cfg_.SetPlayerInvincible,
            {*pl, on ? 1u : 0u}
        );
    });

    run(Action::NoRagdoll, Feature::NoRagdoll, [&](bool on) {
        const auto ped = selfPed();

        if (ped) {
            (void)nat_.call(
                cfg_.SetPedCanRagdoll,
                {*ped, on ? 0u : 1u}
            );
        }
    });

    run(Action::NoWanted, Feature::NoWanted, [&](bool on) {
        if (!on)
            return;

        const auto pl = selfPlayer();

        if (!pl)
            return;

        const auto lvl = nat_.call(
            cfg_.GetPlayerWantedLevel,
            {*pl}
        );

        if (lvl && static_cast<std::int32_t>(lvl->slot[0]) > 0) {
            (void)nat_.call(
                cfg_.ClearPlayerWantedLevel,
                {*pl}
            );
        }
    });
}

void Runtime::execute(const Menu::Event& ev) {
    switch (ev.action) {
    case Action::TpWaypointNow:
        if (ready(Feature::Waypoint)) {
            if (const auto wp = waypoint())
                startTeleport(*wp);
            else
                plat::log("no waypoint set");
        }
        break;

    case Action::MoneyDropSelf:
        if (ready(Feature::Money)) {
            if (const auto ped = selfPed()) {
                if (const auto p = posOf(*ped))
                    startDrop(*p);
            }
        }
        break;

    case Action::HeistApply:
        if (ready(Feature::Heist))
            applyHeist();
        break;

    case Action::TeleportToPlayer:
        if (ready(Feature::TeleportToPlayer) &&
            flag(nat_.call(
                cfg_.NetworkIsPlayerActive,
                {argI(ev.player)}
            ))) {

            const auto ped = nat_.call(
                cfg_.GetPlayerPed,
                {argI(ev.player)}
            );

            const auto ent = entityToMove();

            if (ped && ent) {
                if (auto p = posOf(ped->slot[0])) {
                    p->z += 1.0f;
                    move(*ent, *p);
                }
            }
        }
        break;

    case Action::DropMoneyOnPlayer:
        if (ready(Feature::DropOnPlayer) &&
            flag(nat_.call(
                cfg_.NetworkIsPlayerActive,
                {argI(ev.player)}
            ))) {

            const auto ped = nat_.call(
                cfg_.GetPlayerPed,
                {argI(ev.player)}
            );

            if (ped) {
                if (const auto p = posOf(ped->slot[0]))
                    startDrop(*p);
            }
        }
        break;

    default:
        break;
    }
}

void Runtime::startTeleport(Vec3 p) {
    tp_ = Teleport{true, p, 0};
}

void Runtime::tickTeleport() {
    if (!tp_.active)
        return;

    const auto ent = entityToMove();

    if (!ent || !ready(Feature::Waypoint)) {
        tp_.active = false;
        return;
    }

    if (++tp_.ticks > kTpMaxTicks) {
        plat::log("waypoint tp: no ground found, aborted");
        tp_.active = false;
        return;
    }

    const Vec3 t = tp_.target;

    if (tp_.ticks == 1)
        move(*ent, {t.x, t.y, kProbeZ});

    (void)nat_.call(
        cfg_.RequestCollisionAtCoord,
        {argF(t.x), argF(t.y), argF(kProbeZ)}
    );

    float z = 0.0f;

    const auto r = nat_.call(
        cfg_.GetGroundZFor3dCoord,
        {argF(t.x), argF(t.y), argF(kProbeZ), argP(&z), 0}
    );

    if (flag(r) && finiteInRange(z, -200.0f, 2500.0f)) {
        move(*ent, {t.x, t.y, z + 1.0f});
        tp_.active = false;
    }
}

void Runtime::tickAutoTp() {
    if (!menu_.isOn(Action::AutoTpWaypoint)) {
        lastWp_.reset();
        return;
    }

    if (tp_.active || !ready(Feature::Waypoint))
        return;

    const auto wp = waypoint();

    if (!wp) {
        lastWp_.reset();
        return;
    }

    if (lastWp_ && nearXY(*lastWp_, *wp))
        return;

    lastWp_ = wp;
    startTeleport(*wp);
}

void Runtime::startDrop(Vec3 p) {
    drop_ = Drop{true, p, 0};
}

void Runtime::tickDrop() {
    if (!drop_.active)
        return;

    if (++drop_.ticks > kDropMaxTicks) {
        plat::log("money drop: model never loaded, check pickup and model names");
        drop_.active = false;
        return;
    }

    (void)nat_.call(cfg_.RequestModel, {kModelHash});

    if (!flag(nat_.call(cfg_.HasModelLoaded, {kModelHash})))
        return;

    const Vec3 p = drop_.pos;

    (void)nat_.call(
        cfg_.CreateAmbientPickup,
        {
            kPickupHash,
            argF(p.x),
            argF(p.y),
            argF(p.z + 0.5f),
            0,
            argI(kMoneyValue),
            kModelHash,
            0,
            1
        }
    );

    drop_.active = false;
}

void Runtime::applyHeist() {
    if (cfg_.HeistCutAddress.kind != AddrKind::RuntimeVa) {
        plat::log("heist: address must be RuntimeVa");
        return;
    }

    const std::uint64_t va = *cfg_.HeistCutAddress.value;

    if (!ptrs_.plausible(va)) {
        plat::log("heist: address outside pointer range");
        return;
    }

    volatile std::int32_t* p =
        reinterpret_cast<volatile std::int32_t*>(va);

    const std::int32_t want = menu_.heistCut();

    *p = want;

    if (*p != want)
        plat::log("heist: readback mismatch");
}

void Runtime::drawRect(
    float x, float y, float w, float h,
    int r, int g, int b, int a
) {
    (void)nat_.call(
        cfg_.DrawRect,
        {
            argF(x), argF(y), argF(w), argF(h),
            argI(r), argI(g), argI(b), argI(a)
        }
    );
}

void Runtime::drawText(
    const char* s, float x, float y, float scale,
    int r, int g, int b
) {
    (void)nat_.call(
        cfg_.SetTextScale,
        {argF(0.0f), argF(scale)}
    );

    (void)nat_.call(
        cfg_.SetTextColour,
        {argI(r), argI(g), argI(b), 255}
    );

    (void)nat_.call(
        cfg_.BeginTextCommandDisplayText,
        {argP(kTextLabel)}
    );

    (void)nat_.call(
        cfg_.AddTextComponentSubstringPlayerName,
        {argP(s)}
    );

    (void)nat_.call(
        cfg_.EndTextCommandDisplayText,
        {argF(x), argF(y), 0}
    );
}

void Runtime::rowLabel(int i, char* out, std::size_t n) const {
    const std::size_t k = static_cast<std::size_t>(i);

    switch (menu_.screen()) {
    case Screen::Self: {
        const Item& it = kSelfItems[k];

        switch (it.action) {
        case Action::Godmode:
        case Action::NoRagdoll:
        case Action::NoWanted:
        case Action::AutoTpWaypoint:
            std::snprintf(
                out, n, "%s  %s",
                it.label,
                menu_.isOn(it.action) ? "ON" : "OFF"
            );
            break;

        case Action::HeistApply:
            std::snprintf(out, n, "%s  %d", it.label, menu_.heistCut());
            break;

        default:
            std::snprintf(out, n, "%s", it.label);
            break;
        }
        break;
    }

    case Screen::Players:
        std::snprintf(out, n, "%s", players_.slots[k].name);
        break;

    case Screen::PlayerOptions:
        std::snprintf(out, n, "%s", kPlayerItems[k].label);
        break;

    default:
        out[0] = '\0';
        break;
    }
}

void Runtime::drawMenu() {
    constexpr float kX = 0.16f;
    constexpr float kW = 0.28f;
    constexpr float kRowH = 0.036f;
    constexpr float kTop = 0.17f;

    const char* title =
        menu_.screen() == Screen::Self ? "SELF" :
        menu_.screen() == Screen::Players ? "PLAYERS" :
        "PLAYER OPTIONS";

    drawRect(kX, 0.12f, kW, 0.05f, 220, 0, 0, 255);

    drawText(
        title,
        kX - kW / 2 + 0.01f,
        0.105f,
        0.5f,
        255, 255, 255
    );

    const int n = menu_.rows(players_);

    if (n == 0) {
        drawRect(kX, kTop, kW, kRowH, 10, 10, 10, 230);

        drawText(
            "nobody here",
            kX - kW / 2 + 0.01f,
            kTop - 0.014f,
            0.35f,
            255, 255, 255
        );

        return;
    }

    for (int i = 0; i < n; ++i) {
        const float y = kTop + static_cast<float>(i) * kRowH;
        const bool sel = (i == menu_.cursor());

        drawRect(
            kX, y, kW, kRowH,
            sel ? 255 : 10,
            sel ? 40 : 10,
            sel ? 0 : 10,
            230
        );

        char buf[96];
        rowLabel(i, buf, sizeof buf);

        drawText(
            buf,
            kX - kW / 2 + 0.01f,
            y - 0.014f,
            0.35f,
            255, 255, 255
        );
    }
}

void Runtime::tick() {
    if (!ready(Feature::Menu))
        return;

    pollInput();
    refreshPlayers();
    applyToggles();
    tickAutoTp();
    tickTeleport();
    tickDrop();

    if (menu_.screen() != Screen::Closed)
        drawMenu();
}

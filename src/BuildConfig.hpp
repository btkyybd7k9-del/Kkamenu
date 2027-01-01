#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

enum class AddrKind { FileOffset, Rva, RuntimeVa };

struct Resolved {
    std::optional<std::uint64_t> value;   // nullopt = UNSET, never 0
    AddrKind kind{AddrKind::RuntimeVa};
    const char* source{"unset"};
    [[nodiscard]] bool set() const { return value.has_value(); }
};
struct NativeRef {
    const char* name;
    std::optional<std::uint64_t> hash;    // unset until read from this build's native table
    [[nodiscard]] bool set() const { return hash.has_value(); }
};
struct ControlRef {
    const char* name;
    std::optional<std::int32_t> id;
    [[nodiscard]] bool set() const { return id.has_value(); }
};

struct BuildConfig {
    const char* titleId  = "CUSA00419";   // told by user
    const char* appVer   = "1.57";        // told by user
    const char* firmware = "14.05";       // told by user, unconfirmed

    Resolved EbootImageSize;              // UNSET
    Resolved ScriptTickHook;              // UNSET: per-frame script tick function
    Resolved NativeInvoker;               // UNSET: function that calls a native by hash
    Resolved PtrRangeLo;                  // UNSET: lowest plausible heap pointer
    Resolved PtrRangeHi;                  // UNSET: highest plausible heap pointer
    Resolved HeistCutAddress;             // UNSET: runtime VA of the cut int32 (RuntimeVa only)

    NativeRef PlayerId{"PLAYER_ID"};
    NativeRef PlayerPedId{"PLAYER_PED_ID"};
    NativeRef SetEntityInvincible{"SET_ENTITY_INVINCIBLE"};
    NativeRef SetPlayerInvincible{"SET_PLAYER_INVINCIBLE"};
    NativeRef SetPedCanRagdoll{"SET_PED_CAN_RAGDOLL"};
    NativeRef GetPlayerWantedLevel{"GET_PLAYER_WANTED_LEVEL"};
    NativeRef ClearPlayerWantedLevel{"CLEAR_PLAYER_WANTED_LEVEL"};
    NativeRef GetWaypointBlipEnumId{"GET_WAYPOINT_BLIP_ENUM_ID"};
    NativeRef GetFirstBlipInfoId{"GET_FIRST_BLIP_INFO_ID"};
    NativeRef DoesBlipExist{"DOES_BLIP_EXIST"};
    NativeRef GetBlipInfoIdCoord{"GET_BLIP_INFO_ID_COORD"};
    NativeRef GetGroundZFor3dCoord{"GET_GROUND_Z_FOR_3D_COORD"};
    NativeRef RequestCollisionAtCoord{"REQUEST_COLLISION_AT_COORD"};
    NativeRef SetEntityCoords{"SET_ENTITY_COORDS"};
    NativeRef IsPedInAnyVehicle{"IS_PED_IN_ANY_VEHICLE"};
    NativeRef GetVehiclePedIsIn{"GET_VEHICLE_PED_IS_IN"};
    NativeRef GetEntityCoords{"GET_ENTITY_COORDS"};
    NativeRef GetPlayerPed{"GET_PLAYER_PED"};
    NativeRef NetworkIsPlayerActive{"NETWORK_IS_PLAYER_ACTIVE"};
    NativeRef GetPlayerName{"GET_PLAYER_NAME"};
    NativeRef CreateAmbientPickup{"CREATE_AMBIENT_PICKUP"};
    NativeRef RequestModel{"REQUEST_MODEL"};
    NativeRef HasModelLoaded{"HAS_MODEL_LOADED"};
    NativeRef IsDisabledControlJustPressed{"IS_DISABLED_CONTROL_JUST_PRESSED"};
    NativeRef DrawRect{"DRAW_RECT"};
    NativeRef SetTextScale{"SET_TEXT_SCALE"};
    NativeRef SetTextColour{"SET_TEXT_COLOUR"};
    NativeRef BeginTextCommandDisplayText{"BEGIN_TEXT_COMMAND_DISPLAY_TEXT"};
    NativeRef AddTextComponentSubstringPlayerName{"ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME"};
    NativeRef EndTextCommandDisplayText{"END_TEXT_COMMAND_DISPLAY_TEXT"};

    ControlRef CtrlOpen{"CTRL_OPEN"};
    ControlRef CtrlUp{"CTRL_UP"};
    ControlRef CtrlDown{"CTRL_DOWN"};
    ControlRef CtrlLeft{"CTRL_LEFT"};
    ControlRef CtrlRight{"CTRL_RIGHT"};
    ControlRef CtrlSelect{"CTRL_SELECT"};
    ControlRef CtrlBack{"CTRL_BACK"};
};

enum class Feature : std::uint8_t {
    Menu, Godmode, NoRagdoll, NoWanted, Waypoint, PlayerList,
    TeleportToPlayer, Money, DropOnPlayer, Heist, Count
};

[[nodiscard]] inline const char* featureName(Feature f) {
    switch (f) {
    case Feature::Menu: return "Menu";
    case Feature::Godmode: return "Godmode";
    case Feature::NoRagdoll: return "NoRagdoll";
    case Feature::NoWanted: return "NoWanted";
    case Feature::Waypoint: return "Waypoint";
    case Feature::PlayerList: return "PlayerList";
    case Feature::TeleportToPlayer: return "TeleportToPlayer";
    case Feature::Money: return "Money";
    case Feature::DropOnPlayer: return "DropOnPlayer";
    case Feature::Heist: return "Heist";
    default: return "?";
    }
}

struct Need { const char* name; bool ok; };
template <std::size_t N>
[[nodiscard]] const char* firstBad(const std::array<Need, N>& l) {
    for (const Need& n : l) if (!n.ok) return n.name;
    return nullptr;
}

#define NEED(x) Need{#x, c.x.set()}
// nullptr = feature ready; otherwise the name of the first unset value.
[[nodiscard]] inline const char* firstMissing(const BuildConfig& c, Feature f) {
    switch (f) {
    case Feature::Menu:
        return firstBad(std::array{NEED(NativeInvoker), NEED(IsDisabledControlJustPressed),
            NEED(DrawRect), NEED(SetTextScale), NEED(SetTextColour),
            NEED(BeginTextCommandDisplayText), NEED(AddTextComponentSubstringPlayerName),
            NEED(EndTextCommandDisplayText), NEED(CtrlOpen), NEED(CtrlUp), NEED(CtrlDown),
            NEED(CtrlLeft), NEED(CtrlRight), NEED(CtrlSelect), NEED(CtrlBack)});
    case Feature::Godmode:
        return firstBad(std::array{NEED(NativeInvoker), NEED(PlayerId), NEED(PlayerPedId),
            NEED(SetEntityInvincible), NEED(SetPlayerInvincible)});
    case Feature::NoRagdoll:
        return firstBad(std::array{NEED(NativeInvoker), NEED(PlayerPedId), NEED(SetPedCanRagdoll)});
    case Feature::NoWanted:
        return firstBad(std::array{NEED(NativeInvoker), NEED(PlayerId),
            NEED(GetPlayerWantedLevel), NEED(ClearPlayerWantedLevel)});
    case Feature::Waypoint:
        return firstBad(std::array{NEED(NativeInvoker), NEED(PlayerPedId),
            NEED(GetWaypointBlipEnumId), NEED(GetFirstBlipInfoId), NEED(DoesBlipExist),
            NEED(GetBlipInfoIdCoord), NEED(GetGroundZFor3dCoord), NEED(RequestCollisionAtCoord),
            NEED(SetEntityCoords), NEED(IsPedInAnyVehicle), NEED(GetVehiclePedIsIn)});
    case Feature::PlayerList:
        return firstBad(std::array{NEED(NativeInvoker), NEED(NetworkIsPlayerActive),
            NEED(GetPlayerName), NEED(PtrRangeLo), NEED(PtrRangeHi)});
    case Feature::TeleportToPlayer:
        return firstBad(std::array{NEED(NativeInvoker), NEED(PlayerPedId), NEED(GetPlayerPed),
            NEED(GetEntityCoords), NEED(SetEntityCoords), NEED(IsPedInAnyVehicle),
            NEED(GetVehiclePedIsIn), NEED(NetworkIsPlayerActive)});
    case Feature::Money:
        return firstBad(std::array{NEED(NativeInvoker), NEED(PlayerPedId), NEED(GetEntityCoords),
            NEED(CreateAmbientPickup), NEED(RequestModel), NEED(HasModelLoaded)});
    case Feature::DropOnPlayer:
        return firstBad(std::array{NEED(NativeInvoker), NEED(GetPlayerPed), NEED(GetEntityCoords),
            NEED(CreateAmbientPickup), NEED(RequestModel), NEED(HasModelLoaded),
            NEED(NetworkIsPlayerActive)});
    case Feature::Heist:
        return firstBad(std::array{NEED(HeistCutAddress), NEED(PtrRangeLo), NEED(PtrRangeHi)});
    default: return "unknown feature";
    }
}
#undef NEED

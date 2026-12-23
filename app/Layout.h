#pragma once
#include "rmx/Parameters.h"
#include <array>
#include <string_view>

// Control positions on the 1280 x 380 panel under the waveforms.
namespace deck {
using rmx::Param;

inline constexpr float kPanelWidth = 1280, kPanelHeight = 380;
// Mixxx draws the waveforms above this line.
inline constexpr float kPanelTop = 340;
// Bass Kill, Menu and Release stay on every page, right of this line.
inline constexpr float kSideLeft = 1074;

struct Rect {
    float x, y, w, h;
    constexpr bool contains(float px, float py) const {
        return px >= x && px < x + w && py >= y && py < y + h;
    }
};

enum class Page { Effects, Menu, Library, Every };
enum class Kind {
    Scene,
    Slider,
    Pad,
    Strip,
    Toggle,
    Bank,
    BassKill,
    Menu,
    Lever,
    Tap,
    Nudge,
    ReleaseType,
    Reset,
    Library,
    Power
};

struct Item {
    Kind kind;
    Page page;
    Rect rect;
    std::string_view label;
    int value{};
    Param param{Param::Count};
};

inline constexpr float leverTravel = 338 - 82;
inline constexpr std::array items{
    // Values are engine scene numbers.
    Item{Kind::Scene, Page::Effects, {8, 34, 156, 82}, "HPF\nECHO", 5},
    Item{Kind::Scene, Page::Effects, {167, 34, 156, 82}, "BPF\nECHO", 0},
    Item{Kind::Scene, Page::Effects, {326, 34, 156, 82}, "LPF\nECHO", 6},
    Item{Kind::Scene, Page::Effects, {8, 120, 156, 82}, "SPIRAL\nUP", 3},
    Item{Kind::Scene, Page::Effects, {167, 120, 156, 82}, "REVERB\nUP", 4},
    Item{Kind::Scene, Page::Effects, {326, 120, 156, 82}, "NOISE", 2},
    Item{Kind::Scene, Page::Effects, {8, 206, 156, 82}, "SPIRAL\nDOWN", 8},
    Item{Kind::Scene, Page::Effects, {167, 206, 156, 82}, "REVERB\nDOWN", 9},
    Item{Kind::Scene, Page::Effects, {326, 206, 156, 82}, "CRUSH\nECHO", 7},
    Item{Kind::Slider, Page::Effects, {8, 292, 234, 80}, "DEPTH", 0, Param::SceneDepth},
    Item{Kind::Slider, Page::Effects, {246, 292, 116, 80}, "SUB 1", 0, Param::SceneTime},
    Item{Kind::Slider, Page::Effects, {366, 292, 116, 80}, "SUB 2", 0, Param::SceneResonance},

    Item{Kind::Pad, Page::Effects, {504, 34, 137, 82}, "KICK", 0},
    Item{Kind::Pad, Page::Effects, {645, 34, 137, 82}, "SNARE", 1},
    Item{Kind::Pad, Page::Effects, {786, 34, 137, 82}, "CLAP", 2},
    Item{Kind::Pad, Page::Effects, {927, 34, 137, 82}, "HI-HAT", 3},
    Item{Kind::Strip, Page::Effects, {504, 120, 560, 168}, "", 0, Param::XRoll},
    Item{Kind::Toggle, Page::Effects, {504, 292, 184, 80}, "HOLD", 0, Param::XHold},
    Item{Kind::Toggle, Page::Effects, {692, 292, 184, 80}, "OVERDUB", 0, Param::Overdub},
    Item{Kind::Bank, Page::Effects, {880, 292, 184, 80}, "BANK"},

    Item{Kind::Tap, Page::Menu, {167, 34, 156, 82}, "TAP"},
    Item{Kind::Toggle, Page::Menu, {326, 34, 156, 82}, "AUTO\nTEMPO", 0, Param::AutoTempo},
    Item{Kind::Toggle, Page::Menu, {8, 120, 156, 82}, "QUANTIZE", 0, Param::Quantize},
    Item{Kind::Nudge, Page::Menu, {167, 120, 156, 82}, "NUDGE -", -1},
    Item{Kind::Nudge, Page::Menu, {326, 120, 156, 82}, "NUDGE +", 1},
    Item{Kind::Toggle, Page::Menu, {8, 206, 156, 82}, "BYPASS", 0, Param::Bypass},
    Item{Kind::Reset, Page::Menu, {167, 206, 156, 82}, "ALL OFF"},
    Item{Kind::Library, Page::Menu, {326, 206, 156, 82}, "LIBRARY"},
    Item{Kind::ReleaseType, Page::Menu, {504, 34, 184, 82}, "BACK\nSPIN", 0},
    Item{Kind::ReleaseType, Page::Menu, {692, 34, 184, 82}, "ECHO", 1},
    Item{Kind::ReleaseType, Page::Menu, {880, 34, 184, 82}, "VINYL\nBRAKE", 2},
    Item{Kind::Slider, Page::Menu, {504, 120, 372, 82}, "DRUM LEVEL", 0, Param::XLevel},
    Item{Kind::Power, Page::Menu, {880, 292, 184, 80}, "HOLD TO\nPOWER OFF"},

    Item{Kind::BassKill, Page::Every, {1086, 34, 82, 254}, "BASS\nKILL"},
    Item{Kind::Menu, Page::Every, {1086, 292, 82, 80}, "MENU"},
    Item{Kind::Lever, Page::Every, {1190, 34, 82, 338}, "", 0, Param::ReleaseAmount},
};

constexpr bool onPage(const Item& item, Page page) {
    return item.page == Page::Every || item.page == page;
}
} // namespace deck

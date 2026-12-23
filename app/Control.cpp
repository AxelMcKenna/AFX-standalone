#include "Control.h"
#include "rmx/PanelController.h"
#include <algorithm>

namespace deck {
namespace {
constexpr float kSliderTravel = 234;
constexpr double kPowerSeconds = 2, kBrowseSeconds = 10;
} // namespace

bool Control::held(const Item& item) const {
    return std::any_of(touches.begin(), touches.end(), [&](const Touch& t) { return t.item == &item; });
}

bool Control::bassKilled() const {
    return get(Param::IsolateOn) > .5f && get(Param::IsolateMode) < .5f && get(Param::Low) < -.99f;
}

bool Control::rolling() const {
    const bool touched = std::any_of(touches.begin(), touches.end(),
                                     [](const Touch& t) { return t.item->kind == Kind::Strip; });
    // The engine clears Hold itself after a release.
    return touched || (latched && get(Param::XHold) > .5f);
}

void Control::setStrip(const Item& item, float x) {
    const float step = std::clamp(std::floor((x - item.rect.x) / item.rect.w * 8), 0.f, 7.f);
    if (get(Param::XRoll) == step && rolling())
        return;
    set(Param::XRoll, step);
    engine.enqueue({rmx::EventType::RollPosition});
}

void Control::setLever(const Item& item, float y) {
    const float handle = item.rect.h - leverTravel;
    set(Param::ReleaseAmount, std::clamp((y - item.rect.y - handle / 2) / leverTravel, 0.f, 1.f));
}

void Control::down(uint64_t finger, float x, float y, double now) {
    up(finger);
    const auto found = std::find_if(items.begin(), items.end(), [&](const Item& item) {
        return onPage(item, current) && item.rect.contains(x, y);
    });
    if (found == items.end() || held(*found))
        return;
    const Item& item = *found;

    const auto send = [&](rmx::Event event) { engine.enqueue(event); };
    // Reuse the hardware panel's behaviour instead of restating it.
    const auto panel = [&](rmx::panel::Kind kind, Param param, int action = 0) {
        rmx::panel::activate(
            {{}, kind, param, {}, static_cast<float>(item.value), action}, [&](Param p) { return get(p); },
            [&](Param p, float v) { set(p, v); }, send);
    };
    switch (item.kind) {
    case Kind::Scene: {
        const bool same = get(Param::SceneOn) > .5f && static_cast<int>(get(Param::SceneType)) == item.value;
        set(Param::SceneType, static_cast<float>(item.value));
        set(Param::SceneOn, same ? 0 : 1);
        break;
    }
    case Kind::Pad:
        pad = item.value;
        panel(rmx::panel::Kind::Pad, Param::Bank);
        break;
    case Kind::Strip:
        // The engine drops its selection after a release, and has none at startup.
        // Without one a roll is silent.
        engine.enqueue({rmx::EventType::SelectPad, static_cast<uint8_t>(pad)});
        setStrip(item, x);
        engine.enqueue({rmx::EventType::RollStart, static_cast<uint8_t>(pad)});
        latched = false;
        break;
    case Kind::Lever:
        setLever(item, y);
        break;
    case Kind::Toggle:
        panel(rmx::panel::Kind::Toggle, item.param);
        break;
    case Kind::Bank:
        panel(rmx::panel::Kind::Action, Param::Bank, 9);
        break;
    case Kind::BassKill: {
        const bool on = !bassKilled();
        set(Param::IsolateMode, 0);
        set(Param::IsolateMinLow, 3);
        set(Param::Low, on ? -1.f : 0.f);
        set(Param::Mid, 0);
        set(Param::High, 0);
        set(Param::IsolateOn, on);
        break;
    }
    case Kind::Tap:
        engine.enqueue({rmx::EventType::Tap});
        break;
    case Kind::Nudge:
        engine.enqueue({rmx::EventType::NudgeStart, 0, static_cast<float>(item.value)});
        break;
    case Kind::ReleaseType:
        set(Param::ReleaseType, static_cast<float>(item.value));
        break;
    case Kind::Reset:
        engine.enqueue({rmx::EventType::Panic});
        break;
    case Kind::Menu:
        show(current == Page::Effects ? Page::Menu : Page::Effects);
        break;
    case Kind::Library:
        show(Page::Library);
        break;
    case Kind::Slider:
    case Kind::Power:
        break;
    }
    if (onPage(item, current))
        touches.push_back({finger, &item, x, now});
}

void Control::move(uint64_t finger, float x, float y) {
    for (Touch& touch : touches) {
        if (touch.finger != finger)
            continue;
        const Item& item = *touch.item;
        if (item.kind == Kind::Strip)
            setStrip(item, x);
        else if (item.kind == Kind::Lever)
            setLever(item, y);
        else if (item.kind == Kind::Slider && x != touch.x) {
            const auto& info = rmx::parameters[static_cast<size_t>(item.param)];
            set(item.param, get(item.param) + (x - touch.x) / kSliderTravel * (info.max - info.min));
            if (item.param == Param::SceneDepth)
                set(Param::SceneOn, 1);
        }
        touch.x = x;
    }
}

void Control::release(const Touch& touch) {
    switch (touch.item->kind) {
    case Kind::Strip:
        latched = get(Param::XHold) > .5f;
        engine.enqueue({rmx::EventType::RollStop});
        break;
    case Kind::Lever:
        set(Param::ReleaseAmount, 0);
        break;
    case Kind::Nudge:
        engine.enqueue({rmx::EventType::NudgeStop});
        break;
    case Kind::Power:
        power = 0;
        break;
    default:
        break;
    }
}

void Control::up(uint64_t finger) {
    const auto found =
        std::find_if(touches.begin(), touches.end(), [&](const Touch& t) { return t.finger == finger; });
    if (found == touches.end())
        return;
    const Touch touch = *found;
    touches.erase(found);
    release(touch);
}

void Control::liftAll() {
    while (!touches.empty())
        up(touches.back().finger);
}

void Control::show(Page page) {
    current = page;
    libraryUntil = 0;
    // A control that leaves the screen must not stay pressed.
    for (size_t i = touches.size(); i-- > 0;)
        if (!onPage(*touches[i].item, page))
            up(touches[i].finger);
}

void Control::browsed(double now) {
    if (current == Page::Library && libraryUntil == 0)
        return;
    if (current != Page::Library)
        show(Page::Library);
    libraryUntil = now + kBrowseSeconds;
}

void Control::loaded() {
    if (current == Page::Library)
        show(Page::Effects);
}

void Control::tick(double now) {
    if (libraryUntil > 0 && now >= libraryUntil)
        show(Page::Effects);
    for (const Touch& touch : touches)
        if (touch.item->kind == Kind::Power)
            power = std::min(1.f, static_cast<float>((now - touch.since) / kPowerSeconds));
}
} // namespace deck

#include "Control.h"
#include "check.h"
#include <cmath>
#include <vector>

using namespace deck;

namespace {
const Item& find(Kind kind, int value = 0, Param param = Param::Count) {
    for (const Item& item : items)
        if (item.kind == kind && item.value == value && (param == Param::Count || item.param == param))
            return item;
    std::puts("no such control");
    std::exit(1);
}
float midX(const Item& i) {
    return i.rect.x + i.rect.w / 2;
}
float midY(const Item& i) {
    return i.rect.y + i.rect.h / 2;
}

struct Rig {
    rmx::SampleBank bank = rmx::makeFactoryBank();
    rmx::Engine engine;
    Control control{engine};
    std::vector<float> l = std::vector<float>(256), r = l;
    double phase = 0;
    Rig() {
        engine.setBank(&bank);
        engine.prepare(48000, 256);
    }
    float get(Param p) const {
        return engine.params.get(p);
    }
    void press(uint64_t finger, const Item& i) {
        control.down(finger, midX(i), midY(i), 0);
    }
    void tap(const Item& i) {
        press(99, i);
        control.up(99);
    }
    // Returns the RMS of the output over `blocks`, for a 60 Hz tone in or silence.
    double run(int blocks, float tone = 0) {
        double sum = 0;
        for (int b = 0; b < blocks; ++b) {
            for (size_t i = 0; i < l.size(); ++i, phase += 2 * M_PI * 60 / 48000)
                l[i] = r[i] = tone * static_cast<float>(std::sin(phase));
            engine.process(l.data(), r.data(), l.data(), r.data(), 256);
            for (float v : l)
                sum += static_cast<double>(v * v);
        }
        return std::sqrt(sum / (blocks * 256));
    }
};

void layout() {
    for (const Page page : {Page::Effects, Page::Menu, Page::Library}) {
        for (size_t i = 0; i < items.size(); ++i) {
            const Rect a = items[i].rect;
            if (!onPage(items[i], page))
                continue;
            CHECK(a.w >= 75 && a.h >= 75);
            CHECK(a.x >= 0 && a.y >= 0 && a.x + a.w <= kPanelWidth && a.y + a.h <= kPanelHeight);
            CHECK((items[i].page == Page::Every) == (a.x >= kSideLeft));
            for (size_t j = i + 1; j < items.size(); ++j) {
                const Rect b = items[j].rect;
                CHECK(!onPage(items[j], page) || a.x + a.w <= b.x || b.x + b.w <= a.x || a.y + a.h <= b.y ||
                      b.y + b.h <= a.y);
            }
        }
    }
}

void effects() {
    Rig rig;
    const Item& hpf = find(Kind::Scene, 5);
    rig.tap(hpf);
    CHECK(rig.get(Param::SceneOn) == 1 && rig.get(Param::SceneType) == 5);
    rig.tap(find(Kind::Scene, 2));
    CHECK(rig.get(Param::SceneOn) == 1 && rig.get(Param::SceneType) == 2);
    rig.tap(find(Kind::Scene, 2));
    CHECK(rig.get(Param::SceneOn) == 0);

    // Touching a slider must not move it; dragging is relative.
    const Item& sub = find(Kind::Slider, 0, Param::SceneResonance);
    rig.engine.params.set(Param::SceneResonance, .5f);
    rig.control.down(1, sub.rect.x + 2, midY(sub), 0);
    CHECK(rig.get(Param::SceneResonance) == .5f);
    rig.control.move(1, sub.rect.x + 2 + 23.4f, midY(sub));
    CHECK(std::abs(rig.get(Param::SceneResonance) - .6f) < 1e-4f);
    // Overshooting must not leave dead travel on the way back.
    rig.control.move(1, sub.rect.x + 1000, midY(sub));
    CHECK(rig.get(Param::SceneResonance) == 1);
    rig.control.move(1, sub.rect.x + 1000 - 23.4f, midY(sub));
    CHECK(std::abs(rig.get(Param::SceneResonance) - .9f) < 1e-4f);
}

void bassKill() {
    Rig rig;
    const Item& kill = find(Kind::BassKill);
    rig.run(200, .5f);
    const double before = rig.run(200, .5f);
    rig.tap(kill);
    CHECK(rig.control.bassKilled());
    rig.run(200, .5f);
    const double killed = rig.run(200, .5f);
    std::printf("bass kill at 60 Hz: %.1f dB\n", 20 * std::log10(killed / before));
    CHECK(killed < before * .01);
    rig.tap(kill);
    CHECK(!rig.control.bassKilled());
    rig.run(200, .5f);
    CHECK(std::abs(rig.run(200, .5f) - before) < before * .01);

    // The engine brings the bass back after a release, and the button follows.
    rig.tap(kill);
    rig.press(1, find(Kind::Lever));
    rig.run(20, .5f);
    rig.control.up(1);
    rig.run(20, .5f);
    CHECK(!rig.control.bassKilled());
}

void drums() {
    Rig rig;
    rig.run(4);
    const Item& strip = find(Kind::Strip);
    const auto step = [&](int i) { return strip.rect.x + 70.f * static_cast<float>(i) + 35; };
    // The strip plays the marked drum even if no pad has been tapped yet.
    rig.control.down(1, step(3), midY(strip), 0);
    CHECK(rig.run(400) > .001);
    rig.control.up(1);
    rig.run(400);
    CHECK(rig.run(40) < 1e-4);

    rig.tap(find(Kind::Pad, 1));
    CHECK(rig.run(40) > .001);
    rig.run(400);
    CHECK(rig.run(40) < 1e-4);

    // Rolls run while the strip is touched and stop when it is let go.
    rig.control.down(1, step(3), midY(strip), 0);
    CHECK(rig.control.rolling() && rig.get(Param::XRoll) == 3);
    CHECK(rig.run(400) > .001);
    rig.control.move(1, step(6), midY(strip));
    CHECK(rig.get(Param::XRoll) == 6);
    rig.control.move(1, 5000, midY(strip));
    CHECK(rig.get(Param::XRoll) == 7);
    rig.control.up(1);
    CHECK(!rig.control.rolling());
    rig.run(400);
    CHECK(rig.run(400) < 1e-4);

    // Hold keeps it going until Hold is tapped off.
    const Item& hold = find(Kind::Toggle, 0, Param::XHold);
    rig.tap(hold);
    rig.control.down(1, step(3), midY(strip), 0);
    rig.control.up(1);
    CHECK(rig.control.rolling());
    rig.run(400);
    CHECK(rig.run(400) > .001);
    rig.tap(hold);
    CHECK(!rig.control.rolling());
    rig.run(400);
    CHECK(rig.run(400) < 1e-4);

    // Pulling Release stops a held roll, and the strip still works afterwards.
    rig.tap(hold);
    rig.control.down(1, step(3), midY(strip), 0);
    rig.control.up(1);
    rig.press(2, find(Kind::Lever));
    rig.run(20);
    rig.control.up(2);
    rig.run(400);
    CHECK(!rig.control.rolling() && rig.run(400) < 1e-4);
    rig.control.down(1, step(3), midY(strip), 0);
    CHECK(rig.run(400) > .001);
    rig.control.up(1);
}

void releaseLever() {
    Rig rig;
    const Item& lever = find(Kind::Lever);
    rig.tap(find(Kind::Scene, 5));
    rig.run(4);
    rig.control.down(1, midX(lever), lever.rect.y + 41, 0);
    CHECK(rig.get(Param::ReleaseAmount) == 0);
    rig.control.move(1, midX(lever), lever.rect.y + 41 + leverTravel / 2);
    CHECK(std::abs(rig.get(Param::ReleaseAmount) - .5f) < 1e-4f);
    rig.control.move(1, midX(lever), 5000);
    CHECK(rig.get(Param::ReleaseAmount) == 1);
    rig.run(10);
    rig.control.up(1);
    CHECK(rig.get(Param::ReleaseAmount) == 0);
    rig.run(10);
    CHECK(rig.get(Param::SceneOn) == 0);
}

void manyFingers() {
    Rig rig;
    const Item &depth = find(Kind::Slider, 0, Param::SceneDepth),
               &sub1 = find(Kind::Slider, 0, Param::SceneTime),
               &sub2 = find(Kind::Slider, 0, Param::SceneResonance), &strip = find(Kind::Strip),
               &lever = find(Kind::Lever);
    const float time = rig.get(Param::SceneTime);
    int finger = 1;
    for (const Item* item : {&depth, &sub1, &sub2, &strip, &lever})
        rig.press(static_cast<uint64_t>(finger++), *item);
    // Each finger keeps its own control, even after sliding over another one.
    rig.control.move(1, midX(depth) + 117, midY(strip));
    rig.control.move(2, midX(sub1) - 40, midY(sub1));
    rig.control.move(3, midX(sub2) + 23.4f, midY(sub2));
    rig.control.move(4, strip.rect.x + 1, midY(strip));
    rig.control.move(5, 10, 5000);
    CHECK(std::abs(rig.get(Param::SceneDepth) - .5f) < 1e-4f);
    CHECK(rig.get(Param::SceneTime) < time);
    CHECK(std::abs(rig.get(Param::SceneResonance) - .1f) < 1e-4f);
    CHECK(rig.get(Param::XRoll) == 0 && rig.control.rolling());
    CHECK(rig.get(Param::ReleaseAmount) == 1);
    // A second finger on a control that is already held does nothing.
    rig.control.down(6, lever.rect.x + 5, lever.rect.y + 5, 0);
    CHECK(rig.get(Param::ReleaseAmount) == 1);
    rig.control.up(6);
    CHECK(rig.get(Param::ReleaseAmount) == 1);
    // Losing the touches, for example when the window is hidden, counts as letting go.
    rig.control.liftAll();
    CHECK(rig.get(Param::ReleaseAmount) == 0 && !rig.control.rolling());
    for (const Item& item : items)
        CHECK(!rig.control.held(item));
}

void pages() {
    Rig rig;
    Control& c = rig.control;
    const Item &menu = find(Kind::Menu), &strip = find(Kind::Strip), &lever = find(Kind::Lever);
    // Leaving a page lets go of its controls, but Release stays held.
    rig.press(1, strip);
    rig.press(2, lever);
    rig.tap(menu);
    CHECK(c.page() == Page::Menu && !c.rolling() && c.held(lever));
    c.up(2);
    // Effects controls must not react underneath the menu.
    const float steps = rig.get(Param::XRoll);
    c.down(1, strip.rect.x + 1, strip.rect.y + 100, 0);
    CHECK(rig.get(Param::XRoll) == steps);
    c.up(1);
    rig.tap(menu);
    CHECK(c.page() == Page::Effects);

    // Turning BROWSE shows the library. Loading, or ten quiet seconds, closes it.
    c.browsed(100);
    CHECK(c.page() == Page::Library);
    c.tick(109);
    c.browsed(109);
    c.tick(118);
    CHECK(c.page() == Page::Library);
    c.tick(119.1);
    CHECK(c.page() == Page::Effects);
    c.browsed(200);
    c.loaded();
    CHECK(c.page() == Page::Effects);
    // Opened from the menu it stays until BACK or LOAD.
    rig.tap(menu);
    rig.tap(find(Kind::Library));
    c.browsed(300);
    c.tick(1000);
    CHECK(c.page() == Page::Library);
    rig.tap(menu);
    CHECK(c.page() == Page::Effects);
}

void menuPage() {
    Rig rig;
    rig.tap(find(Kind::Menu));
    rig.tap(find(Kind::ReleaseType, 2));
    CHECK(rig.get(Param::ReleaseType) == 2);
    rig.tap(find(Kind::Toggle, 0, Param::Quantize));
    CHECK(rig.get(Param::Quantize) == 0);
    // Four taps, half a second apart, set 120 BPM and turn Auto off.
    for (int i = 0; i < 4; ++i) {
        rig.tap(find(Kind::Tap));
        for (int f = 0; f < 24000; f += 240)
            rig.engine.process(rig.l.data(), rig.r.data(), rig.l.data(), rig.r.data(), 240);
    }
    CHECK(rig.get(Param::AutoTempo) == 0 && std::abs(rig.get(Param::Tempo) - 120) < .1f);

    const Item& power = find(Kind::Power);
    rig.control.down(1, midX(power), midY(power), 10);
    rig.control.tick(11);
    CHECK(rig.control.powerHeld() > .4f && rig.control.powerHeld() < 1);
    rig.control.up(1);
    CHECK(rig.control.powerHeld() == 0);
    rig.control.down(1, midX(power), midY(power), 20);
    rig.control.tick(22.1);
    CHECK(rig.control.powerHeld() == 1);
}
} // namespace

int main() {
    layout();
    effects();
    bassKill();
    drums();
    releaseLever();
    manyFingers();
    pages();
    menuPage();
    return finish("control");
}

#pragma once
#include "Layout.h"
#include "rmx/Engine.h"
#include <array>
#include <cstdint>
#include <vector>

namespace deck {
// Turns fingers into engine parameters and events. All calls come from the UI
// thread, which is the only thread allowed to feed the engine's event queue.
class Control {
  public:
    explicit Control(rmx::Engine& e) : engine(e) {}

    void down(uint64_t finger, float x, float y, double now);
    void move(uint64_t finger, float x, float y);
    void up(uint64_t finger);
    void liftAll();
    void tick(double now);
    // BROWSE was turned, or LOAD was pressed, on the controller.
    void browsed(double now);
    void loaded();

    Page page() const {
        return current;
    }
    int selectedPad() const {
        return pad;
    }
    bool bassKilled() const;
    bool rolling() const;
    bool held(const Item& item) const;
    // 0 to 1 while POWER is held. The caller shuts down at 1.
    float powerHeld() const {
        return power;
    }

  private:
    struct Touch {
        uint64_t finger;
        const Item* item;
        float x;
        double since;
    };
    void show(Page page);
    void release(const Touch& touch);
    void setStrip(const Item& item, float x);
    void setLever(const Item& item, float y);
    float get(Param p) const {
        return engine.params.get(p);
    }
    void set(Param p, float v) {
        engine.params.set(p, v);
    }

    rmx::Engine& engine;
    std::vector<Touch> touches;
    Page current{Page::Effects};
    int pad{};
    bool latched{};
    // When a library opened by BROWSE closes itself; 0 means it stays open.
    double libraryUntil{};
    float power{};
};
} // namespace deck

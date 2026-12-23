#include "AudioHost.h"
#include "BrowseInput.h"
#include "Window.h"
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <fstream>

namespace {
// pi/deck.sh turns the Pi off when it sees this.
constexpr int kPowerOff = 10;
// Mixxx starting up always costs a few cycles. They are counted, but are no reason to warn.
constexpr double kSettleSeconds = 30;
volatile std::sig_atomic_t stop = 0;

double now() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

// The Pi firmware sets the low 16 bits while power or heat is limiting it.
bool powerLimited() {
    std::ifstream file("/sys/devices/platform/soc/soc:firmware/get_throttled");
    unsigned flags = 0;
    return file >> std::hex >> flags && (flags & 0xffff);
}
} // namespace

int main(int argc, char** argv) {
    bool windowed = false;
    std::string controller = "FLX4";
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--windowed")) {
            windowed = true;
        } else if (!std::strcmp(argv[i], "--controller") && i + 1 < argc) {
            controller = argv[++i];
        } else {
            std::puts("usage: afx-deck [--windowed] [--controller NAME]\n"
                      "  --windowed    ordinary window, to try the panel on a desktop\n"
                      "  --controller  MIDI device to watch for BROWSE and LOAD, default FLX4");
            return 2;
        }
    }

    static const rmx::SampleBank bank = rmx::makeFactoryBank();
    static rmx::Engine engine;
    engine.setBank(&bank);
    deck::AudioHost audio(engine);
    deck::Control control(engine);
    deck::BrowseInput browse(controller);
    deck::Window window;
    if (!window.open(windowed))
        return 1;
    std::signal(SIGINT, [](int) { stop = 1; });
    std::signal(SIGTERM, [](int) { stop = 1; });

    std::string error;
    deck::View shown;
    bool limited = false;
    double nextOpen = 0, nextHealth = 0, clipUntil = 0, nextFrame = 0, settled = 0;
    uint32_t dropoutsSeen = 0;
    while (!stop) {
        if (!window.handleInput(control, 33, now))
            break;
        const double time = now();
        const auto seen = browse.poll(time);
        if (seen.browsed)
            control.browsed(time);
        if (seen.loaded)
            control.loaded();
        control.tick(time);
        if (control.powerHeld() >= 1)
            return kPowerOff;

        if (!audio.running() && time >= nextOpen) {
            error = audio.open();
            nextOpen = time + 2;
            settled = time + kSettleSeconds;
        }
        if (time >= nextHealth) {
            limited = powerLimited();
            nextHealth = time + 5;
        }
        if (engine.meters.protectionGain.load() < .99f)
            clipUntil = time + 1;
        if (time < nextFrame)
            continue;
        nextFrame = time + 1. / 30;

        deck::View view = deck::look(control, engine);
        const auto stats = audio.stats();
        view.error = !error.empty() ? error : limited ? "LOW POWER OR TOO HOT: the Pi is slowing down" : "";
        view.clipping = time < clipUntil;
        if (time < settled)
            dropoutsSeen = stats.dropouts;
        if (view.page == deck::Page::Menu) {
            dropoutsSeen = stats.dropouts;
            char text[80];
            std::snprintf(text, sizeof text, "Dropouts %u    Busiest %.0f%%    Buffer %u", stats.dropouts,
                          static_cast<double>(stats.worstLoad * 100), stats.frames);
            view.status = text;
        }
        view.attention = stats.dropouts > dropoutsSeen;
        if (window.exposed() || !(view == shown)) {
            window.draw(view);
            shown = view;
        }
    }
    control.liftAll();
    return 0;
}

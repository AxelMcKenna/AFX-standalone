// Runs the host inside a real JACK server and compares what comes out.
#include "AudioHost.h"
#include "check.h"
#include <array>
#include <chrono>
#include <cmath>
#include <cstring>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace {
constexpr size_t kLength = 96000;
constexpr int kExpectedDelay = 32;

struct Tester {
    jack_client_t* client{};
    std::array<jack_port_t*, 4> send{}, receive{};
    std::array<std::vector<float>, 4> sent, received;
    std::atomic<size_t> at{kLength};
};
int process(jack_nframes_t frames, void* arg) {
    auto& t = *static_cast<Tester*>(arg);
    const size_t at = t.at;
    for (size_t c = 0; c < 4; ++c) {
        auto* out = static_cast<float*>(jack_port_get_buffer(t.send[c], frames));
        const auto* in = static_cast<const float*>(jack_port_get_buffer(t.receive[c], frames));
        for (size_t f = 0; f < frames; ++f) {
            const bool active = at + f < kLength;
            out[f] = active ? t.sent[c][at + f] : 0;
            if (active)
                t.received[c][at + f] = in[f];
        }
    }
    t.at = std::min(kLength, at + frames);
    return 0;
}

// The test client's own loop through the server adds whole periods, never a fraction of one.
void compare(Tester& t, int period) {
    for (auto& channel : t.received)
        std::fill(channel.begin(), channel.end(), 0.f);
    t.at = 0;
    for (int i = 0; i < 100 && t.at < kLength; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    CHECK(t.at == kLength);
    for (size_t c = 0; c < 4; ++c) {
        float best = 1e9f;
        int delay = -1;
        for (int lag = 0; lag <= 3 * period; ++lag) {
            float worst = 0;
            for (size_t i = 8000; i < kLength - 8000 && worst < best; ++i)
                worst = std::max(worst, std::abs(t.received[c][i + static_cast<size_t>(lag)] - t.sent[c][i]));
            if (worst < best) {
                best = worst;
                delay = lag;
            }
        }
        std::printf("channel %zu, %d frames: delay %d + %d periods, largest difference %g\n", c + 1, period,
                    delay % period, delay / period, static_cast<double>(best));
        CHECK(best <= 1e-6f);
        CHECK(delay % period == kExpectedDelay);
    }
}
} // namespace

int main(int argc, char** argv) {
    static rmx::SampleBank bank = rmx::makeFactoryBank();
    static rmx::Engine engine;
    engine.setBank(&bank);
    deck::AudioHost host(engine);
    const std::string problem = host.open();
    if (argc > 1 && !std::strcmp(argv[1], "wrong-rate")) {
        std::printf("%s\n", problem.c_str());
        CHECK(problem.find("44100") != std::string::npos && !host.running());
        return finish("audio at 44100");
    }
    CHECK(problem.empty() && host.running());
    if (failures) {
        std::puts(problem.c_str());
        return 1;
    }

    static Tester t;
    std::mt19937 random(7);
    std::uniform_real_distribution<float> level(-.5f, .5f);
    for (size_t c = 0; c < 4; ++c) {
        t.received[c].resize(kLength);
        for (size_t i = 0; i < kLength; ++i)
            t.sent[c].push_back(level(random));
    }
    t.client = jack_client_open("tester", JackNoStartServer, nullptr);
    for (size_t c = 0; c < 4; ++c) {
        const auto n = std::to_string(c + 1);
        t.send[c] =
            jack_port_register(t.client, ("send_" + n).c_str(), JACK_DEFAULT_AUDIO_TYPE, JackPortIsOutput, 0);
        t.receive[c] = jack_port_register(t.client, ("receive_" + n).c_str(), JACK_DEFAULT_AUDIO_TYPE,
                                          JackPortIsInput, 0);
    }
    jack_set_process_callback(t.client, process, &t);
    jack_activate(t.client);
    for (size_t c = 0; c < 4; ++c) {
        const auto n = std::to_string(c + 1);
        CHECK(jack_connect(t.client, ("tester:send_" + n).c_str(), ("afx-1000:in_" + n).c_str()) == 0);
        CHECK(jack_connect(t.client, ("afx-1000:out_" + n).c_str(), ("tester:receive_" + n).c_str()) == 0);
    }
    compare(t, 256);
    // The buffer size can change while playing.
    CHECK(jack_set_buffer_size(t.client, 512) == 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    CHECK(host.stats().frames == 512);
    compare(t, 512);

    jack_client_close(t.client);
    host.close();
    CHECK(host.open().empty());
    return finish("audio");
}

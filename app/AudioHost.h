#pragma once
#include "CueDelay.h"
#include "rmx/Engine.h"
#include <array>
#include <atomic>
#include <jack/jack.h>
#include <string>

namespace deck {
// JACK client "afx-1000": 1-2 through the engine, 3-4 delayed to match.
// It makes no connections; afx-router does, so it can also bypass this process.
class AudioHost {
  public:
    explicit AudioHost(rmx::Engine& e) : engine(e) {}
    ~AudioHost() {
        close();
    }
    AudioHost(const AudioHost&) = delete;
    AudioHost& operator=(const AudioHost&) = delete;

    // Returns what went wrong, or nothing.
    std::string open();
    void close();
    bool running() const {
        return client && !serverGone.load();
    }

    struct Stats {
        uint32_t frames, callbacks, dropouts;
        float worstLoad;
    };
    Stats stats() const;
    void clearStats() {
        clearRequested = true;
    }

  private:
    static constexpr size_t kPorts = 4;
    void process(uint32_t frames) noexcept;

    rmx::Engine& engine;
    jack_client_t* client{};
    std::array<jack_port_t*, kPorts> in{}, out{};
    std::array<CueDelay, 2> cue;
    jack_nframes_t expectedTime{};
    bool started{};
    std::atomic<uint32_t> xruns{}, missedCycles{}, lateCallbacks{}, callbacks{}, worstPermille{},
        blockFrames{};
    std::atomic<bool> clearRequested{}, serverGone{};
};
} // namespace deck

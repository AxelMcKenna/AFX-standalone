#pragma once
#include <array>
#include <cstddef>

namespace deck {
// Holds the headphone cue back by the engine's latency, so both arrive together.
class CueDelay {
  public:
    static constexpr size_t capacity = 64;
    bool prepare(size_t frames) {
        if (frames > capacity)
            return false;
        length = frames;
        index = 0;
        history = {};
        return true;
    }
    void process(const float* in, float* out, size_t frames) noexcept {
        for (size_t i = 0; i < frames; ++i) {
            const float value = in[i];
            out[i] = length ? history[index] : value;
            if (length) {
                history[index] = value;
                index = (index + 1) % length;
            }
        }
    }

  private:
    std::array<float, capacity> history{};
    size_t length{}, index{};
};
} // namespace deck

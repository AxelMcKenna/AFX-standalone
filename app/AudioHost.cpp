#include "AudioHost.h"
#include <algorithm>
#include <chrono>
#if defined(__x86_64__)
#include <immintrin.h>
#endif

namespace deck {
namespace {
// The engine's calibrated effects only exist at this rate.
constexpr uint32_t kRate = 48000, kMaxFrames = 4096;

void enableFlushToZero(void*) {
#if defined(__aarch64__)
    uint64_t fpcr = 0;
    __asm__ __volatile__("mrs %0, fpcr" : "=r"(fpcr));
    __asm__ __volatile__("msr fpcr, %0" : : "r"(fpcr | (uint64_t{1} << 24)));
#elif defined(__x86_64__)
    _mm_setcsr(_mm_getcsr() | 0x8040);
#endif
}
} // namespace

std::string AudioHost::open() {
    close();
    client = jack_client_open("afx-1000", static_cast<jack_options_t>(JackNoStartServer | JackUseExactName),
                              nullptr);
    if (!client)
        return "NO SOUND: the audio server is not running";
    const auto fail = [&](std::string why) {
        close();
        return why;
    };
    if (jack_get_sample_rate(client) != kRate)
        return fail("NO SOUND: audio runs at " + std::to_string(jack_get_sample_rate(client)) +
                    " Hz, it must be 48000");
    engine.prepare(kRate, kMaxFrames);
    for (CueDelay& delay : cue)
        if (!delay.prepare(engine.latencySamples()))
            return fail("NO SOUND: unexpected engine delay");
    for (size_t i = 0; i < kPorts; ++i) {
        const auto number = std::to_string(i + 1);
        in[i] =
            jack_port_register(client, ("in_" + number).c_str(), JACK_DEFAULT_AUDIO_TYPE, JackPortIsInput, 0);
        out[i] = jack_port_register(client, ("out_" + number).c_str(), JACK_DEFAULT_AUDIO_TYPE,
                                    JackPortIsOutput, 0);
        if (!in[i] || !out[i])
            return fail("NO SOUND: could not create the audio ports");
    }
    serverGone = started = false;
    xruns = missedCycles = lateCallbacks = callbacks = worstPermille = 0;
    jack_set_thread_init_callback(client, enableFlushToZero, nullptr);
    jack_set_process_callback(
        client,
        [](jack_nframes_t frames, void* self) {
            static_cast<AudioHost*>(self)->process(frames);
            return 0;
        },
        this);
    jack_set_xrun_callback(
        client,
        [](void* self) {
            ++static_cast<AudioHost*>(self)->xruns;
            return 0;
        },
        this);
    jack_on_shutdown(client, [](void* self) { static_cast<AudioHost*>(self)->serverGone = true; }, this);
    if (jack_activate(client) != 0)
        return fail("NO SOUND: could not start the audio client");
    return {};
}

void AudioHost::close() {
    if (client)
        jack_client_close(client);
    client = nullptr;
}

AudioHost::Stats AudioHost::stats() const {
    return {blockFrames, callbacks, xruns + missedCycles + lateCallbacks,
            static_cast<float>(worstPermille) / 1000};
}

void AudioHost::process(uint32_t frames) noexcept {
    const auto start = std::chrono::steady_clock::now();
    // PipeWire's JACK layer does not reliably raise the xrun callback when this
    // client is late, but the frame clock still jumps over lost cycles.
    const auto cycleTime = jack_last_frame_time(client);
    const bool missed = started && cycleTime != expectedTime;
    started = true;
    expectedTime = cycleTime + frames;

    std::array<const float*, kPorts> source{};
    std::array<float*, kPorts> sink{};
    for (size_t i = 0; i < kPorts; ++i) {
        source[i] = static_cast<const float*>(jack_port_get_buffer(in[i], frames));
        sink[i] = static_cast<float*>(jack_port_get_buffer(out[i], frames));
    }
    for (uint32_t at = 0; at < frames; at += kMaxFrames)
        engine.process(source[0] + at, source[1] + at, sink[0] + at, sink[1] + at,
                       std::min(kMaxFrames, frames - at));
    for (size_t i = 0; i < cue.size(); ++i)
        cue[i].process(source[i + 2], sink[i + 2], frames);

    if (clearRequested.exchange(false))
        xruns = missedCycles = lateCallbacks = worstPermille = 0;
    blockFrames = frames;
    ++callbacks;
    if (missed)
        ++missedCycles;
    const std::chrono::duration<double> spent = std::chrono::steady_clock::now() - start;
    const auto permille = static_cast<uint32_t>(spent.count() * kRate / frames * 1000);
    worstPermille = std::max(worstPermille.load(), permille);
    if (permille >= 1000)
        ++lateCallbacks;
}
} // namespace deck

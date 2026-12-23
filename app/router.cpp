// Keeps Mixxx -> afx-1000 -> controller connected, and connects Mixxx straight
// to the controller whenever afx-1000 is gone, so a crash does not end the music.
#include "Routes.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <jack/jack.h>
#include <mutex>

namespace {
std::mutex mutex;
std::condition_variable changed;
bool dirty = true;
std::atomic<bool> serverGone{};
volatile std::sig_atomic_t stop = 0;

void wake() {
    {
        const std::lock_guard lock(mutex);
        dirty = true;
    }
    changed.notify_one();
}

deck::Ports ports(jack_client_t* client, const char* pattern, unsigned long flags) {
    deck::Ports names;
    const char** found = jack_get_ports(client, pattern, JACK_DEFAULT_AUDIO_TYPE, flags);
    for (size_t i = 0; found && found[i]; ++i)
        names.emplace_back(found[i]);
    jack_free(found);
    return names;
}

deck::Graph look(jack_client_t* client, const char* player, const char* device) {
    deck::Graph graph{ports(client, player, JackPortIsOutput),
                      ports(client, "^afx-1000:", JackPortIsInput),
                      ports(client, "^afx-1000:", JackPortIsOutput),
                      ports(client, device, JackPortIsInput),
                      {}};
    for (const auto* sources : {&graph.mixxx, &graph.deckOut})
        for (const auto& source : *sources) {
            const auto* port = jack_port_by_name(client, source.c_str());
            const char** targets = port ? jack_port_get_all_connections(client, port) : nullptr;
            for (size_t i = 0; targets && targets[i]; ++i)
                graph.links.emplace_back(source, targets[i]);
            jack_free(targets);
        }
    return graph;
}
} // namespace

int main(int argc, char** argv) {
    const char* device = "FLX4";
    const char* player = "^[Mm]ixxx.*:out_";
    for (int i = 1; i < argc; i += 2) {
        if (i + 1 < argc && !std::strcmp(argv[i], "--output"))
            device = argv[i + 1];
        else if (i + 1 < argc && !std::strcmp(argv[i], "--player"))
            player = argv[i + 1];
        else {
            std::puts("usage: afx-router [--output REGEX] [--player REGEX]");
            return 2;
        }
    }
    jack_client_t* client = jack_client_open("afx-router", JackNoStartServer, nullptr);
    if (!client) {
        std::puts("afx-router: the audio server is not running");
        return 1;
    }
    jack_set_port_registration_callback(client, [](jack_port_id_t, int, void*) { wake(); }, nullptr);
    jack_set_port_connect_callback(
        client, [](jack_port_id_t, jack_port_id_t, int, void*) { wake(); }, nullptr);
    jack_on_shutdown(
        client,
        [](void*) {
            serverGone = true;
            wake();
        },
        nullptr);
    std::signal(SIGINT, [](int) { stop = 1; });
    std::signal(SIGTERM, [](int) { stop = 1; });
    if (jack_activate(client) != 0)
        return 1;

    while (!stop && !serverGone) {
        {
            // The timeout is a safety net for a notification that never comes.
            std::unique_lock lock(mutex);
            changed.wait_for(lock, std::chrono::milliseconds(500), [] { return dirty; });
            dirty = false;
        }
        if (serverGone)
            break;
        const auto changes = deck::plan(look(client, player, device));
        // A repeat of a change that the server has not reported yet fails harmlessly.
        for (const auto& [from, to] : changes.remove)
            if (jack_disconnect(client, from.c_str(), to.c_str()) == 0)
                std::printf("unlink %s -> %s\n", from.c_str(), to.c_str());
        for (const auto& [from, to] : changes.add)
            if (jack_connect(client, from.c_str(), to.c_str()) == 0)
                std::printf("link %s -> %s\n", from.c_str(), to.c_str());
        std::fflush(stdout);
    }
    jack_client_close(client);
    return serverGone ? 1 : 0;
}

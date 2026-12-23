#include "Routes.h"
#include "check.h"
#include <algorithm>

using namespace deck;

namespace {
const Ports mixxx{"Mixxx:out_0", "Mixxx:out_1", "Mixxx:out_2", "Mixxx:out_3"};
const Ports deckIn{"afx-1000:in_1", "afx-1000:in_2", "afx-1000:in_3", "afx-1000:in_4"};
const Ports deckOut{"afx-1000:out_1", "afx-1000:out_2", "afx-1000:out_3", "afx-1000:out_4"};
const Ports device{"FLX4:playback_AUX0", "FLX4:playback_AUX1", "FLX4:playback_AUX2", "FLX4:playback_AUX3"};

// Apply in the router's order, checking after every step that no device channel is fed twice.
void apply(Graph& graph) {
    const auto changes = plan(graph);
    const auto single = [&] {
        for (const auto& port : graph.device)
            CHECK(std::count_if(graph.links.begin(), graph.links.end(),
                                [&](const Link& l) { return l.second == port; }) <= 1);
    };
    for (const auto& link : changes.remove) {
        std::erase(graph.links, link);
        single();
    }
    for (const auto& link : changes.add) {
        graph.links.push_back(link);
        single();
    }
    const auto again = plan(graph);
    CHECK(again.remove.empty() && again.add.empty());
}
bool linked(const Graph& graph, const Ports& from, const Ports& to, size_t count = 4) {
    for (size_t i = 0; i < count; ++i)
        if (std::find(graph.links.begin(), graph.links.end(), Link{from[i], to[i]}) == graph.links.end())
            return false;
    return true;
}
} // namespace

int main() {
    Graph graph{mixxx, deckIn, deckOut, device, {}};
    apply(graph);
    CHECK(graph.links.size() == 8 && linked(graph, mixxx, deckIn) && linked(graph, deckOut, device));

    // The deck crashes: its ports and links vanish and Mixxx goes straight out.
    graph.deckIn.clear();
    graph.deckOut.clear();
    graph.links.clear();
    apply(graph);
    CHECK(graph.links.size() == 4 && linked(graph, mixxx, device));

    // It comes back, one port at a time. The bypass stays until all are there.
    graph.deckIn = {deckIn[0], deckIn[1]};
    apply(graph);
    CHECK(linked(graph, mixxx, device));
    graph.deckIn = deckIn;
    graph.deckOut = deckOut;
    apply(graph);
    CHECK(graph.links.size() == 8 && linked(graph, mixxx, deckIn) && linked(graph, deckOut, device));

    // The controller is unplugged and plugged back in.
    graph.device.clear();
    std::erase_if(graph.links, [](const Link& l) { return l.second.starts_with("FLX4"); });
    apply(graph);
    CHECK(graph.links.size() == 4);
    graph.device = device;
    apply(graph);
    CHECK(graph.links.size() == 8);

    // Links to anything else, such as a recorder, are not ours to remove.
    graph.links.emplace_back(deckOut[0], "recorder:in");
    apply(graph);
    CHECK(graph.links.size() == 9);

    // A plain stereo output gets the master only.
    Graph stereo{mixxx, deckIn, deckOut, {device[0], device[1]}, {}};
    apply(stereo);
    CHECK(stereo.links.size() == 6 && linked(stereo, deckOut, device, 2));
    return finish("routes");
}

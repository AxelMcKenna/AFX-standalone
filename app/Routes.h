#pragma once
#include <string>
#include <utility>
#include <vector>

namespace deck {
using Ports = std::vector<std::string>;
using Link = std::pair<std::string, std::string>;

struct Graph {
    Ports mixxx, deckIn, deckOut, device;
    // Every link that starts at Mixxx or the deck.
    std::vector<Link> links;
};
// Apply `remove` first: Mixxx and the engine must never both feed the device.
struct Changes {
    std::vector<Link> remove, add;
};
Changes plan(const Graph& graph);
} // namespace deck

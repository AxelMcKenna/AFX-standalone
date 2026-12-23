#include "Routes.h"
#include <algorithm>

namespace deck {
namespace {
bool has(const auto& list, const auto& value) {
    return std::find(list.begin(), list.end(), value) != list.end();
}
} // namespace

Changes plan(const Graph& graph) {
    std::vector<Link> wanted;
    const auto join = [&](const Ports& from, const Ports& to) {
        for (size_t i = 0; i < std::min({from.size(), to.size(), size_t{4}}); ++i)
            wanted.emplace_back(from[i], to[i]);
    };
    if (graph.deckIn.size() == 4 && graph.deckOut.size() == 4) {
        join(graph.mixxx, graph.deckIn);
        join(graph.deckOut, graph.device);
    } else {
        join(graph.mixxx, graph.device);
    }

    Changes changes;
    for (const Link& link : graph.links) {
        const bool ours = has(graph.mixxx, link.first) || has(graph.deckOut, link.first);
        const bool known = has(graph.deckIn, link.second) || has(graph.device, link.second);
        if (ours && known && !has(wanted, link))
            changes.remove.push_back(link);
    }
    for (const Link& link : wanted)
        if (!has(graph.links, link))
            changes.add.push_back(link);
    return changes;
}
} // namespace deck

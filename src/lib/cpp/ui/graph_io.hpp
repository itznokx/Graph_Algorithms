#pragma once

#include "core/graph.hpp"
#include "ui/hit_test.hpp"

#include <string>
#include <vector>

namespace gv {

struct GraphDoc {
    Graph graph;
    std::vector<Vec2> positions; // indexado por NodeId
    bool any_missing_pos = false;
};

std::string serialize_graph(const Graph& g, const std::vector<Vec2>& positions);
bool deserialize_graph(const std::string& text, GraphDoc& out, std::string& err);

GraphDoc make_legacy_preset();

} // namespace gv

#pragma once

#include "core/graph.hpp"
#include "core/ids.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace gv {

enum class NodeVis : std::uint8_t {
    Unvisited,
    Frontier,
    Current,
    Finished,
    Result
};

enum class EdgeVis : std::uint8_t {
    Normal,
    Examined,
    Candidate,
    Tree,
    Back,
    Forward,
    Cross,
    Rejected,
    Result
};

struct FrontierItem {
    NodeId node = kNoNode;
    double priority = 0.0;

    bool operator==(const FrontierItem& o) const {
        return node == o.node && priority == o.priority;
    }
};

struct VisualState {
    std::vector<NodeVis> node;
    std::vector<EdgeVis> edge;
    std::vector<std::array<double, 5>> label;
    std::vector<EdgeId> candidate_edge;
    std::vector<FrontierItem> frontier;
    NodeId current = kNoNode;
    std::string note;
    int pseudo_line = -1;

    void reset(const Graph& g);
};

} // namespace gv

#pragma once

#include "core/graph.hpp"
#include "core/ids.hpp"
#include "raylib.h"

#include <vector>

namespace gv {

class Layout {
public:
    void set(NodeId id, Vector2 pos);
    Vector2 get(NodeId id) const;
    bool has(NodeId id) const;
    void erase(NodeId id);
    void clear();

    void ensure(const Graph& g, Vector2 center = {480.0f, 340.0f}, float radius = 200.0f);
    void circle(const Graph& g, Vector2 center, float radius);

private:
    std::vector<Vector2> pos_;
    std::vector<bool> present_;
};

} // namespace gv

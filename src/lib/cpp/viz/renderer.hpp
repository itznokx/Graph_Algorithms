#pragma once

#include "core/graph.hpp"
#include "viz/layout.hpp"
#include "viz/visual_state.hpp"

#include <vector>

namespace gv {

class Renderer {
public:
    void draw(const Graph& g, const Layout& layout, const VisualState* vis = nullptr, float dt = 0.0f) const;

private:
    struct ColorAnim {
        Color prev{0, 0, 0, 255};
        Color target{0, 0, 0, 255};
        float t = 1.0f;
        bool init = false;
    };

    Color animate_color(std::vector<ColorAnim>& anims, std::size_t idx, Color target, float dt) const;

    mutable std::vector<ColorAnim> node_anims_;
    mutable std::vector<ColorAnim> edge_anims_;
};

} // namespace gv

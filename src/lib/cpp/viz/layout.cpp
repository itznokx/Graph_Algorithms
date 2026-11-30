#include "viz/layout.hpp"

#include <cmath>

namespace gv {

namespace {
constexpr float kPi = 3.14159265358979323846f;
} // namespace

void Layout::set(NodeId id, Vector2 pos) {
    if (id < 0) {
        return;
    }
    std::size_t idx = static_cast<std::size_t>(id);
    if (idx >= pos_.size()) {
        pos_.resize(idx + 1, Vector2{0.0f, 0.0f});
        present_.resize(idx + 1, false);
    }
    pos_[idx] = pos;
    present_[idx] = true;
}

Vector2 Layout::get(NodeId id) const {
    if (!has(id)) {
        return Vector2{0.0f, 0.0f};
    }
    return pos_[static_cast<std::size_t>(id)];
}

bool Layout::has(NodeId id) const {
    if (id < 0) {
        return false;
    }
    std::size_t idx = static_cast<std::size_t>(id);
    return idx < present_.size() && present_[idx];
}

void Layout::erase(NodeId id) {
    if (!has(id)) {
        return;
    }
    present_[static_cast<std::size_t>(id)] = false;
}

void Layout::clear() {
    pos_.clear();
    present_.clear();
}

void Layout::ensure(const Graph& g, Vector2 center, float radius) {
    auto alive = g.nodes();
    std::vector<NodeId> missing;
    for (NodeId id : alive) {
        if (!has(id)) {
            missing.push_back(id);
        }
    }
    if (missing.empty()) {
        return;
    }
    if (missing.size() == 1 && alive.size() == 1) {
        set(missing[0], center);
        return;
    }
    const std::size_t n = missing.size();
    for (std::size_t i = 0; i < n; ++i) {
        float angle = -kPi * 0.5f + (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(n);
        set(missing[i], Vector2{
            center.x + radius * std::cos(angle),
            center.y + radius * std::sin(angle)
        });
    }
}

void Layout::circle(const Graph& g, Vector2 center, float radius) {
    auto alive = g.nodes();
    if (alive.empty()) {
        return;
    }
    if (alive.size() == 1) {
        set(alive[0], center);
        return;
    }
    const std::size_t n = alive.size();
    for (std::size_t i = 0; i < n; ++i) {
        float angle = -kPi * 0.5f + (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(n);
        set(alive[i], Vector2{
            center.x + radius * std::cos(angle),
            center.y + radius * std::sin(angle)
        });
    }
}

} // namespace gv

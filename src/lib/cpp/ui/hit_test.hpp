#pragma once

#include "core/graph.hpp"
#include "core/ids.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace gv {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

inline float dist_sq(Vec2 a, Vec2 b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return dx * dx + dy * dy;
}

inline float point_segment_dist_sq(Vec2 p, Vec2 a, Vec2 b) {
    float abx = b.x - a.x;
    float aby = b.y - a.y;
    float len_sq = abx * abx + aby * aby;
    if (len_sq < 1e-6f) {
        return dist_sq(p, a);
    }
    float t = ((p.x - a.x) * abx + (p.y - a.y) * aby) / len_sq;
    t = std::clamp(t, 0.0f, 1.0f);
    Vec2 proj{a.x + t * abx, a.y + t * aby};
    return dist_sq(p, proj);
}

inline NodeId hit_test_node(const Graph& g, const std::vector<Vec2>& positions, Vec2 mouse, float radius) {
    auto alive = g.nodes();
    const float r_sq = radius * radius;
    for (auto it = alive.rbegin(); it != alive.rend(); ++it) {
        NodeId id = *it;
        if (id >= 0 && static_cast<std::size_t>(id) < positions.size()) {
            if (dist_sq(mouse, positions[static_cast<std::size_t>(id)]) <= r_sq) {
                return id;
            }
        }
    }
    return kNoNode;
}

inline EdgeId hit_test_edge(const Graph& g, const std::vector<Vec2>& positions, Vec2 mouse, float tolerance) {
    const float tol_sq = tolerance * tolerance;
    auto alive_edges = g.edges();
    for (auto it = alive_edges.rbegin(); it != alive_edges.rend(); ++it) {
        EdgeId eid = *it;
        const Edge& e = g.edge(eid);
        if (e.u < 0 || e.v < 0 ||
            static_cast<std::size_t>(e.u) >= positions.size() ||
            static_cast<std::size_t>(e.v) >= positions.size()) {
            continue;
        }
        Vec2 pu = positions[static_cast<std::size_t>(e.u)];
        Vec2 pv = positions[static_cast<std::size_t>(e.v)];
        bool has_reverse = g.directed() && (g.find_edge(e.v, e.u) != kNoEdge);
        if (has_reverse) {
            float dx = pv.x - pu.x;
            float dy = pv.y - pu.y;
            float len = std::sqrt(dx * dx + dy * dy);
            if (len < 1e-3f) continue;
            Vec2 perp{-dy / len, dx / len};
            Vec2 ctrl{(pu.x + pv.x) * 0.5f + perp.x * 36.0f, (pu.y + pv.y) * 0.5f + perp.y * 36.0f};
            Vec2 prev = pu;
            for (int s = 1; s <= 12; ++s) {
                float t = static_cast<float>(s) / 12.0f;
                float u = 1.0f - t;
                Vec2 cur{
                    u * u * pu.x + 2.0f * u * t * ctrl.x + t * t * pv.x,
                    u * u * pu.y + 2.0f * u * t * ctrl.y + t * t * pv.y
                };
                if (point_segment_dist_sq(mouse, prev, cur) <= tol_sq) {
                    return eid;
                }
                prev = cur;
            }
        } else {
            if (point_segment_dist_sq(mouse, pu, pv) <= tol_sq) {
                return eid;
            }
        }
    }
    return kNoEdge;
}

} // namespace gv

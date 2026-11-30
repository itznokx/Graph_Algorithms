#include "viz/renderer.hpp"
#include "algo/trace.hpp"
#include "viz/theme.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace gv {

namespace {

constexpr float kColorTransitionSec = 0.2f;

Vector2 vec_sub(Vector2 a, Vector2 b) {
    return Vector2{a.x - b.x, a.y - b.y};
}

Vector2 vec_add(Vector2 a, Vector2 b) {
    return Vector2{a.x + b.x, a.y + b.y};
}

Vector2 vec_scale(Vector2 v, float s) {
    return Vector2{v.x * s, v.y * s};
}

float vec_len(Vector2 v) {
    return std::sqrt(v.x * v.x + v.y * v.y);
}

Vector2 vec_norm(Vector2 v) {
    float len = vec_len(v);
    if (len < 1e-5f) {
        return Vector2{1.0f, 0.0f};
    }
    return Vector2{v.x / len, v.y / len};
}

Vector2 quad_bezier(Vector2 p0, Vector2 p1, Vector2 p2, float t) {
    float u = 1.0f - t;
    return Vector2{
        u * u * p0.x + 2.0f * u * t * p1.x + t * t * p2.x,
        u * u * p0.y + 2.0f * u * t * p1.y + t * t * p2.y
    };
}

bool color_eq(Color a, Color b) {
    return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}

Color lerp_color(Color a, Color b, float t) {
    auto lerp_u8 = [t](unsigned char c1, unsigned char c2) -> unsigned char {
        float v = static_cast<float>(c1) + (static_cast<float>(c2) - static_cast<float>(c1)) * t;
        return static_cast<unsigned char>(std::clamp(v, 0.0f, 255.0f));
    };
    return Color{lerp_u8(a.r, b.r), lerp_u8(a.g, b.g), lerp_u8(a.b, b.b), lerp_u8(a.a, b.a)};
}

Color node_role_color(NodeVis v) {
    switch (v) {
    case NodeVis::Unvisited: return Theme::kNodeUnvisited;
    case NodeVis::Frontier:  return Theme::kNodeFrontier;
    case NodeVis::Current:   return Theme::kNodeCurrent;
    case NodeVis::Finished:  return Theme::kNodeFinished;
    case NodeVis::Result:    return Theme::kNodeResult;
    }
    return Theme::kNodeUnvisited;
}

Color edge_role_color(EdgeVis v) {
    switch (v) {
    case EdgeVis::Normal:    return Theme::kEdgeNormal;
    case EdgeVis::Examined:  return Theme::kEdgeExamined;
    case EdgeVis::Candidate: return Theme::kEdgeCandidate;
    case EdgeVis::Tree:      return Theme::kEdgeTree;
    case EdgeVis::Rejected:  return Theme::kEdgeRejected;
    case EdgeVis::Back:      return Theme::kEdgeBack;
    case EdgeVis::Forward:   return Theme::kEdgeForward;
    case EdgeVis::Cross:     return Theme::kEdgeCross;
    case EdgeVis::Result:    return Theme::kEdgeResult;
    }
    return Theme::kEdgeNormal;
}

float edge_role_thickness(EdgeVis v) {
    switch (v) {
    case EdgeVis::Normal:    return 2.0f;
    case EdgeVis::Examined:  return 4.0f;
    case EdgeVis::Candidate: return 3.0f;
    case EdgeVis::Tree:      return 4.0f;
    case EdgeVis::Rejected:  return 1.5f;
    case EdgeVis::Back:      return 3.0f;
    case EdgeVis::Forward:   return 3.0f;
    case EdgeVis::Cross:     return 3.0f;
    case EdgeVis::Result:    return 6.0f;
    }
    return 2.0f;
}

bool edge_is_dashed(EdgeVis v) {
    return v == EdgeVis::Candidate || v == EdgeVis::Rejected || v == EdgeVis::Back;
}

void draw_dashed_line(Vector2 a, Vector2 b, float thickness, Color color) {
    Vector2 delta = vec_sub(b, a);
    float total = vec_len(delta);
    if (total < 1e-3f) {
        return;
    }
    Vector2 dir = vec_scale(delta, 1.0f / total);
    const float dash = 8.0f;
    const float gap = 6.0f;
    float pos = 0.0f;
    while (pos < total) {
        float end_pos = std::min(pos + dash, total);
        Vector2 p1 = vec_add(a, vec_scale(dir, pos));
        Vector2 p2 = vec_add(a, vec_scale(dir, end_pos));
        DrawLineEx(p1, p2, thickness, color);
        pos += dash + gap;
    }
}

void draw_arrowhead(Vector2 tip, Vector2 dir, float length, float half_width, Color color) {
    Vector2 d = vec_norm(dir);
    Vector2 perp{-d.y, d.x};
    Vector2 base = vec_sub(tip, vec_scale(d, length));
    Vector2 left = vec_sub(base, vec_scale(perp, half_width));
    Vector2 right = vec_add(base, vec_scale(perp, half_width));
    DrawTriangle(tip, left, right, color);
}

std::string format_num(double val) {
    if (std::isinf(val)) {
        return "inf";
    }
    char buf[32];
    if (std::fabs(val - std::round(val)) < 1e-4) {
        std::snprintf(buf, sizeof(buf), "%.0f", val);
    } else {
        std::snprintf(buf, sizeof(buf), "%.1f", val);
    }
    return std::string(buf);
}

void draw_weight_label(Vector2 mid, Vector2 perp, Weight w) {
    std::string txt = format_num(static_cast<double>(w));
    const int font_size = 14;
    int tw = MeasureText(txt.c_str(), font_size);
    Vector2 pos = vec_add(mid, vec_scale(perp, 14.0f));
    Rectangle bg{
        pos.x - static_cast<float>(tw) * 0.5f - 3.0f,
        pos.y - static_cast<float>(font_size) * 0.5f - 1.0f,
        static_cast<float>(tw) + 6.0f,
        static_cast<float>(font_size) + 2.0f
    };
    DrawRectangleRec(bg, Theme::kWeightBg);
    DrawText(
        txt.c_str(),
        static_cast<int>(pos.x - static_cast<float>(tw) * 0.5f),
        static_cast<int>(pos.y - static_cast<float>(font_size) * 0.5f),
        font_size,
        Theme::kWeightText
    );
}

void draw_node_algo_labels(Vector2 p, const std::array<double, 5>& lbls) {
    const int font_size = 13;

    // TopoIndex acima do no
    double topo_val = lbls[static_cast<std::size_t>(LabelSlot::TopoIndex)];
    if (!std::isnan(topo_val)) {
        std::string txt = "#" + format_num(topo_val);
        int tw = MeasureText(txt.c_str(), font_size);
        DrawText(
            txt.c_str(),
            static_cast<int>(p.x - static_cast<float>(tw) * 0.5f),
            static_cast<int>(p.y - kNodeRadius - 17.0f),
            font_size,
            Color{27, 122, 75, 255}
        );
    }

    // Dist / Key ou Disc/Fin abaixo do no
    std::string below;
    double dist_val = lbls[static_cast<std::size_t>(LabelSlot::Dist)];
    double key_val = lbls[static_cast<std::size_t>(LabelSlot::Key)];
    double disc_val = lbls[static_cast<std::size_t>(LabelSlot::Disc)];
    double fin_val = lbls[static_cast<std::size_t>(LabelSlot::Fin)];

    if (!std::isnan(dist_val)) {
        below = "d=" + format_num(dist_val);
    } else if (!std::isnan(key_val)) {
        below = "k=" + format_num(key_val);
    } else if (!std::isnan(disc_val)) {
        below = format_num(disc_val) + "/" + (std::isnan(fin_val) ? "-" : format_num(fin_val));
    }

    if (!below.empty()) {
        int tw = MeasureText(below.c_str(), font_size);
        DrawText(
            below.c_str(),
            static_cast<int>(p.x - static_cast<float>(tw) * 0.5f),
            static_cast<int>(p.y + kNodeRadius + 5.0f),
            font_size,
            Color{45, 52, 60, 255}
        );
    }
}

} // namespace

Color Renderer::animate_color(std::vector<ColorAnim>& anims, std::size_t idx, Color target, float dt) const {
    if (idx >= anims.size()) {
        anims.resize(idx + 1);
    }
    ColorAnim& a = anims[idx];
    if (!a.init || dt <= 0.0f) {
        a.prev = target;
        a.target = target;
        a.t = 1.0f;
        a.init = true;
        return target;
    }
    if (!color_eq(a.target, target)) {
        a.prev = lerp_color(a.prev, a.target, a.t);
        a.target = target;
        a.t = 0.0f;
    }
    if (a.t < 1.0f) {
        a.t = std::min(1.0f, a.t + dt / kColorTransitionSec);
    }
    return lerp_color(a.prev, a.target, a.t);
}

void Renderer::draw(const Graph& g, const Layout& layout, const VisualState* vis, float dt) const {
    // 1. Arestas
    for (EdgeId eid : g.edges()) {
        const Edge& e = g.edge(eid);
        if (!layout.has(e.u) || !layout.has(e.v)) {
            continue;
        }
        Vector2 pu = layout.get(e.u);
        Vector2 pv = layout.get(e.v);
        Vector2 delta = vec_sub(pv, pu);
        float dist = vec_len(delta);
        if (dist < 1e-3f) {
            continue;
        }
        Vector2 dir = vec_scale(delta, 1.0f / dist);
        Vector2 perp{-dir.y, dir.x};

        EdgeVis ev = EdgeVis::Normal;
        if (vis && static_cast<std::size_t>(eid) < vis->edge.size()) {
            ev = vis->edge[eid];
        }
        Color edge_color = animate_color(edge_anims_, static_cast<std::size_t>(eid), edge_role_color(ev), dt);
        float thickness = edge_role_thickness(ev);
        bool dashed = edge_is_dashed(ev);

        bool has_reverse = g.directed() && (g.find_edge(e.v, e.u) != kNoEdge);
        if (has_reverse) {
            Vector2 mid = vec_scale(vec_add(pu, pv), 0.5f);
            Vector2 ctrl = vec_add(mid, vec_scale(perp, 36.0f));

            const int segments = 16;
            Vector2 prev = pu;
            for (int i = 1; i <= segments; ++i) {
                float t = static_cast<float>(i) / static_cast<float>(segments);
                Vector2 cur = quad_bezier(pu, ctrl, pv, t);
                if (!dashed || (i % 2 == 1)) {
                    DrawLineEx(prev, cur, thickness, edge_color);
                }
                prev = cur;
            }

            Vector2 tangent = vec_norm(vec_sub(pv, ctrl));
            Vector2 tip = vec_sub(pv, vec_scale(tangent, kNodeRadius));
            draw_arrowhead(tip, tangent, 12.0f, 5.5f, edge_color);

            if (g.weighted()) {
                Vector2 curve_mid = quad_bezier(pu, ctrl, pv, 0.5f);
                draw_weight_label(curve_mid, perp, e.weight);
            }
        } else {
            Vector2 start = vec_add(pu, vec_scale(dir, kNodeRadius));
            Vector2 end = vec_sub(pv, vec_scale(dir, kNodeRadius));
            if (dashed) {
                draw_dashed_line(start, end, thickness, edge_color);
            } else {
                DrawLineEx(start, end, thickness, edge_color);
            }

            if (g.directed()) {
                draw_arrowhead(end, dir, 12.0f, 5.5f, edge_color);
            }
            if (g.weighted()) {
                Vector2 mid = vec_scale(vec_add(pu, pv), 0.5f);
                draw_weight_label(mid, perp, e.weight);
            }
        }
    }

    // 2. Nos e 3. Rotulos de algoritmo
    for (NodeId id : g.nodes()) {
        if (!layout.has(id)) {
            continue;
        }
        Vector2 p = layout.get(id);
        NodeVis nv = NodeVis::Unvisited;
        if (vis && static_cast<std::size_t>(id) < vis->node.size()) {
            nv = vis->node[id];
        }
        Color fill = animate_color(node_anims_, static_cast<std::size_t>(id), node_role_color(nv), dt);
        bool thick_border = (nv == NodeVis::Current || nv == NodeVis::Result);
        float border_r = thick_border ? kNodeRadius + 3.0f : kNodeRadius + 1.5f;

        DrawCircleV(p, border_r, Theme::kNodeBorder);
        DrawCircleV(p, kNodeRadius, fill);

        const std::string& lbl = g.label(id);
        const int font_size = 16;
        int tw = MeasureText(lbl.c_str(), font_size);
        DrawText(
            lbl.c_str(),
            static_cast<int>(p.x - static_cast<float>(tw) * 0.5f),
            static_cast<int>(p.y - static_cast<float>(font_size) * 0.5f),
            font_size,
            Theme::kNodeText
        );

        if (vis && static_cast<std::size_t>(id) < vis->label.size()) {
            draw_node_algo_labels(p, vis->label[id]);
        }
    }
}

} // namespace gv

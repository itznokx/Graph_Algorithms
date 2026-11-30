#include "ui/editor.hpp"
#include "ui/hit_test.hpp"
#include "viz/theme.hpp"

#include <cmath>
#include <vector>

namespace gv {

namespace {

std::vector<Vec2> build_pos_vec(const Graph& g, const Layout& layout) {
    std::vector<Vec2> pos(g.node_capacity(), Vec2{0.0f, 0.0f});
    for (NodeId id : g.nodes()) {
        Vector2 p = layout.get(id);
        pos[static_cast<std::size_t>(id)] = Vec2{p.x, p.y};
    }
    return pos;
}

} // namespace

void Editor::set_tool(EditorTool t) {
    if (t != EditorTool::PickStart && t != EditorTool::PickTarget) {
        prev_tool = t;
    }
    tool = t;
    edge_origin = kNoNode;
    dragging_node = kNoNode;
}

void Editor::begin_pick_start() {
    if (tool != EditorTool::PickStart && tool != EditorTool::PickTarget) {
        prev_tool = tool;
    }
    tool = EditorTool::PickStart;
}

void Editor::begin_pick_target() {
    if (tool != EditorTool::PickStart && tool != EditorTool::PickTarget) {
        prev_tool = tool;
    }
    tool = EditorTool::PickTarget;
}

void Editor::cancel_action() {
    edge_origin = kNoNode;
    dragging_node = kNoNode;
    if (tool == EditorTool::PickStart || tool == EditorTool::PickTarget) {
        tool = prev_tool;
    }
}

void Editor::validate_refs(const Graph& g) {
    if (selected_node != kNoNode && !g.has_node(selected_node)) selected_node = kNoNode;
    if (selected_edge != kNoEdge && !g.has_edge(selected_edge)) selected_edge = kNoEdge;
    if (edge_origin != kNoNode && !g.has_node(edge_origin)) edge_origin = kNoNode;
    if (dragging_node != kNoNode && !g.has_node(dragging_node)) dragging_node = kNoNode;
    if (start_node != kNoNode && !g.has_node(start_node)) start_node = kNoNode;
    if (target_node != kNoNode && !g.has_node(target_node)) target_node = kNoNode;
}

void Editor::delete_selection(Graph& g, Layout& layout) {
    if (selected_node != kNoNode && g.has_node(selected_node)) {
        NodeId nid = selected_node;
        g.remove_node(nid);
        layout.erase(nid);
        selected_node = kNoNode;
        validate_refs(g);
    } else if (selected_edge != kNoEdge && g.has_edge(selected_edge)) {
        g.remove_edge(selected_edge);
        selected_edge = kNoEdge;
    }
}

void Editor::handle_canvas_input(Graph& g, Layout& layout, Vector2 mouse, Rectangle canvas_rect, std::string& status_msg) {
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        dragging_node = kNoNode;
    }

    if (dragging_node != kNoNode && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        Vector2 clamped{
            std::fmax(canvas_rect.x + kNodeRadius, std::fmin(mouse.x, canvas_rect.x + canvas_rect.width - kNodeRadius)),
            std::fmax(canvas_rect.y + kNodeRadius, std::fmin(mouse.y, canvas_rect.y + canvas_rect.height - kNodeRadius))
        };
        layout.set(dragging_node, clamped);
        return;
    }

    if (!CheckCollisionPointRec(mouse, canvas_rect)) {
        return;
    }

    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        return;
    }

    auto pos_vec = build_pos_vec(g, layout);
    Vec2 m{mouse.x, mouse.y};
    NodeId hit_node = hit_test_node(g, pos_vec, m, kNodeRadius);
    EdgeId hit_edge = (hit_node == kNoNode) ? hit_test_edge(g, pos_vec, m, kEdgeHitTolerance) : kNoEdge;

    switch (tool) {
    case EditorTool::SelectMove:
        selected_node = hit_node;
        selected_edge = (hit_node == kNoNode) ? hit_edge : kNoEdge;
        if (hit_node != kNoNode) {
            dragging_node = hit_node;
        }
        break;

    case EditorTool::AddNode:
        if (hit_node == kNoNode) {
            NodeId nid = g.add_node();
            layout.set(nid, mouse);
            selected_node = nid;
            selected_edge = kNoEdge;
            if (start_node == kNoNode) {
                start_node = nid;
            }
            status_msg = "No adicionado: " + g.label(nid);
        } else {
            selected_node = hit_node;
            selected_edge = kNoEdge;
        }
        break;

    case EditorTool::AddEdge:
        if (hit_node != kNoNode) {
            if (edge_origin == kNoNode) {
                edge_origin = hit_node;
                status_msg = "Origem da aresta: " + g.label(hit_node) + " (clique no destino)";
            } else {
                if (edge_origin == hit_node) {
                    status_msg = "Lacos nao sao permitidos";
                } else {
                    EdgeId eid = g.add_edge(edge_origin, hit_node, 1.0f);
                    if (eid == kNoEdge) {
                        status_msg = "Aresta duplicada ou invalida";
                    } else {
                        selected_edge = eid;
                        selected_node = kNoNode;
                        status_msg = "Aresta criada: " + g.label(edge_origin) + " -> " + g.label(hit_node);
                    }
                }
                edge_origin = kNoNode;
            }
        } else {
            edge_origin = kNoNode;
        }
        break;

    case EditorTool::Delete:
        if (hit_node != kNoNode) {
            std::string lbl = g.label(hit_node);
            g.remove_node(hit_node);
            layout.erase(hit_node);
            validate_refs(g);
            status_msg = "No removido: " + lbl;
        } else if (hit_edge != kNoEdge) {
            g.remove_edge(hit_edge);
            if (selected_edge == hit_edge) selected_edge = kNoEdge;
            status_msg = "Aresta removida";
        }
        break;

    case EditorTool::PickStart:
        if (hit_node != kNoNode) {
            start_node = hit_node;
            status_msg = "Origem definida: " + g.label(hit_node);
            tool = prev_tool;
        }
        break;

    case EditorTool::PickTarget:
        if (hit_node != kNoNode) {
            target_node = hit_node;
            status_msg = "Destino definido: " + g.label(hit_node);
            tool = prev_tool;
        }
        break;
    }
}

void Editor::draw_overlay(const Graph& g, const Layout& layout, Vector2 mouse) const {
    if (selected_node != kNoNode && g.has_node(selected_node) && layout.has(selected_node)) {
        Vector2 p = layout.get(selected_node);
        DrawCircleLines(static_cast<int>(p.x), static_cast<int>(p.y), kNodeRadius + 5.0f, Color{37, 99, 235, 255});
    }
    if (start_node != kNoNode && g.has_node(start_node) && layout.has(start_node)) {
        Vector2 p = layout.get(start_node);
        DrawCircleLines(static_cast<int>(p.x), static_cast<int>(p.y), kNodeRadius + 8.0f, Color{47, 166, 106, 255});
    }
    if (target_node != kNoNode && g.has_node(target_node) && layout.has(target_node)) {
        Vector2 p = layout.get(target_node);
        DrawCircleLines(static_cast<int>(p.x), static_cast<int>(p.y), kNodeRadius + 8.0f, Color{217, 72, 72, 255});
    }
    if (selected_edge != kNoEdge && g.has_edge(selected_edge)) {
        const Edge& e = g.edge(selected_edge);
        if (layout.has(e.u) && layout.has(e.v)) {
            Vector2 pu = layout.get(e.u);
            Vector2 pv = layout.get(e.v);
            DrawLineEx(pu, pv, 6.0f, Color{37, 99, 235, 90});
        }
    }
    if (tool == EditorTool::AddEdge && edge_origin != kNoNode && g.has_node(edge_origin) && layout.has(edge_origin)) {
        Vector2 po = layout.get(edge_origin);
        DrawLineEx(po, mouse, 2.0f, Color{37, 99, 235, 180});
    }
}

} // namespace gv

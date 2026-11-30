#pragma once

#include "core/graph.hpp"
#include "core/ids.hpp"
#include "viz/layout.hpp"
#include "raylib.h"

#include <string>

namespace gv {

enum class AppMode {
    Edit,
    Run
};

enum class EditorTool {
    SelectMove,
    AddNode,
    AddEdge,
    Delete,
    PickStart,
    PickTarget
};

class Editor {
public:
    EditorTool tool = EditorTool::SelectMove;
    EditorTool prev_tool = EditorTool::SelectMove;
    NodeId selected_node = kNoNode;
    EdgeId selected_edge = kNoEdge;
    NodeId edge_origin = kNoNode;
    NodeId dragging_node = kNoNode;
    NodeId start_node = kNoNode;
    NodeId target_node = kNoNode;

    void set_tool(EditorTool t);
    void begin_pick_start();
    void begin_pick_target();
    void cancel_action();
    void delete_selection(Graph& g, Layout& layout);
    void validate_refs(const Graph& g);

    void handle_canvas_input(Graph& g, Layout& layout, Vector2 mouse, Rectangle canvas_rect, std::string& status_msg);
    void draw_overlay(const Graph& g, const Layout& layout, Vector2 mouse) const;
};

} // namespace gv

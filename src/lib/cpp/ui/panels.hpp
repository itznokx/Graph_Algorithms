#pragma once

#include "core/graph.hpp"
#include "ui/editor.hpp"
#include "viz/layout.hpp"
#include "viz/player.hpp"
#include "raylib.h"

#include <string>

namespace gv {

class Panels {
public:
    static constexpr int kTopBarHeight = 40;
    static constexpr int kRightPanelWidth = 280;
    static constexpr int kBottomBarHeight = 64;

    int selected_algo = 0;
    bool dropdown_open = false;
    float speed = 1.0f;

    char weight_buf[32] = "1";
    bool weight_edit_mode = false;
    EdgeId last_weight_edge = kNoEdge;

    char file_path_buf[128] = "graph.txt";
    bool file_edit_mode = false;

    char time_limit_buf[32] = "";
    bool time_edit_mode = false;

    Rectangle canvas_rect() const;
    bool blocks_canvas() const;

    void draw(AppMode& mode, Graph& g, Layout& layout, Editor& editor, Player& player, std::string& status_msg);
};

} // namespace gv

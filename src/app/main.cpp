#include "core/graph.hpp"
#include "ui/editor.hpp"
#include "ui/graph_io.hpp"
#include "ui/panels.hpp"
#include "viz/layout.hpp"
#include "viz/player.hpp"
#include "viz/renderer.hpp"
#include "viz/theme.hpp"
#include "raylib.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>

int main(int argc, char** argv) {
    int max_frames = -1;
    const char* load_path = nullptr;
    bool start_empty = false;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
            max_frames = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--load") == 0 && i + 1 < argc) {
            load_path = argv[++i];
        } else if (std::strcmp(argv[i], "--empty") == 0) {
            start_empty = true;
        }
    }

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "Graph Visualizer");
    SetTargetFPS(60);

    gv::Graph graph(true, true);
    gv::Layout layout;
    gv::Editor editor;
    gv::Panels panels;
    gv::Player player;
    gv::Renderer renderer;
    gv::AppMode mode = gv::AppMode::Edit;
    std::string status_msg = "Modo Edicao: use as ferramentas para montar ou editar o grafo";

    const Rectangle init_canvas = panels.canvas_rect();
    auto apply_doc = [&](gv::GraphDoc& doc) {
        graph = std::move(doc.graph);
        layout.clear();
        for (gv::NodeId id : graph.nodes()) {
            if (static_cast<std::size_t>(id) < doc.positions.size() && !doc.any_missing_pos) {
                gv::Vec2 p = doc.positions[static_cast<std::size_t>(id)];
                layout.set(id, Vector2{p.x, p.y});
            }
        }
        if (doc.any_missing_pos) {
            Vector2 center{init_canvas.x + init_canvas.width * 0.5f, init_canvas.y + init_canvas.height * 0.5f};
            float r = std::max(60.0f, std::min(init_canvas.width, init_canvas.height) * 0.35f);
            layout.ensure(graph, center, r);
        }
        if (!graph.nodes().empty()) {
            editor.start_node = graph.nodes().front();
        }
    };

    if (load_path != nullptr) {
        char* raw = LoadFileText(load_path);
        if (!raw) {
            status_msg = std::string("Erro ao abrir arquivo: ") + load_path;
        } else {
            gv::GraphDoc doc;
            std::string err;
            std::string content(raw);
            UnloadFileText(raw);
            if (gv::deserialize_graph(content, doc, err)) {
                apply_doc(doc);
                status_msg = std::string("Carregado: ") + load_path;
            } else {
                status_msg = "Erro ao carregar: " + err;
            }
        }
    } else if (!start_empty) {
        gv::GraphDoc doc = gv::make_legacy_preset();
        apply_doc(doc);
    }

    int frame = 0;
    while (!WindowShouldClose()) {
        if (max_frames >= 0 && frame >= max_frames) {
            break;
        }

        const float dt = GetFrameTime();
        const Vector2 mouse = GetMousePosition();
        const Rectangle crect = panels.canvas_rect();

        // ENTRADA
        if (IsKeyPressed(KEY_ESCAPE)) {
            editor.cancel_action();
            panels.dropdown_open = false;
            panels.weight_edit_mode = false;
            panels.file_edit_mode = false;
            panels.time_edit_mode = false;
        }

        if (mode == gv::AppMode::Edit) {
            if (!panels.blocks_canvas()) {
                if (IsKeyPressed(KEY_ONE))   editor.set_tool(gv::EditorTool::SelectMove);
                if (IsKeyPressed(KEY_TWO))   editor.set_tool(gv::EditorTool::AddNode);
                if (IsKeyPressed(KEY_THREE)) editor.set_tool(gv::EditorTool::AddEdge);
                if (IsKeyPressed(KEY_FOUR))  editor.set_tool(gv::EditorTool::Delete);
                if (IsKeyPressed(KEY_DELETE) || IsKeyPressed(KEY_BACKSPACE)) {
                    editor.delete_selection(graph, layout);
                }
                editor.handle_canvas_input(graph, layout, mouse, crect, status_msg);
            }
        } else {
            if (player.loaded()) {
                if (IsKeyPressed(KEY_SPACE)) player.toggle();
                if (IsKeyPressed(KEY_RIGHT)) { player.pause(); player.step_forward(); }
                if (IsKeyPressed(KEY_LEFT))  { player.pause(); player.step_back(); }
                if (IsKeyPressed(KEY_R)) {
                    player.clear();
                    mode = gv::AppMode::Edit;
                    status_msg = "Modo Edicao";
                }
            }
        }

        // GRAPH UPDATE
        if (mode == gv::AppMode::Run) {
            player.update(dt);
            if (!player.loaded() || graph.revision() != player.trace().graph_revision) {
                player.clear();
                mode = gv::AppMode::Edit;
            }
        }

        // DESENHO
        BeginDrawing();
        ClearBackground(gv::Theme::kCanvasBg);

        const gv::VisualState* vis_ptr = (mode == gv::AppMode::Run && player.loaded()) ? &player.state() : nullptr;
        renderer.draw(graph, layout, vis_ptr, dt);
        if (mode == gv::AppMode::Edit) {
            editor.draw_overlay(graph, layout, mouse);
        }

        panels.draw(mode, graph, layout, editor, player, status_msg);

        EndDrawing();
        ++frame;
    }

    CloseWindow();
    return 0;
}

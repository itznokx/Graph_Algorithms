#include "ui/panels.hpp"
#include "algo/registry.hpp"
#include "ui/graph_io.hpp"
#include "raygui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace gv {

namespace {

Graph rebuild_graph(const Graph& src, Layout& layout, Editor& editor, bool new_directed, bool new_weighted) {
    Graph dst(new_directed, new_weighted);
    auto alive = src.nodes();
    std::vector<NodeId> map_id(src.node_capacity(), kNoNode);
    Layout new_layout;

    for (NodeId old_id : alive) {
        NodeId nid = dst.add_node(src.label(old_id));
        map_id[static_cast<std::size_t>(old_id)] = nid;
        if (layout.has(old_id)) {
            new_layout.set(nid, layout.get(old_id));
        }
    }

    for (EdgeId eid : src.edges()) {
        const Edge& e = src.edge(eid);
        NodeId u = map_id[static_cast<std::size_t>(e.u)];
        NodeId v = map_id[static_cast<std::size_t>(e.v)];
        dst.add_edge(u, v, new_weighted ? e.weight : 1.0f);
    }

    auto remap = [&](NodeId old) -> NodeId {
        if (old == kNoNode || old < 0 || static_cast<std::size_t>(old) >= map_id.size()) return kNoNode;
        return map_id[static_cast<std::size_t>(old)];
    };

    editor.start_node = remap(editor.start_node);
    editor.target_node = remap(editor.target_node);
    editor.selected_node = remap(editor.selected_node);
    editor.selected_edge = kNoEdge;
    editor.edge_origin = kNoNode;
    layout = std::move(new_layout);
    return dst;
}

const char* frontier_title(FrontierKind kind) {
    switch (kind) {
    case FrontierKind::Queue:         return "Fila (Queue)";
    case FrontierKind::Stack:         return "Pilha (Stack)";
    case FrontierKind::PriorityQueue: return "Fila de Prioridade";
    case FrontierKind::MinHeap:       return "Heap de Minimo";
    case FrontierKind::None:          return "Fronteira";
    }
    return "Fronteira";
}

std::vector<Vec2> layout_to_vec2(const Graph& g, const Layout& layout) {
    std::vector<Vec2> pos(g.node_capacity(), Vec2{0.0f, 0.0f});
    for (NodeId id : g.nodes()) {
        Vector2 p = layout.get(id);
        pos[static_cast<std::size_t>(id)] = Vec2{p.x, p.y};
    }
    return pos;
}

void doc_to_layout(const GraphDoc& doc, Layout& layout, Rectangle canvas) {
    layout.clear();
    for (NodeId id : doc.graph.nodes()) {
        if (static_cast<std::size_t>(id) < doc.positions.size() && !doc.any_missing_pos) {
            Vec2 p = doc.positions[static_cast<std::size_t>(id)];
            layout.set(id, Vector2{p.x, p.y});
        }
    }
    if (doc.any_missing_pos) {
        Vector2 center{canvas.x + canvas.width * 0.5f, canvas.y + canvas.height * 0.5f};
        float r = std::max(60.0f, std::min(canvas.width, canvas.height) * 0.35f);
        layout.ensure(doc.graph, center, r);
    }
}

} // namespace

Rectangle Panels::canvas_rect() const {
    float w = static_cast<float>(GetScreenWidth());
    float h = static_cast<float>(GetScreenHeight());
    return Rectangle{
        0.0f,
        static_cast<float>(kTopBarHeight),
        std::max(100.0f, w - static_cast<float>(kRightPanelWidth)),
        std::max(100.0f, h - static_cast<float>(kTopBarHeight + kBottomBarHeight))
    };
}

bool Panels::blocks_canvas() const {
    return dropdown_open || weight_edit_mode || file_edit_mode || time_edit_mode;
}

void Panels::draw(AppMode& mode, Graph& g, Layout& layout, Editor& editor, Player& player, std::string& status_msg) {
    const int w = GetScreenWidth();
    const int h = GetScreenHeight();
    const int px = w - kRightPanelWidth;
    const Rectangle crect = canvas_rect();

    // Fundos das barras
    DrawRectangle(0, 0, w, kTopBarHeight, Color{232, 236, 242, 255});
    DrawLine(0, kTopBarHeight, w, kTopBarHeight, Color{200, 206, 214, 255});

    DrawRectangle(px, kTopBarHeight, kRightPanelWidth, h - kTopBarHeight - kBottomBarHeight, Color{240, 243, 248, 255});
    DrawLine(px, kTopBarHeight, px, h - kBottomBarHeight, Color{200, 206, 214, 255});

    DrawRectangle(0, h - kBottomBarHeight, w, kBottomBarHeight, Color{232, 236, 242, 255});
    DrawLine(0, h - kBottomBarHeight, w, h - kBottomBarHeight, Color{200, 206, 214, 255});

    const bool is_edit = (mode == AppMode::Edit);
    if (dropdown_open) GuiLock();

    // === Barra Superior ===
    if (!is_edit) GuiDisable();
    auto tool_btn = [&](float x, float bw, const char* lbl, EditorTool t) {
        if (editor.tool == t) {
            DrawRectangle(static_cast<int>(x) - 2, 4, static_cast<int>(bw) + 4, 32, Color{37, 99, 235, 60});
        }
        if (GuiButton(Rectangle{x, 6, bw, 28}, lbl)) {
            editor.set_tool(t);
        }
    };
    tool_btn(10, 82, "1:Mover", EditorTool::SelectMove);
    tool_btn(98, 72, "2:+No", EditorTool::AddNode);
    tool_btn(176, 90, "3:+Aresta", EditorTool::AddEdge);
    tool_btn(272, 78, "4:Apagar", EditorTool::Delete);

    if (GuiButton(Rectangle{364, 6, 86, 28}, "Circulo")) {
        Vector2 c{crect.x + crect.width * 0.5f, crect.y + crect.height * 0.5f};
        float r = std::max(60.0f, std::min(crect.width, crect.height) * 0.35f);
        layout.circle(g, c, r);
    }

    if (GuiTextBox(Rectangle{462, 6, 130, 28}, file_path_buf, sizeof(file_path_buf), file_edit_mode)) {
        file_edit_mode = !file_edit_mode;
    }
    if (GuiButton(Rectangle{598, 6, 68, 28}, "Salvar")) {
        std::string txt = serialize_graph(g, layout_to_vec2(g, layout));
        if (SaveFileText(file_path_buf, const_cast<char*>(txt.c_str()))) {
            status_msg = std::string("Grafo salvo em ") + file_path_buf;
        } else {
            status_msg = std::string("Falha ao salvar ") + file_path_buf;
        }
    }
    if (GuiButton(Rectangle{672, 6, 76, 28}, "Carregar")) {
        char* raw = LoadFileText(file_path_buf);
        if (!raw) {
            status_msg = std::string("Nao foi possivel abrir ") + file_path_buf;
        } else {
            GraphDoc doc;
            std::string err;
            std::string content(raw);
            UnloadFileText(raw);
            if (deserialize_graph(content, doc, err)) {
                g = std::move(doc.graph);
                doc_to_layout(doc, layout, crect);
                editor.validate_refs(g);
                if (editor.start_node == kNoNode && !g.nodes().empty()) {
                    editor.start_node = g.nodes().front();
                }
                status_msg = std::string("Carregado: ") + file_path_buf;
            } else {
                status_msg = "Erro no arquivo: " + err;
            }
        }
    }
    if (GuiButton(Rectangle{754, 6, 68, 28}, "Preset")) {
        GraphDoc doc = make_legacy_preset();
        g = std::move(doc.graph);
        doc_to_layout(doc, layout, crect);
        editor.validate_refs(g);
        editor.start_node = g.nodes().empty() ? kNoNode : g.nodes().front();
        editor.target_node = kNoNode;
        status_msg = "Preset legado carregado";
    }
    if (!is_edit) GuiEnable();

    // === Painel Direito ===
    float y = static_cast<float>(kTopBarHeight) + 10.0f;
    if (!is_edit) GuiDisable();

    bool dir_val = g.directed();
    bool wgt_val = g.weighted();
    GuiCheckBox(Rectangle{static_cast<float>(px + 12), y, 18, 18}, "Direcionado", &dir_val);
    GuiCheckBox(Rectangle{static_cast<float>(px + 140), y, 18, 18}, "Ponderado", &wgt_val);
    if (dir_val != g.directed() || wgt_val != g.weighted()) {
        g = rebuild_graph(g, layout, editor, dir_val, wgt_val);
        status_msg = "Tipo do grafo atualizado";
    }
    y += 28.0f;

    // Edicao de peso da aresta selecionada
    if (g.weighted() && editor.selected_edge != kNoEdge && g.has_edge(editor.selected_edge)) {
        if (last_weight_edge != editor.selected_edge) {
            std::snprintf(weight_buf, sizeof(weight_buf), "%.2g", g.edge(editor.selected_edge).weight);
            last_weight_edge = editor.selected_edge;
        }
        DrawText("Peso aresta:", px + 12, static_cast<int>(y + 5), 14, Color{45, 52, 60, 255});
        if (GuiTextBox(Rectangle{static_cast<float>(px + 104), y, 86, 24}, weight_buf, sizeof(weight_buf), weight_edit_mode)) {
            weight_edit_mode = !weight_edit_mode;
            if (!weight_edit_mode) {
                char* endp = nullptr;
                float new_w = std::strtof(weight_buf, &endp);
                if (endp != weight_buf && *endp == '\0' && std::isfinite(new_w)) {
                    g.set_weight(editor.selected_edge, new_w);
                    status_msg = "Peso atualizado";
                } else {
                    status_msg = "Peso invalido";
                    std::snprintf(weight_buf, sizeof(weight_buf), "%.2g", g.edge(editor.selected_edge).weight);
                }
            }
        }
        if (GuiButton(Rectangle{static_cast<float>(px + 196), y, 72, 24}, "Aplicar")) {
            char* endp = nullptr;
            float new_w = std::strtof(weight_buf, &endp);
            if (endp != weight_buf && *endp == '\0' && std::isfinite(new_w)) {
                g.set_weight(editor.selected_edge, new_w);
                weight_edit_mode = false;
                status_msg = "Peso atualizado";
            } else {
                status_msg = "Peso invalido";
            }
        }
        y += 32.0f;
    } else {
        last_weight_edge = kNoEdge;
        weight_edit_mode = false;
    }

    if (!is_edit) GuiEnable();

    // Espaco reservado para o dropdown (desenhado por ultimo)
    const float dropdown_y = y;
    y += 38.0f;

    const auto& registry = algorithm_registry();
    if (selected_algo < 0 || static_cast<std::size_t>(selected_algo) >= registry.size()) {
        selected_algo = 0;
    }
    const AlgoInfo& info = registry[static_cast<std::size_t>(selected_algo)];

    // Origem / Destino
    auto cycle_node = [&](NodeId cur, bool allow_none) -> NodeId {
        auto alive = g.nodes();
        if (alive.empty()) return kNoNode;
        if (cur == kNoNode || !g.has_node(cur)) return alive.front();
        auto it = std::find(alive.begin(), alive.end(), cur);
        if (it == alive.end()) return alive.front();
        ++it;
        if (it == alive.end()) return allow_none ? kNoNode : alive.front();
        return *it;
    };

    if (!is_edit) GuiDisable();

    if (!info.needs_start) GuiDisable();
    bool picking_start = (editor.tool == EditorTool::PickStart);
    std::string start_lbl = picking_start
        ? "Clique no..."
        : ("Origem: " + ((editor.start_node != kNoNode && g.has_node(editor.start_node)) ? g.label(editor.start_node) : "-"));
    if (picking_start) {
        DrawRectangle(px + 10, static_cast<int>(y) - 2, 102, 30, Color{37, 99, 235, 60});
    }
    if (GuiButton(Rectangle{static_cast<float>(px + 12), y, 98, 26}, start_lbl.c_str())) {
        if (picking_start) {
            editor.cancel_action();
            status_msg = "Selecao de origem cancelada";
        } else {
            editor.begin_pick_start();
            status_msg = "Clique em um no no canvas para definir a origem";
        }
    }
    if (GuiButton(Rectangle{static_cast<float>(px + 112), y, 24, 26}, ">")) {
        editor.start_node = cycle_node(editor.start_node, false);
        if (editor.start_node != kNoNode) {
            status_msg = "Origem alterada para: " + g.label(editor.start_node);
        }
    }
    if (!info.needs_start && is_edit) GuiEnable();

    if (!info.accepts_target) GuiDisable();
    bool picking_target = (editor.tool == EditorTool::PickTarget);
    std::string target_lbl = picking_target
        ? "Clique no..."
        : ("Destino: " + ((editor.target_node != kNoNode && g.has_node(editor.target_node)) ? g.label(editor.target_node) : "-"));
    if (picking_target) {
        DrawRectangle(px + 142, static_cast<int>(y) - 2, 102, 30, Color{217, 72, 72, 60});
    }
    if (GuiButton(Rectangle{static_cast<float>(px + 144), y, 98, 26}, target_lbl.c_str())) {
        if (picking_target) {
            editor.cancel_action();
            status_msg = "Selecao de destino cancelada";
        } else {
            editor.begin_pick_target();
            status_msg = "Clique em um no no canvas para definir o destino";
        }
    }
    if (GuiButton(Rectangle{static_cast<float>(px + 244), y, 24, 26}, ">")) {
        editor.target_node = cycle_node(editor.target_node, true);
        status_msg = (editor.target_node != kNoNode)
            ? ("Destino alterado para: " + g.label(editor.target_node))
            : "Destino limpo";
    }
    if (!info.accepts_target && is_edit) GuiEnable();

    if (!is_edit) GuiEnable();
    y += 34.0f;

    // Tempo maximo (T) exclusivo para o algoritmo Labirinto (rat-lab)
    const bool is_rat_lab = (std::string(info.id) == "rat-lab");
    if (is_rat_lab) {
        if (!is_edit) GuiDisable();
        DrawText("Tempo max (T):", px + 12, static_cast<int>(y + 6), 13, Color{45, 52, 60, 255});
        if (GuiTextBox(Rectangle{static_cast<float>(px + 124), y, static_cast<float>(kRightPanelWidth - 136), 24},
                       time_limit_buf, sizeof(time_limit_buf), time_edit_mode)) {
            time_edit_mode = !time_edit_mode;
        }
        if (!is_edit) GuiEnable();
        y += 30.0f;
    }

    // Botao Run
    if (!is_edit) GuiDisable();
    if (GuiButton(Rectangle{static_cast<float>(px + 12), y, static_cast<float>(kRightPanelWidth - 24), 30}, "Executar (Run)")) {
        if (!info.run) {
            status_msg = std::string(info.name) + " ainda nao implementado";
        } else {
            AlgoParams params;
            params.start = editor.start_node;
            params.target = editor.target_node;
            bool params_ok = true;
            if (is_rat_lab && time_limit_buf[0] != '\0') {
                char* endptr = nullptr;
                double parsed_t = std::strtod(time_limit_buf, &endptr);
                if (endptr == time_limit_buf || *endptr != '\0' || parsed_t < 0.0 || !std::isfinite(parsed_t)) {
                    status_msg = "Erro: tempo maximo (T) invalido";
                    params_ok = false;
                } else {
                    params.max_time = parsed_t;
                }
            }
            if (params_ok) {
                std::string err = validate(g, info, params);
                if (!err.empty()) {
                    status_msg = "Erro: " + err;
                } else {
                    Trace tr = info.run(g, params);
                    if (!tr.ok) {
                        status_msg = "Erro: " + tr.error;
                    } else {
                        status_msg = std::string("Executando: ") + info.name;
                    }
                    player.load(g, std::move(tr));
                    player.set_speed(speed);
                    mode = AppMode::Run;
                }
            }
        }
    }
    if (!is_edit) GuiEnable();
    y += 38.0f;

    // Controles do Player (ativos em Run)
    if (is_edit) GuiDisable();
    const char* play_lbl = (player.loaded() && player.playing()) ? "Pause" : "Play";
    if (GuiButton(Rectangle{static_cast<float>(px + 12), y, 58, 28}, play_lbl)) {
        player.toggle();
    }
    if (GuiButton(Rectangle{static_cast<float>(px + 74), y, 34, 28}, "<")) {
        player.pause();
        player.step_back();
    }
    if (GuiButton(Rectangle{static_cast<float>(px + 112), y, 34, 28}, ">")) {
        player.pause();
        player.step_forward();
    }
    if (GuiButton(Rectangle{static_cast<float>(px + 150), y, 58, 28}, "Reset")) {
        player.clear();
        mode = AppMode::Edit;
        status_msg = "Modo Edicao";
    }
    if (GuiButton(Rectangle{static_cast<float>(px + 212), y, 56, 28}, "Fim")) {
        player.finish();
    }
    if (is_edit) GuiEnable();
    y += 36.0f;

    char speed_buf[32];
    std::snprintf(speed_buf, sizeof(speed_buf), "%.2fx", speed);
    GuiSlider(Rectangle{static_cast<float>(px + 64), y, static_cast<float>(kRightPanelWidth - 120), 20}, "Vel:", speed_buf, &speed, 0.25f, 16.0f);
    player.set_speed(speed);
    y += 28.0f;

    if (player.loaded()) {
        char step_buf[64];
        std::snprintf(step_buf, sizeof(step_buf), "Passo: %zu / %zu", player.cursor(), player.size());
        DrawText(step_buf, px + 12, static_cast<int>(y), 14, Color{50, 58, 68, 255});
        y += 22.0f;

        DrawLine(px + 12, static_cast<int>(y), w - 12, static_cast<int>(y), Color{200, 206, 214, 255});
        y += 8.0f;
        DrawText(frontier_title(player.trace().frontier_kind), px + 12, static_cast<int>(y), 15, Color{30, 36, 44, 255});
        y += 22.0f;

        const auto& front = player.state().frontier;
        const float max_front_y = std::min(static_cast<float>(h - kBottomBarHeight - 160), y + 120.0f);
        for (std::size_t i = 0; i < front.size() && y + 22.0f <= max_front_y; ++i) {
            NodeId nid = front[i].node;
            std::string lbl = g.has_node(nid) ? g.label(nid) : "?";
            if (player.trace().frontier_kind == FrontierKind::PriorityQueue ||
                player.trace().frontier_kind == FrontierKind::MinHeap) {
                char item_buf[64];
                std::snprintf(item_buf, sizeof(item_buf), "%s (%.1f)", lbl.c_str(), front[i].priority);
                lbl = item_buf;
            }
            DrawRectangle(px + 14, static_cast<int>(y), kRightPanelWidth - 28, 20, Color{226, 232, 240, 255});
            DrawText(lbl.c_str(), px + 22, static_cast<int>(y + 3), 13, Color{30, 36, 44, 255});
            y += 23.0f;
        }

        // Tabela No | Dist/Valor | Pai
        if (y + 40.0f < static_cast<float>(h - kBottomBarHeight)) {
            y += 4.0f;
            DrawLine(px + 12, static_cast<int>(y), w - 12, static_cast<int>(y), Color{200, 206, 214, 255});
            y += 6.0f;
            DrawText("No   | Valor  | Pai", px + 14, static_cast<int>(y), 13, Color{45, 52, 60, 255});
            y += 18.0f;

            const auto& st = player.state();
            const auto& res = player.trace().result;
            const float max_table_y = static_cast<float>(h - kBottomBarHeight) - static_cast<float>(info.pseudocode.size() * 16 + 26);
            for (NodeId nid : g.nodes()) {
                if (y + 16.0f > max_table_y) break;
                std::string val_str = "-";
                if (static_cast<std::size_t>(nid) < st.label.size()) {
                    double d = st.label[nid][static_cast<std::size_t>(LabelSlot::Dist)];
                    double k = st.label[nid][static_cast<std::size_t>(LabelSlot::Key)];
                    double v = !std::isnan(d) ? d : k;
                    if (!std::isnan(v)) {
                        if (std::isinf(v)) {
                            val_str = "inf";
                        } else {
                            char vb[24];
                            std::snprintf(vb, sizeof(vb), "%.1f", v);
                            val_str = vb;
                        }
                    }
                }
                std::string par_str = "-";
                if (static_cast<std::size_t>(nid) < res.parent.size() && res.parent[nid] != kNoNode && g.has_node(res.parent[nid])) {
                    par_str = g.label(res.parent[nid]);
                }
                char row_buf[64];
                std::snprintf(row_buf, sizeof(row_buf), "%-4s | %-6s | %s", g.label(nid).c_str(), val_str.c_str(), par_str.c_str());
                DrawText(row_buf, px + 14, static_cast<int>(y), 13, Color{50, 58, 68, 255});
                y += 16.0f;
            }
        }

        // Pseudocodigo com linha atual destacada
        if (!info.pseudocode.empty() && y + 32.0f < static_cast<float>(h - kBottomBarHeight)) {
            y += 4.0f;
            DrawLine(px + 12, static_cast<int>(y), w - 12, static_cast<int>(y), Color{200, 206, 214, 255});
            y += 6.0f;
            for (int li = 0; li < static_cast<int>(info.pseudocode.size()) && y + 16.0f <= static_cast<float>(h - kBottomBarHeight); ++li) {
                bool active = (player.state().pseudo_line == li);
                if (active) {
                    DrawRectangle(px + 10, static_cast<int>(y - 1), kRightPanelWidth - 20, 16, Color{242, 193, 78, 120});
                }
                DrawText(info.pseudocode[static_cast<std::size_t>(li)].c_str(), px + 14, static_cast<int>(y), 12,
                         active ? Color{20, 24, 30, 255} : Color{80, 90, 102, 255});
                y += 16.0f;
            }
        }
    }

    if (dropdown_open) GuiUnlock();

    // Dropdown desenhado por ultimo (Armadilha A5)
    std::string algo_names;
    for (std::size_t i = 0; i < registry.size(); ++i) {
        if (i > 0) algo_names += ";";
        algo_names += registry[i].name;
    }
    if (!is_edit) GuiDisable();
    DrawText("Algo:", px + 12, static_cast<int>(dropdown_y + 7), 14, Color{45, 52, 60, 255});
    if (GuiDropdownBox(Rectangle{static_cast<float>(px + 54), dropdown_y, static_cast<float>(kRightPanelWidth - 66), 28},
                       algo_names.c_str(), &selected_algo, dropdown_open)) {
        dropdown_open = !dropdown_open;
    }
    if (!is_edit) GuiEnable();

    // Barra inferior (status / note)
    std::string bottom_txt = status_msg;
    if (mode == AppMode::Run && player.loaded() && !player.state().note.empty()) {
        bottom_txt = player.state().note;
    }
    DrawText(bottom_txt.c_str(), 12, h - kBottomBarHeight + 14, 16, Color{40, 48, 56, 255});
    const char* mode_txt = is_edit ? "Modo: EDITAR  [1..4 ferramentas | Del apaga | Esc cancela]"
                                   : "Modo: EXECUTAR  [Espaco Play/Pause | <-/-> Passo | R Reset]";
    DrawText(mode_txt, 12, h - 22, 13, Color{95, 105, 118, 255});
}

} // namespace gv

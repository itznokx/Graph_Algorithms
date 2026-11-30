#include "ui/graph_io.hpp"

#include <cmath>
#include <cstdlib>
#include <sstream>
#include <unordered_map>

namespace gv {

std::string serialize_graph(const Graph& g, const std::vector<Vec2>& positions) {
    std::ostringstream out;
    out << "graph directed=" << (g.directed() ? 1 : 0)
        << " weighted=" << (g.weighted() ? 1 : 0) << "\n";

    auto alive_nodes = g.nodes();
    std::vector<int> dense_id(g.node_capacity(), -1);
    for (std::size_t i = 0; i < alive_nodes.size(); ++i) {
        NodeId nid = alive_nodes[i];
        dense_id[nid] = static_cast<int>(i);
        Vec2 pos{0.0f, 0.0f};
        if (static_cast<std::size_t>(nid) < positions.size()) {
            pos = positions[nid];
        }
        std::string lbl = g.label(nid);
        if (lbl.empty()) {
            lbl = "N" + std::to_string(i);
        }
        out << "node " << i << " " << lbl << " " << pos.x << " " << pos.y << "\n";
    }

    for (EdgeId eid : g.edges()) {
        const Edge& e = g.edge(eid);
        out << "edge " << dense_id[e.u] << " " << dense_id[e.v] << " " << e.weight << "\n";
    }

    return out.str();
}

bool deserialize_graph(const std::string& text, GraphDoc& out, std::string& err) {
    std::istringstream in(text);
    std::string line;
    bool header_seen = false;
    bool directed = false;
    bool weighted = true;

    Graph g;
    std::vector<Vec2> positions;
    std::unordered_map<int, NodeId> id_map;
    bool any_missing_pos = false;

    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        std::istringstream ls(line);
        std::string kind;
        if (!(ls >> kind)) {
            continue;
        }
        if (kind == "graph") {
            std::string tok;
            while (ls >> tok) {
                if (tok.rfind("directed=", 0) == 0) {
                    directed = (std::atoi(tok.c_str() + 9) != 0);
                } else if (tok.rfind("weighted=", 0) == 0) {
                    weighted = (std::atoi(tok.c_str() + 9) != 0);
                }
            }
            g = Graph(directed, weighted);
            header_seen = true;
        } else if (kind == "node") {
            if (!header_seen) {
                err = "cabecalho 'graph' ausente";
                return false;
            }
            int file_id = -1;
            std::string label;
            if (!(ls >> file_id >> label) || file_id < 0) {
                err = "linha 'node' invalida";
                return false;
            }
            if (id_map.count(file_id)) {
                err = "id de no duplicado no arquivo";
                return false;
            }
            NodeId nid = g.add_node(label);
            id_map[file_id] = nid;
            if (static_cast<std::size_t>(nid) >= positions.size()) {
                positions.resize(static_cast<std::size_t>(nid) + 1);
            }
            float x = 0.0f;
            float y = 0.0f;
            if (ls >> x >> y) {
                if (!std::isfinite(x) || !std::isfinite(y)) {
                    err = "coordenada invalida";
                    return false;
                }
                positions[nid] = Vec2{x, y};
            } else {
                any_missing_pos = true;
            }
        } else if (kind == "edge") {
            if (!header_seen) {
                err = "cabecalho 'graph' ausente";
                return false;
            }
            int u_file = -1;
            int v_file = -1;
            float w = 1.0f;
            if (!(ls >> u_file >> v_file)) {
                err = "linha 'edge' invalida";
                return false;
            }
            if (ls >> w) {
                if (!std::isfinite(w)) {
                    err = "peso invalido";
                    return false;
                }
            } else {
                w = 1.0f;
            }
            auto it_u = id_map.find(u_file);
            auto it_v = id_map.find(v_file);
            if (it_u == id_map.end() || it_v == id_map.end()) {
                err = "aresta referencia no inexistente";
                return false;
            }
            if (g.add_edge(it_u->second, it_v->second, w) == kNoEdge) {
                err = "aresta invalida ou duplicada";
                return false;
            }
        } else {
            err = "comando desconhecido: " + kind;
            return false;
        }
    }

    if (!header_seen) {
        err = "arquivo vazio ou sem cabecalho 'graph'";
        return false;
    }

    out.graph = std::move(g);
    out.positions = std::move(positions);
    out.any_missing_pos = any_missing_pos;
    return true;
}

GraphDoc make_legacy_preset() {
    GraphDoc doc;
    doc.graph = Graph(true, true);
    auto a = doc.graph.add_node("A");
    auto b = doc.graph.add_node("B");
    auto c = doc.graph.add_node("C");
    auto d = doc.graph.add_node("D");
    auto e = doc.graph.add_node("E");
    auto f = doc.graph.add_node("F");
    auto gg = doc.graph.add_node("G");

    doc.graph.add_edge(a, b, 2.0f);
    doc.graph.add_edge(b, c, 3.0f);
    doc.graph.add_edge(c, d, 1.0f);
    doc.graph.add_edge(d, e, 4.0f);
    doc.graph.add_edge(e, f, 2.5f);
    doc.graph.add_edge(a, gg, 5.0f);
    doc.any_missing_pos = true;
    return doc;
}

} // namespace gv

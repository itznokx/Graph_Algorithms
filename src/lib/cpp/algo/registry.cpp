#include "algo/registry.hpp"
#include "algo/algos.hpp"
#include "algos.hpp"
#include "trace.hpp"

namespace gv {

const std::vector<AlgoInfo>& algorithm_registry() {
    static const std::vector<AlgoInfo> reg = {
        {
            "bfs",
            "BFS",
            true,
            false,
            false,
            false,
            false,
            FrontierKind::Queue,
            {""},
            &run_bfs
        },
        {
            "dfs",
            "DFS",
            true,
            false,
            false,
            false,
            false,
            FrontierKind::Stack,
            {""},
            &run_dfs
        },
        {
            "topo",
            "Ordenacao Topologica",
            false,
            false,
            true,
            false,
            false,
            FrontierKind::Stack,
            {""},
            &run_topo
        },
        {
            "prim",
            "Prim",
            true,
            false,
            false,
            true,
            false,
            FrontierKind::MinHeap,
            {""},
            &run_prim
        },
        {
            "dijkstra",
            "Dijkstra",
            true,
            true,
            false,
            false,
            true,
            FrontierKind::MinHeap,
            {""},
            &run_dijkstra
        },
        {
            "route-change",
            "Desvio de Rota",
            true,
            true,
            false,
            true,
            true,
            FrontierKind::MinHeap,
            {""},
            &run_route_change
        },
        {
            "rat-lab",
            "Labirinto",
            true,
            false,
            true,
            false,
            true,
            FrontierKind::MinHeap,
            {""},
            &run_rat_lab
        }
    };
    return reg;
}

std::string validate(const Graph& g, const AlgoInfo& info, const AlgoParams& params) {
    if (g.node_count() == 0) {
        return "grafo vazio";
    }
    if (info.needs_directed && !g.directed()) {
        return "algoritmo requer grafo direcionado";
    }
    if (info.needs_undirected && g.directed()) {
        return "algoritmo requer grafo nao direcionado";
    }
    if (info.needs_nonneg_weights && g.has_negative_weight()) {
        return "algoritmo nao aceita pesos negativos";
    }
    if (info.needs_start && !g.has_node(params.start)) {
        return "no de origem invalido";
    }
    if (params.target != kNoNode && !g.has_node(params.target)) {
        return "no de destino invalido";
    }
    if (std::string(info.id) == "route-change" && params.target == kNoNode) {
        return "algoritmo requer no de destino (C-1)";
    }
    return "";
}

}

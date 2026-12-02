#include "algo/algos.hpp"
#include "algo/heap_minimo.hpp"

#include <cstdio>
#include <string>
#include <vector>

namespace gv {

// Adaptacao do algoritmo "Desvio de Rota" (beecrowd 1123) para o visualizador.
//   - K = params.start (cidade onde o veiculo foi consertado)
//   - C - 1 = params.target (destino da rota de servico 0, 1, ..., C - 1)
//   - Se u < C - 1, o veiculo so pode seguir para u + 1.
Trace run_route_change(const Graph& g, const AlgoParams& params) {
    Trace trace;
    trace.algo_id = "route-change";
    trace.graph_revision = g.revision();
    trace.frontier_kind = FrontierKind::MinHeap;

    const std::size_t ncap = g.node_capacity();
    trace.result.parent.assign(ncap, kNoNode);
    trace.result.parent_edge.assign(ncap, kNoEdge);
    trace.result.dist.assign(ncap, kInf);

    if (g.directed()) {
        trace.ok = false;
        trace.error = "algoritmo requer grafo nao direcionado";
        return trace;
    }
    if (g.has_negative_weight()) {
        trace.ok = false;
        trace.error = "algoritmo nao aceita pesos negativos";
        return trace;
    }
    if (!g.has_node(params.start)) {
        trace.ok = false;
        trace.error = "no de origem (K) invalido";
        return trace;
    }
    if (params.target == kNoNode || !g.has_node(params.target)) {
        trace.ok = false;
        trace.error = "no de destino (C-1) invalido";
        return trace;
    }

    const NodeId K = params.start;
    const NodeId dest = params.target; // C - 1
    const int C = dest + 1;

    std::vector<double> dist(ncap, kInf);
    HeapMinimo pq(ncap);
    for (NodeId nid : g.nodes()) {
        pq.push(nid, kInf);
        trace.steps.push_back(Step{StepType::SetLabel, nid, kNoNode, kNoEdge, LabelSlot::Dist, kInf, 0, true, {}});
        trace.steps.push_back(Step{StepType::Push, nid, kNoNode, kNoEdge, LabelSlot::Dist, kInf, 0, true, {}});
    }

    dist[K] = 0.0;
    trace.result.dist[K] = 0.0;
    pq.decrease_key(K, 0.0);

    trace.steps.push_back(Step{StepType::SetLabel, K, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 0, true, {}});
    trace.steps.push_back(Step{StepType::Discover, K, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 0, true, {}});
    trace.steps.push_back(Step{StepType::Push, K, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 0, false, {}});

    while (!pq.empty()) {
        auto top_item = pq.pop();
        double custoAtual = top_item.dist;
        NodeId u = top_item.node;

        if (custoAtual == kInf) {
            break;
        }
        if (custoAtual > dist[u]) {
            continue;
        }

        trace.result.visit_order.push_back(u);
        if (trace.result.parent_edge[u] != kNoEdge) {
            trace.result.tree_edges.push_back(trace.result.parent_edge[u]);
            trace.steps.push_back(Step{StepType::TreeEdge, kNoNode, kNoNode, trace.result.parent_edge[u], LabelSlot::Dist, 0.0, 2, true, {}});
        }
        trace.steps.push_back(Step{StepType::Pop, u, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 2, true, {}});
        trace.steps.push_back(Step{StepType::Visit, u, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 2, false, {}});

        if (u == C - 1) {
            trace.steps.push_back(Step{StepType::Finish, u, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 6, false, {}});
            break;
        }

        for (const Arc& arc : g.out_arcs(u)) {
            EdgeId e = arc.edge;
            NodeId v = arc.to;
            double peso = static_cast<double>(g.edge(e).weight);

            trace.steps.push_back(Step{StepType::ExamineEdge, u, v, e, LabelSlot::Dist, 0.0, 3, false, {}});

            // Restricao da rota de servico: se 'u' esta antes do destino na rota (0 a C - 2),
            // o veiculo e obrigado a seguir exatamente para a proxima cidade da rota (u + 1).
            if (u < C - 1 && v != u + 1) {
                trace.steps.push_back(Step{StepType::RejectEdge, kNoNode, kNoNode, e, LabelSlot::Dist, 0.0, 4, false, {}});
                continue;
            }

            if (dist[u] != kInf && dist[u] + peso < dist[v]) {
                bool first_discover = (dist[v] == kInf);
                dist[v] = dist[u] + peso;
                trace.result.dist[v] = dist[v];
                trace.result.parent[v] = u;
                trace.result.parent_edge[v] = e;
                pq.decrease_key(v, dist[v]);

                if (first_discover) {
                    trace.steps.push_back(Step{StepType::Discover, v, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 5, true, {}});
                }
                trace.steps.push_back(Step{StepType::Relax, v, u, e, LabelSlot::Dist, dist[v], 5, true, {}});
                trace.steps.push_back(Step{StepType::Push, v, kNoNode, kNoEdge, LabelSlot::Dist, dist[v], 5, false, {}});
            } else {
                trace.steps.push_back(Step{StepType::RejectEdge, kNoNode, kNoNode, e, LabelSlot::Dist, 0.0, 4, false, {}});
            }
        }

        trace.steps.push_back(Step{StepType::Finish, u, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 6, false, {}});
    }

    if (trace.result.dist[dest] != kInf) {
        std::vector<NodeId> rev_path;
        std::vector<EdgeId> rev_edges;
        for (NodeId cur = dest; cur != kNoNode; cur = trace.result.parent[cur]) {
            rev_path.push_back(cur);
            if (trace.result.parent_edge[cur] != kNoEdge) {
                rev_edges.push_back(trace.result.parent_edge[cur]);
            }
        }
        trace.result.path.assign(rev_path.rbegin(), rev_path.rend());
        trace.result.total_weight = trace.result.dist[dest];

        for (std::size_t i = 0; i < trace.result.path.size(); ++i) {
            trace.steps.push_back(Step{StepType::ResultNode, trace.result.path[i], kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 7, true, {}});
        }
        for (std::size_t i = rev_edges.size(); i > 0; --i) {
            trace.steps.push_back(Step{StepType::ResultEdge, kNoNode, kNoNode, rev_edges[i - 1], LabelSlot::Dist, 0.0, 7, true, {}});
        }

        char msg[96];
        std::snprintf(msg, sizeof(msg), "Custo minimo de pedagio ate %s: %.1f", g.label(dest).c_str(), trace.result.total_weight);
        trace.steps.push_back(Step{StepType::Note, kNoNode, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 7, false, msg});
    } else {
        trace.steps.push_back(Step{StepType::Note, kNoNode, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 7, false, "Destino inacessivel respeitando a rota de servico"});
    }

    return trace;
}

} // namespace gv

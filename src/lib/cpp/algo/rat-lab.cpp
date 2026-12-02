#include "algo/algos.hpp"
#include "algo/heap_minimo.hpp"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace gv {

Trace run_rat_lab(const Graph& g, const AlgoParams& params) {
    Trace trace;
    trace.algo_id = "rat-lab";
    trace.graph_revision = g.revision();
    trace.frontier_kind = FrontierKind::MinHeap;

    const std::size_t ncap = g.node_capacity();
    trace.result.parent.assign(ncap, kNoNode);
    trace.result.parent_edge.assign(ncap, kNoEdge);
    trace.result.dist.assign(ncap, kInf);

    if (!g.directed()) {
        trace.ok = false;
        trace.error = "algoritmo requer grafo direcionado";
        return trace;
    }
    if (g.has_negative_weight()) {
        trace.ok = false;
        trace.error = "algoritmo nao aceita pesos negativos";
        return trace;
    }
    if (!g.has_node(params.start)) {
        trace.ok = false;
        trace.error = "sala de saida invalida";
        return trace;
    }
    if (params.max_time < 0.0 || std::isnan(params.max_time)) {
        trace.ok = false;
        trace.error = "tempo maximo (T) invalido";
        return trace;
    }

    // Constroi o grafo invertido auxiliar mantendo o EdgeId original para o visualizador.
    std::vector<std::vector<Arc>> rev_adj(ncap);
    for (EdgeId eid : g.edges()) {
        const Edge& e = g.edge(eid);
        rev_adj[static_cast<std::size_t>(e.v)].push_back(Arc{eid, e.u});
    }

    const NodeId exit_room = params.start;
    std::vector<double> dist(ncap, kInf);
    std::vector<int> resolvido(ncap, 0);

    HeapMinimo pq(ncap);
    for (NodeId nid : g.nodes()) {
        pq.push(nid, kInf);
        trace.steps.push_back(Step{StepType::SetLabel, nid, kNoNode, kNoEdge, LabelSlot::Dist, kInf, 0, true, {}});
        trace.steps.push_back(Step{StepType::Push, nid, kNoNode, kNoEdge, LabelSlot::Dist, kInf, 0, true, {}});
    }

    dist[exit_room] = 0.0;
    trace.result.dist[exit_room] = 0.0;
    pq.decrease_key(exit_room, 0.0);

    trace.steps.push_back(Step{StepType::SetLabel, exit_room, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 0, true, {}});
    trace.steps.push_back(Step{StepType::Discover, exit_room, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 0, true, {}});
    trace.steps.push_back(Step{StepType::Push, exit_room, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 0, false, {}});

    while (!pq.empty()) {
        auto top_item = pq.pop();
        double custo_v = top_item.dist;
        NodeId v = top_item.node;

        if (custo_v == kInf) {
            break;
        }
        if (resolvido[v] == 1) {
            continue;
        }

        resolvido[v] = 1;
        trace.result.visit_order.push_back(v);

        if (trace.result.parent_edge[v] != kNoEdge) {
            trace.result.tree_edges.push_back(trace.result.parent_edge[v]);
            trace.steps.push_back(Step{StepType::TreeEdge, kNoNode, kNoNode, trace.result.parent_edge[v], LabelSlot::Dist, 0.0, 2, true, {}});
        }
        trace.steps.push_back(Step{StepType::Pop, v, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 2, true, {}});
        trace.steps.push_back(Step{StepType::Visit, v, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 2, false, {}});

        for (const Arc& arc : rev_adj[static_cast<std::size_t>(v)]) {
            EdgeId e = arc.edge;
            NodeId u = arc.to; // No grafo original, a passagem e u -> v

            trace.steps.push_back(Step{StepType::ExamineEdge, v, u, e, LabelSlot::Dist, 0.0, 3, false, {}});

            double peso = static_cast<double>(g.edge(e).weight);
            if (resolvido[u] == 0 && dist[v] + peso < dist[u]) {
                bool first_discover = (dist[u] == kInf);
                dist[u] = dist[v] + peso;
                trace.result.dist[u] = dist[u];
                trace.result.parent[u] = v;
                trace.result.parent_edge[u] = e;
                pq.decrease_key(u, dist[u]);

                if (first_discover) {
                    trace.steps.push_back(Step{StepType::Discover, u, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 5, true, {}});
                }
                trace.steps.push_back(Step{StepType::Relax, u, v, e, LabelSlot::Dist, dist[u], 5, true, {}});
                trace.steps.push_back(Step{StepType::Push, u, kNoNode, kNoEdge, LabelSlot::Dist, dist[u], 5, false, {}});
            } else {
                trace.steps.push_back(Step{StepType::RejectEdge, kNoNode, kNoNode, e, LabelSlot::Dist, 0.0, 4, false, {}});
            }
        }

        trace.steps.push_back(Step{StepType::Finish, v, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 6, false, {}});
    }

    const bool has_limit = !std::isinf(params.max_time);
    int escaped_mice = 0;
    int total_mice = 0;

    std::vector<NodeId> result_nodes;
    std::vector<EdgeId> result_edges;

    for (NodeId nid : g.nodes()) {
        if (nid == exit_room) {
            result_nodes.push_back(nid);
            continue;
        }
        ++total_mice;
        double d = trace.result.dist[nid];
        bool escaped = has_limit ? (d <= params.max_time) : (d < kInf);
        if (escaped) {
            ++escaped_mice;
            result_nodes.push_back(nid);
            if (trace.result.parent_edge[nid] != kNoEdge) {
                result_edges.push_back(trace.result.parent_edge[nid]);
            }
        }
    }

    trace.result.total_weight = static_cast<double>(escaped_mice);

    for (NodeId rn : result_nodes) {
        trace.steps.push_back(Step{StepType::ResultNode, rn, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 7, true, {}});
    }
    for (EdgeId re : result_edges) {
        trace.steps.push_back(Step{StepType::ResultEdge, kNoNode, kNoNode, re, LabelSlot::Dist, 0.0, 7, true, {}});
    }

    char msg[128];
    if (has_limit) {
        std::snprintf(msg, sizeof(msg), "Ratos que escapam (T <= %.1f): %d de %d", params.max_time, escaped_mice, total_mice);
    } else {
        std::snprintf(msg, sizeof(msg), "Ratos que alcancam a saida %s: %d de %d", g.label(exit_room).c_str(), escaped_mice, total_mice);
    }
    trace.steps.push_back(Step{StepType::Note, kNoNode, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 7, false, msg});

    return trace;
}

} // namespace gv

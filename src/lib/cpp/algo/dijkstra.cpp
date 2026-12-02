#include "algo/algos.hpp"
#include "algo/heap_minimo.hpp"

#include <vector>

namespace gv {

Trace run_dijkstra(const Graph& g, const AlgoParams& params) {
    Trace trace;
    trace.algo_id = "dijkstra";
    trace.graph_revision = g.revision();
    trace.frontier_kind = FrontierKind::MinHeap;

    const std::size_t ncap = g.node_capacity();
    const std::size_t ecap = g.edge_capacity();
    trace.result.parent.assign(ncap, kNoNode);
    trace.result.parent_edge.assign(ncap, kNoEdge);
    trace.result.dist.assign(ncap, kInf);

    if (!g.has_node(params.start)) {
        trace.ok = false;
        trace.error = "no de origem invalido";
        return trace;
    }
    if (g.has_negative_weight()) {
        trace.ok = false;
        trace.error = "algoritmo nao aceita pesos negativos";
        return trace;
    }
    if (params.target != kNoNode && !g.has_node(params.target)) {
        trace.ok = false;
        trace.error = "no de destino invalido";
        return trace;
    }

    const NodeId s = params.start;
    std::vector<double> distance(ncap, kInf);
    std::vector<int> resolvido(ncap, 0);
    std::vector<bool> edge_done(ecap, false);

    HeapMinimo Q(ncap);
    for (NodeId nid : g.nodes()) {
        Q.push(nid, kInf);
        trace.steps.push_back(Step{StepType::SetLabel, nid, kNoNode, kNoEdge, LabelSlot::Dist, kInf, 0, true, {}});
        trace.steps.push_back(Step{StepType::Push, nid, kNoNode, kNoEdge, LabelSlot::Dist, kInf, 0, true, {}});
    }

    distance[s] = 0.0;
    trace.result.dist[s] = 0.0;
    Q.decrease_key(s, 0.0);

    trace.steps.push_back(Step{StepType::SetLabel, s, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 0, true, {}});
    trace.steps.push_back(Step{StepType::Discover, s, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 0, true, {}});
    trace.steps.push_back(Step{StepType::Push, s, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 0, false, {}});

    while (!Q.empty()) {
        auto top_item = Q.pop();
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

        for (const Arc& arc : g.out_arcs(v)) {
            EdgeId e = arc.edge;
            NodeId u = arc.to;
            if (!g.directed()) {
                if (edge_done[e]) {
                    continue;
                }
                edge_done[e] = true;
            }

            trace.steps.push_back(Step{StepType::ExamineEdge, v, u, e, LabelSlot::Dist, 0.0, 3, false, {}});

            double peso = static_cast<double>(g.edge(e).weight);
            if (resolvido[u] == 0) {
                if (distance[v] + peso < distance[u]) {
                    bool first_discover = (distance[u] == kInf);
                    distance[u] = distance[v] + peso;
                    trace.result.dist[u] = distance[u];
                    trace.result.parent[u] = v;
                    trace.result.parent_edge[u] = e;
                    Q.decrease_key(u, distance[u]);

                    if (first_discover) {
                        trace.steps.push_back(Step{StepType::Discover, u, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 5, true, {}});
                    }
                    trace.steps.push_back(Step{StepType::Relax, u, v, e, LabelSlot::Dist, distance[u], 5, true, {}});
                    trace.steps.push_back(Step{StepType::Push, u, kNoNode, kNoEdge, LabelSlot::Dist, distance[u], 5, false, {}});
                } else {
                    trace.steps.push_back(Step{StepType::RejectEdge, kNoNode, kNoNode, e, LabelSlot::Dist, 0.0, 4, false, {}});
                }
            } else {
                trace.steps.push_back(Step{StepType::RejectEdge, kNoNode, kNoNode, e, LabelSlot::Dist, 0.0, 4, false, {}});
            }
        }

        trace.steps.push_back(Step{StepType::Finish, v, kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 6, false, {}});
    }

    if (params.target != kNoNode && trace.result.dist[params.target] != kInf) {
        std::vector<NodeId> rev_path;
        std::vector<EdgeId> rev_edges;
        for (NodeId cur = params.target; cur != kNoNode; cur = trace.result.parent[cur]) {
            rev_path.push_back(cur);
            if (trace.result.parent_edge[cur] != kNoEdge) {
                rev_edges.push_back(trace.result.parent_edge[cur]);
            }
        }
        trace.result.path.assign(rev_path.rbegin(), rev_path.rend());
        trace.result.total_weight = trace.result.dist[params.target];

        for (std::size_t i = 0; i < trace.result.path.size(); ++i) {
            bool has_more = (i + 1 < trace.result.path.size()) || !rev_edges.empty();
            trace.steps.push_back(Step{StepType::ResultNode, trace.result.path[i], kNoNode, kNoEdge, LabelSlot::Dist, 0.0, 7, has_more, {}});
        }
        for (std::size_t i = rev_edges.size(); i > 0; --i) {
            bool has_more = (i > 1);
            trace.steps.push_back(Step{StepType::ResultEdge, kNoNode, kNoNode, rev_edges[i - 1], LabelSlot::Dist, 0.0, 7, has_more, {}});
        }
    }

    return trace;
}

} // namespace gv

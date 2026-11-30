#include "algo/algos.hpp"

#include <cstdio>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace gv {

Trace run_prim(const Graph& g, const AlgoParams& params) {
    Trace trace;
    trace.algo_id = "prim";
    trace.graph_revision = g.revision();
    trace.frontier_kind = FrontierKind::MinHeap;

    const std::size_t ncap = g.node_capacity();
    const std::size_t ecap = g.edge_capacity();
    trace.result.parent.assign(ncap, kNoNode);
    trace.result.parent_edge.assign(ncap, kNoEdge);
    trace.result.total_weight = 0.0;

    if (g.directed()) {
        trace.ok = false;
        trace.error = "algoritmo requer grafo nao direcionado";
        return trace;
    }
    if (!g.has_node(params.start)) {
        trace.ok = false;
        trace.error = "no de origem invalido";
        return trace;
    }

    std::vector<double> key(ncap, kInf);
    std::vector<bool> in_tree(ncap, false);
    std::vector<bool> edge_done(ecap, false);
    std::set<std::pair<double, NodeId>> pq;

    const std::vector<NodeId> all_nodes = g.nodes();
    for (NodeId v : all_nodes) {
        trace.steps.push_back(Step{StepType::SetLabel, v, kNoNode, kNoEdge, LabelSlot::Key, kInf, 0, true, {}});
    }

    std::vector<NodeId> roots;
    roots.reserve(all_nodes.size());
    roots.push_back(params.start);
    for (NodeId v : all_nodes) {
        if (v != params.start) {
            roots.push_back(v);
        }
    }

    for (NodeId root : roots) {
        if (in_tree[root]) {
            continue;
        }
        if (root != params.start) {
            trace.steps.push_back(Step{
                StepType::Note, kNoNode, kNoNode, kNoEdge, LabelSlot::Key, 0.0, 1, false,
                "grafo desconexo: floresta geradora minima"
            });
        }

        key[root] = 0.0;
        pq.insert({0.0, root});
        trace.steps.push_back(Step{StepType::SetLabel, root, kNoNode, kNoEdge, LabelSlot::Key, 0.0, 1, true, {}});
        trace.steps.push_back(Step{StepType::Discover, root, kNoNode, kNoEdge, LabelSlot::Key, 0.0, 1, true, {}});
        trace.steps.push_back(Step{StepType::Push, root, kNoNode, kNoEdge, LabelSlot::Key, 0.0, 1, false, {}});

        while (!pq.empty()) {
            const NodeId u = pq.begin()->second;
            pq.erase(pq.begin());

            in_tree[u] = true;
            trace.result.visit_order.push_back(u);

            const EdgeId pe = trace.result.parent_edge[u];
            if (pe != kNoEdge) {
                trace.result.tree_edges.push_back(pe);
                trace.result.total_weight += static_cast<double>(g.edge(pe).weight);
                trace.steps.push_back(Step{StepType::Pop, u, kNoNode, kNoEdge, LabelSlot::Key, 0.0, 2, true, {}});
                trace.steps.push_back(Step{StepType::Visit, u, kNoNode, kNoEdge, LabelSlot::Key, 0.0, 2, true, {}});
                trace.steps.push_back(Step{StepType::TreeEdge, kNoNode, kNoNode, pe, LabelSlot::Key, 0.0, 2, false, {}});
            } else {
                trace.steps.push_back(Step{StepType::Pop, u, kNoNode, kNoEdge, LabelSlot::Key, 0.0, 2, true, {}});
                trace.steps.push_back(Step{StepType::Visit, u, kNoNode, kNoEdge, LabelSlot::Key, 0.0, 2, false, {}});
            }

            for (const Arc& arc : g.out_arcs(u)) {
                const EdgeId e = arc.edge;
                const NodeId v = arc.to;
                if (edge_done[e]) {
                    continue;
                }
                edge_done[e] = true;

                trace.steps.push_back(Step{StepType::ExamineEdge, u, v, e, LabelSlot::Key, 0.0, 3, false, {}});

                const double w = static_cast<double>(g.edge(e).weight);
                if (!in_tree[v] && w < key[v]) {
                    const bool first_discover = (key[v] == kInf);
                    if (!first_discover) {
                        pq.erase({key[v], v});
                    }
                    key[v] = w;
                    trace.result.parent[v] = u;
                    trace.result.parent_edge[v] = e;
                    pq.insert({w, v});

                    if (first_discover) {
                        trace.steps.push_back(Step{StepType::Discover, v, kNoNode, kNoEdge, LabelSlot::Key, 0.0, 5, true, {}});
                    }
                    trace.steps.push_back(Step{StepType::Relax, v, u, e, LabelSlot::Key, w, 5, true, {}});
                    trace.steps.push_back(Step{StepType::Push, v, kNoNode, kNoEdge, LabelSlot::Key, w, 5, false, {}});
                } else {
                    trace.steps.push_back(Step{StepType::RejectEdge, kNoNode, kNoNode, e, LabelSlot::Key, 0.0, 4, false, {}});
                }
            }

            trace.steps.push_back(Step{StepType::Finish, u, kNoNode, kNoEdge, LabelSlot::Key, 0.0, 6, false, {}});
        }
    }

    char note_buf[96];
    std::snprintf(note_buf, sizeof(note_buf), "peso total da MST/floresta: %.2f", trace.result.total_weight);
    trace.steps.push_back(Step{StepType::Note, kNoNode, kNoNode, kNoEdge, LabelSlot::Key, trace.result.total_weight, -1, false, note_buf});

    return trace;
}

} // namespace gv

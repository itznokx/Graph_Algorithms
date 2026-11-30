#include "algo/algos.hpp"

#include <algorithm>
#include <cstdint>
#include <sstream>
#include <vector>

namespace gv {

namespace {

enum class TopoColor : std::uint8_t { White, Gray, Black };

struct TopoContext {
    const Graph& g;
    Trace& trace;
    std::vector<TopoColor> color;
    std::vector<NodeId> finish_order;
    int time = 0;
    bool aborted = false;

    void visit(NodeId u) {
        if (aborted) {
            return;
        }
        ++time;
        trace.result.disc[u] = time;
        color[u] = TopoColor::Gray;
        trace.result.visit_order.push_back(u);

        trace.steps.push_back(Step{StepType::Discover, u, kNoNode, kNoEdge, LabelSlot::Disc, 0.0, 2, true, {}});
        trace.steps.push_back(Step{StepType::SetLabel, u, kNoNode, kNoEdge, LabelSlot::Disc, static_cast<double>(time), 2, true, {}});
        trace.steps.push_back(Step{StepType::Push, u, kNoNode, kNoEdge, LabelSlot::Disc, 0.0, 2, true, {}});
        trace.steps.push_back(Step{StepType::Visit, u, kNoNode, kNoEdge, LabelSlot::Disc, 0.0, 2, false, {}});

        for (const Arc& arc : g.out_arcs(u)) {
            if (aborted) {
                return;
            }
            EdgeId e = arc.edge;
            NodeId v = arc.to;

            trace.steps.push_back(Step{StepType::ExamineEdge, u, v, e, LabelSlot::Disc, 0.0, 3, false, {}});

            if (color[v] == TopoColor::White) {
                trace.result.parent[v] = u;
                trace.result.parent_edge[v] = e;
                trace.steps.push_back(Step{StepType::TreeEdge, kNoNode, kNoNode, e, LabelSlot::Disc, 0.0, 5, false, {}});
                visit(v);
                if (aborted) {
                    return;
                }
                trace.steps.push_back(Step{StepType::Visit, u, kNoNode, kNoEdge, LabelSlot::Disc, 0.0, 3, false, {}});
            } else if (color[v] == TopoColor::Gray) {
                trace.result.has_cycle = true;
                trace.ok = false;
                trace.error = "ciclo detectado: nao existe ordem topologica";
                trace.steps.push_back(Step{StepType::BackEdge, kNoNode, kNoNode, e, LabelSlot::Disc, 0.0, 4, false, {}});
                trace.steps.push_back(Step{StepType::Note, kNoNode, kNoNode, kNoEdge, LabelSlot::Disc, 0.0, 4, false, trace.error});
                aborted = true;
                return;
            } else {
                StepType edge_type = (trace.result.disc[u] < trace.result.disc[v])
                    ? StepType::ForwardEdge
                    : StepType::CrossEdge;
                trace.steps.push_back(Step{edge_type, kNoNode, kNoNode, e, LabelSlot::Disc, 0.0, 3, false, {}});
            }
        }

        ++time;
        trace.result.fin[u] = time;
        color[u] = TopoColor::Black;
        finish_order.push_back(u);
        trace.steps.push_back(Step{StepType::SetLabel, u, kNoNode, kNoEdge, LabelSlot::Fin, static_cast<double>(time), 6, true, {}});
        trace.steps.push_back(Step{StepType::Pop, u, kNoNode, kNoEdge, LabelSlot::Fin, 0.0, 6, true, {}});
        trace.steps.push_back(Step{StepType::Finish, u, kNoNode, kNoEdge, LabelSlot::Fin, 0.0, 6, false, {}});
    }
};

} // namespace

Trace run_topo(const Graph& g, const AlgoParams&) {
    Trace trace;
    trace.algo_id = "topo";
    trace.graph_revision = g.revision();
    trace.frontier_kind = FrontierKind::Stack;

    const std::size_t ncap = g.node_capacity();
    trace.result.parent.assign(ncap, kNoNode);
    trace.result.parent_edge.assign(ncap, kNoEdge);
    trace.result.disc.assign(ncap, 0);
    trace.result.fin.assign(ncap, 0);

    if (!g.directed()) {
        trace.ok = false;
        trace.error = "ordenacao topologica requer grafo direcionado";
        return trace;
    }

    TopoContext ctx{
        g,
        trace,
        std::vector<TopoColor>(ncap, TopoColor::White),
        {},
        0,
        false
    };

    for (NodeId r : g.nodes()) {
        if (ctx.aborted) {
            break;
        }
        if (ctx.color[r] == TopoColor::White) {
            ctx.visit(r);
        }
    }

    if (ctx.aborted) {
        return trace;
    }

    std::reverse(ctx.finish_order.begin(), ctx.finish_order.end());
    trace.result.topo_order = ctx.finish_order;

    const std::size_t n = trace.result.topo_order.size();
    std::ostringstream msg;
    msg << "ordem topologica:";
    for (std::size_t i = 0; i < n; ++i) {
        NodeId u = trace.result.topo_order[i];
        msg << " " << g.label(u);
        trace.steps.push_back(Step{
            StepType::SetLabel,
            u,
            kNoNode,
            kNoEdge,
            LabelSlot::TopoIndex,
            static_cast<double>(i),
            6,
            true,
            {}
        });
        trace.steps.push_back(Step{
            StepType::ResultNode,
            u,
            kNoNode,
            kNoEdge,
            LabelSlot::TopoIndex,
            0.0,
            6,
            (i + 1 < n),
            {}
        });
    }
    trace.steps.push_back(Step{StepType::Note, kNoNode, kNoNode, kNoEdge, LabelSlot::TopoIndex, 0.0, 6, false, msg.str()});

    return trace;
}

} // namespace gv

#include "viz/apply.hpp"

#include <algorithm>
#include <limits>

namespace gv {

void VisualState::reset(const Graph& g) {
    const std::size_t ncap = g.node_capacity();
    const std::size_t ecap = g.edge_capacity();
    const double nan_val = std::numeric_limits<double>::quiet_NaN();
    std::array<double, 5> empty_labels{nan_val, nan_val, nan_val, nan_val, nan_val};

    node.assign(ncap, NodeVis::Unvisited);
    edge.assign(ecap, EdgeVis::Normal);
    label.assign(ncap, empty_labels);
    candidate_edge.assign(ncap, kNoEdge);
    frontier.clear();
    current = kNoNode;
    note.clear();
    pseudo_line = -1;
}

namespace {

bool is_protected_edge(EdgeVis ev) {
    return ev == EdgeVis::Tree || ev == EdgeVis::Result;
}

void set_edge_vis(VisualState& st, EdgeId e, EdgeVis next_vis) {
    if (e < 0 || static_cast<std::size_t>(e) >= st.edge.size()) {
        return;
    }
    EdgeVis cur = st.edge[e];
    if (cur == EdgeVis::Result && next_vis != EdgeVis::Result) {
        return;
    }
    if (cur == EdgeVis::Tree && next_vis != EdgeVis::Tree && next_vis != EdgeVis::Result) {
        return;
    }
    st.edge[e] = next_vis;
}

void push_frontier(VisualState& st, NodeId n, double priority, FrontierKind kind) {
    auto it = std::find_if(st.frontier.begin(), st.frontier.end(), [n](const FrontierItem& item) {
        return item.node == n;
    });
    if (it != st.frontier.end()) {
        it->priority = priority;
    } else {
        st.frontier.push_back(FrontierItem{n, priority});
    }
    if (kind == FrontierKind::PriorityQueue || kind == FrontierKind::MinHeap) {
        std::sort(st.frontier.begin(), st.frontier.end(), [](const FrontierItem& a, const FrontierItem& b) {
            if (a.priority != b.priority) {
                return a.priority < b.priority;
            }
            return a.node < b.node;
        });
    }
}

void pop_frontier(VisualState& st, NodeId n) {
    st.frontier.erase(
        std::remove_if(st.frontier.begin(), st.frontier.end(), [n](const FrontierItem& item) {
            return item.node == n;
        }),
        st.frontier.end()
    );
}

} // namespace

void apply(const Step& step, VisualState& state, FrontierKind frontier_kind) {
    if (step.line >= 0) {
        state.pseudo_line = step.line;
    }

    switch (step.type) {
    case StepType::Discover:
        if (step.node >= 0 && static_cast<std::size_t>(step.node) < state.node.size()) {
            if (state.node[step.node] == NodeVis::Unvisited) {
                state.node[step.node] = NodeVis::Frontier;
            }
        }
        break;

    case StepType::Visit:
        if (state.current != kNoNode &&
            static_cast<std::size_t>(state.current) < state.node.size() &&
            state.node[state.current] == NodeVis::Current) {
            state.node[state.current] = NodeVis::Frontier;
        }
        if (step.node >= 0 && static_cast<std::size_t>(step.node) < state.node.size()) {
            state.node[step.node] = NodeVis::Current;
            state.current = step.node;
        }
        break;

    case StepType::Finish:
        if (step.node >= 0 && static_cast<std::size_t>(step.node) < state.node.size()) {
            state.node[step.node] = NodeVis::Finished;
            if (state.current == step.node) {
                state.current = kNoNode;
            }
        }
        break;

    case StepType::Push:
        if (step.node != kNoNode) {
            push_frontier(state, step.node, step.value, frontier_kind);
        }
        break;

    case StepType::Pop:
        if (step.node != kNoNode) {
            pop_frontier(state, step.node);
        }
        break;

    case StepType::ExamineEdge:
        if (step.edge >= 0 && static_cast<std::size_t>(step.edge) < state.edge.size()) {
            if (!is_protected_edge(state.edge[step.edge])) {
                state.edge[step.edge] = EdgeVis::Examined;
            }
        }
        break;

    case StepType::TreeEdge:
        set_edge_vis(state, step.edge, EdgeVis::Tree);
        break;

    case StepType::BackEdge:
        set_edge_vis(state, step.edge, EdgeVis::Back);
        break;

    case StepType::ForwardEdge:
        set_edge_vis(state, step.edge, EdgeVis::Forward);
        break;

    case StepType::CrossEdge:
        set_edge_vis(state, step.edge, EdgeVis::Cross);
        break;

    case StepType::RejectEdge:
        if (step.edge >= 0 && static_cast<std::size_t>(step.edge) < state.edge.size()) {
            if (!is_protected_edge(state.edge[step.edge])) {
                state.edge[step.edge] = EdgeVis::Rejected;
            }
        }
        break;

    case StepType::Relax:
        if (step.node >= 0 && static_cast<std::size_t>(step.node) < state.candidate_edge.size()) {
            EdgeId prev_cand = state.candidate_edge[step.node];
            if (prev_cand >= 0 &&
                static_cast<std::size_t>(prev_cand) < state.edge.size() &&
                state.edge[prev_cand] == EdgeVis::Candidate) {
                state.edge[prev_cand] = EdgeVis::Rejected;
            }
            state.candidate_edge[step.node] = step.edge;
            set_edge_vis(state, step.edge, EdgeVis::Candidate);
            state.label[step.node][static_cast<std::size_t>(step.slot)] = step.value;
        }
        break;

    case StepType::SetLabel:
        if (step.node >= 0 && static_cast<std::size_t>(step.node) < state.label.size()) {
            state.label[step.node][static_cast<std::size_t>(step.slot)] = step.value;
        }
        break;

    case StepType::ResultNode:
        if (step.node >= 0 && static_cast<std::size_t>(step.node) < state.node.size()) {
            state.node[step.node] = NodeVis::Result;
        }
        break;

    case StepType::ResultEdge:
        set_edge_vis(state, step.edge, EdgeVis::Result);
        break;

    case StepType::Note:
        state.note = step.text;
        break;
    }
}

} // namespace gv

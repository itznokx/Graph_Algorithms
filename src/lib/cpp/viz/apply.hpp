#pragma once

#include "algo/trace.hpp"
#include "viz/visual_state.hpp"

namespace gv {

void apply(const Step& step, VisualState& state, FrontierKind frontier_kind);

} // namespace gv

#pragma once

#include "algo/trace.hpp"
#include "core/graph.hpp"
#include "viz/visual_state.hpp"

#include <cstddef>
#include <vector>

namespace gv {

class Player {
public:
    static constexpr std::size_t kKeyframeEvery = 16;
    static constexpr float kBaseInterval = 0.6f;

    void load(const Graph& g, Trace trace);
    void clear();
    bool loaded() const;
    const Trace& trace() const;
    const VisualState& state() const;

    std::size_t cursor() const;
    std::size_t size() const;
    bool at_end() const;
    bool at_start() const;

    bool playing() const;
    void play();
    void pause();
    void toggle();
    void step_forward();
    void step_back();
    void seek(std::size_t target);
    void reset();
    void finish();

    void set_speed(float s);
    float speed() const;
    void update(float dt);

private:
    void step_forward_internal();
    std::size_t align_group_boundary(std::size_t target) const;

    bool loaded_ = false;
    Trace trace_;
    VisualState state_;
    std::vector<VisualState> keyframes_;
    std::size_t cursor_ = 0;
    bool playing_ = false;
    float speed_ = 1.0f;
    float acc_ = 0.0f;
};

} // namespace gv

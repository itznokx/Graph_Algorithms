#include "viz/player.hpp"
#include "viz/apply.hpp"

#include <algorithm>

namespace gv {

void Player::load(const Graph& g, Trace trace) {
    trace_ = std::move(trace);
    state_.reset(g);
    keyframes_.clear();
    keyframes_.push_back(state_);
    cursor_ = 0;
    playing_ = false;
    acc_ = 0.0f;
    loaded_ = true;
}

void Player::clear() {
    loaded_ = false;
    trace_ = Trace{};
    state_ = VisualState{};
    keyframes_.clear();
    cursor_ = 0;
    playing_ = false;
    acc_ = 0.0f;
}

bool Player::loaded() const {
    return loaded_;
}

const Trace& Player::trace() const {
    return trace_;
}

const VisualState& Player::state() const {
    return state_;
}

std::size_t Player::cursor() const {
    return cursor_;
}

std::size_t Player::size() const {
    return trace_.steps.size();
}

bool Player::at_end() const {
    return cursor_ >= trace_.steps.size();
}

bool Player::at_start() const {
    return cursor_ == 0;
}

bool Player::playing() const {
    return playing_;
}

void Player::play() {
    if (!loaded_ || at_end()) {
        return;
    }
    playing_ = true;
}

void Player::pause() {
    playing_ = false;
}

void Player::toggle() {
    if (playing_) {
        pause();
    } else {
        play();
    }
}

void Player::step_forward_internal() {
    if (!loaded_ || at_end()) {
        return;
    }
    while (cursor_ < trace_.steps.size()) {
        const Step& s = trace_.steps[cursor_];
        apply(s, state_, trace_.frontier_kind);
        ++cursor_;
        if (cursor_ % kKeyframeEvery == 0) {
            std::size_t kf_idx = cursor_ / kKeyframeEvery;
            if (kf_idx == keyframes_.size()) {
                keyframes_.push_back(state_);
            }
        }
        if (!s.chain) {
            break;
        }
    }
}

void Player::step_forward() {
    acc_ = 0.0f;
    step_forward_internal();
}

std::size_t Player::align_group_boundary(std::size_t target) const {
    if (target >= trace_.steps.size()) {
        return trace_.steps.size();
    }
    std::size_t aligned = target;
    while (aligned > 0 && trace_.steps[aligned - 1].chain) {
        --aligned;
    }
    return aligned;
}

void Player::step_back() {
    if (!loaded_ || cursor_ == 0) {
        return;
    }
    acc_ = 0.0f;
    std::size_t prev = cursor_ - 1;
    while (prev > 0 && trace_.steps[prev - 1].chain) {
        --prev;
    }
    seek(prev);
}

void Player::seek(std::size_t target) {
    if (!loaded_) {
        return;
    }
    std::size_t aligned = align_group_boundary(target);
    std::size_t kf_idx = std::min(aligned / kKeyframeEvery, keyframes_.size() - 1);
    state_ = keyframes_[kf_idx];
    cursor_ = kf_idx * kKeyframeEvery;

    while (cursor_ < aligned) {
        apply(trace_.steps[cursor_], state_, trace_.frontier_kind);
        ++cursor_;
        if (cursor_ % kKeyframeEvery == 0) {
            std::size_t next_kf = cursor_ / kKeyframeEvery;
            if (next_kf == keyframes_.size()) {
                keyframes_.push_back(state_);
            }
        }
    }
}

void Player::reset() {
    playing_ = false;
    acc_ = 0.0f;
    seek(0);
}

void Player::finish() {
    playing_ = false;
    acc_ = 0.0f;
    seek(size());
}

void Player::set_speed(float s) {
    speed_ = std::clamp(s, 0.25f, 16.0f);
}

float Player::speed() const {
    return speed_;
}

void Player::update(float dt) {
    if (!loaded_ || !playing_ || at_end() || dt <= 0.0f) {
        return;
    }
    acc_ += dt * speed_;
    while (acc_ >= kBaseInterval && !at_end()) {
        step_forward_internal();
        acc_ -= kBaseInterval;
    }
    if (at_end()) {
        playing_ = false;
        acc_ = 0.0f;
    }
}

} // namespace gv

#pragma once

#include "core/ids.hpp"

#include <cstddef>
#include <utility>
#include <vector>

namespace gv {

// Heap Minimo indexado para algoritmos de caminhos minimos (Dijkstra / Desvio de Rota).
// Permite insercao, extracao do minimo e decrease_key em O(log V).
class HeapMinimo {
public:
    struct Item {
        double dist = kInf;
        NodeId node = kNoNode;
    };

    explicit HeapMinimo(std::size_t node_capacity = 0) {
        reset(node_capacity);
    }

    void reset(std::size_t node_capacity) {
        heap_.clear();
        pos_.assign(node_capacity, -1);
    }

    bool empty() const {
        return heap_.empty();
    }

    std::size_t size() const {
        return heap_.size();
    }

    bool contains(NodeId u) const {
        if (u < 0 || static_cast<std::size_t>(u) >= pos_.size()) {
            return false;
        }
        return pos_[static_cast<std::size_t>(u)] != -1;
    }

    Item top() const {
        return heap_.front();
    }

    void push(NodeId u, double dist) {
        if (u < 0) return;
        ensure_capacity(u);
        if (contains(u)) {
            decrease_key(u, dist);
            return;
        }
        int idx = static_cast<int>(heap_.size());
        heap_.push_back(Item{dist, u});
        pos_[static_cast<std::size_t>(u)] = idx;
        sift_up(idx);
    }

    void decrease_key(NodeId u, double new_dist) {
        if (u < 0) return;
        ensure_capacity(u);
        if (!contains(u)) {
            push(u, new_dist);
            return;
        }
        int idx = pos_[static_cast<std::size_t>(u)];
        if (new_dist < heap_[static_cast<std::size_t>(idx)].dist) {
            heap_[static_cast<std::size_t>(idx)].dist = new_dist;
            sift_up(idx);
        }
    }

    Item pop() {
        Item min_item = heap_.front();
        pos_[static_cast<std::size_t>(min_item.node)] = -1;

        if (heap_.size() > 1) {
            heap_.front() = heap_.back();
            pos_[static_cast<std::size_t>(heap_.front().node)] = 0;
            heap_.pop_back();
            sift_down(0);
        } else {
            heap_.pop_back();
        }
        return min_item;
    }

    const std::vector<Item>& items() const {
        return heap_;
    }

private:
    std::vector<Item> heap_;
    std::vector<int> pos_;

    static bool less(const Item& a, const Item& b) {
        if (a.dist != b.dist) {
            return a.dist < b.dist;
        }
        return a.node < b.node;
    }

    void ensure_capacity(NodeId u) {
        std::size_t idx = static_cast<std::size_t>(u);
        if (idx >= pos_.size()) {
            pos_.resize(idx + 1, -1);
        }
    }

    void swap_nodes(int i, int j) {
        std::swap(heap_[static_cast<std::size_t>(i)], heap_[static_cast<std::size_t>(j)]);
        pos_[static_cast<std::size_t>(heap_[static_cast<std::size_t>(i)].node)] = i;
        pos_[static_cast<std::size_t>(heap_[static_cast<std::size_t>(j)].node)] = j;
    }

    void sift_up(int idx) {
        while (idx > 0) {
            int parent = (idx - 1) / 2;
            if (less(heap_[static_cast<std::size_t>(idx)], heap_[static_cast<std::size_t>(parent)])) {
                swap_nodes(idx, parent);
                idx = parent;
            } else {
                break;
            }
        }
    }

    void sift_down(int idx) {
        int n = static_cast<int>(heap_.size());
        while (true) {
            int left = 2 * idx + 1;
            int right = 2 * idx + 2;
            int smallest = idx;

            if (left < n && less(heap_[static_cast<std::size_t>(left)], heap_[static_cast<std::size_t>(smallest)])) {
                smallest = left;
            }
            if (right < n && less(heap_[static_cast<std::size_t>(right)], heap_[static_cast<std::size_t>(smallest)])) {
                smallest = right;
            }
            if (smallest != idx) {
                swap_nodes(idx, smallest);
                idx = smallest;
            } else {
                break;
            }
        }
    }
};

} // namespace gv

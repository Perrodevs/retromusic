#pragma once
#include <algorithm>
#include <numeric>
#include <random>
#include <vector>
class TrackQueue {
    std::vector<int> original, order;
    int pos = 0;
    bool shuffled = false;
    std::mt19937 rng;
    void arrange(int current) {
        order = original;
        if (shuffled)
            std::shuffle(order.begin(), order.end(), rng);
        auto it = std::find(order.begin(), order.end(), current);
        pos = it == order.end() ? 0 : int(it - order.begin());
        if (shuffled && !order.empty()) {
            std::swap(order[0], order[pos]);
            pos = 0;
        }
    }

  public:
    explicit TrackQueue(unsigned seed) : rng(seed) {}
    void set(std::vector<int> items, int current) {
        original = std::move(items);
        arrange(current);
    }
    void shuffle(bool enabled, int current) {
        shuffled = enabled;
        arrange(current);
    }
    void append(int value) {
        original.push_back(value);
        order.push_back(value);
    }
    const std::vector<int> &sequence() const { return order; }
    int current() const { return order.empty() ? -1 : order[pos]; }
    int step(int direction, bool automatic, int repeat) {
        if (order.empty())
            return -1;
        if (automatic && repeat == 1)
            return current();
        int next = pos + direction;
        if (automatic && next >= int(order.size()) && repeat != 2)
            return -1;
        pos = (next + int(order.size())) % int(order.size());
        return current();
    }
};

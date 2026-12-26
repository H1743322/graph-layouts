#pragma once
#include <algorithm>
#include <cstddef>
#include <functional>
#include <limits>
#include <stdexcept>
#include <vector>

template <typename T, typename Compare = std::less<T>> class IndexedHeap {
  private:
    std::vector<T> heap_;
    static constexpr std::size_t missing = std::numeric_limits<std::size_t>::max();
    std::vector<std::size_t> indices_;
    Compare cmp_;

    void swap(std::size_t i, std::size_t j) {
        std::swap(heap_[i], heap_[j]);
        indices_[heap_[i].node] = i;
        indices_[heap_[j].node] = j;
    }

    void siftUp(std::size_t idx) {
        while (idx > 0) {
            const std::size_t parent = (idx - 1) / 2;
            if (!cmp_(heap_[parent], heap_[idx]))
                break;
            swap(idx, parent);
            idx = parent;
        }
    }

    void siftDown(std::size_t idx) {
        const std::size_t n = heap_.size();
        while (idx < n / 2) {
            std::size_t best = idx;
            const std::size_t l = 2 * idx + 1;
            const std::size_t r = l + 1;
            if (cmp_(heap_[best], heap_[l]))
                best = l;
            if (r < n && cmp_(heap_[best], heap_[r]))
                best = r;
            if (best == idx)
                break;
            swap(idx, best);
            idx = best;
        }
    }

  public:
    explicit IndexedHeap(std::size_t size) : indices_(size, missing) {}

    void push(const T& item) {
        auto& index = indices_.at(item.node);
        if (index != missing)
            throw std::invalid_argument("Node already in heap");

        const std::size_t idx = heap_.size();
        heap_.push_back(item);
        index = idx;
        siftUp(idx);
    }

    T pop() {
        if (heap_.empty())
            throw std::runtime_error("Heap is empty");
        T top = heap_.front();
        indices_[top.node] = missing;
        if (heap_.size() > 1) {
            heap_[0] = heap_.back();
            indices_[heap_[0].node] = 0;
        }
        heap_.pop_back();
        if (!heap_.empty())
            siftDown(0);
        return top;
    }

    void update(const T& item) {
        const std::size_t idx = indices_.at(item.node);
        if (idx == missing)
            throw std::out_of_range("Node not in heap");
        const bool priorityIncreased = cmp_(heap_[idx], item);
        heap_[idx] = item;
        if (priorityIncreased)
            siftUp(idx);
        else
            siftDown(idx);
    }

    const T& top() const {
        if (heap_.empty())
            throw std::runtime_error("Heap is empty");
        return heap_.front();
    }

    const T& get(std::size_t node) const {
        const std::size_t idx = indices_.at(node);
        if (idx == missing)
            throw std::out_of_range("Node not in heap");
        return heap_[idx];
    }

    bool empty() const noexcept { return heap_.empty(); }
};

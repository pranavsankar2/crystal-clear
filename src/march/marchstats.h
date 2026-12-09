#pragma once

#include <atomic>
#include <cstdint>

struct MarchStats {
    std::atomic<std::uint64_t> rays{0};
    std::atomic<std::uint64_t> steps{0};
    std::atomic<std::uint64_t> hits{0};

    void record(std::uint64_t stepCount, bool hit) {
        rays.fetch_add(1, std::memory_order_relaxed);
        steps.fetch_add(stepCount, std::memory_order_relaxed);
        if (hit) {
            hits.fetch_add(1, std::memory_order_relaxed);
        }
    }

    double averageSteps() const {
        std::uint64_t count = rays.load();
        return count == 0 ? 0.0 : static_cast<double>(steps.load()) / static_cast<double>(count);
    }
};

// Tests of core/parallel.h.
#include "test.h"

#include "core/parallel.h"

#include <atomic>
#include <chrono>
#include <cstddef>
#include <thread>
#include <vector>

using restta::parallel_for;

TEST("core: parallel_for runs every item once") {
    std::vector<int> done(100);
    parallel_for(done.size(), 4, [&](size_t i) { ++done[i]; });
    CHECK(done == std::vector<int>(100, 1));
}

// In the 32-bit program the stacks of this many threads do not fit, so the system refuses one, as it did in a long run
// (std::system_error, nobody caught it, the game was gone without a message).
TEST("core: parallel_for finishes when the system refuses a thread") {
    if constexpr (sizeof(void*) == 4) {
        constexpr size_t kItems = 5000;
        const std::thread::id caller = std::this_thread::get_id();
        std::atomic<bool> all_started{false};
        std::vector<int> done(kItems);
        parallel_for(kItems, kItems, [&](size_t i) {
            if (std::this_thread::get_id() == caller) all_started = true;
            while (!all_started) std::this_thread::sleep_for(std::chrono::milliseconds(1));
            ++done[i];
        });
        CHECK(done == std::vector<int>(kItems, 1));
    }
}

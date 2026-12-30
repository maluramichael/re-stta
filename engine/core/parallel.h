// Work split over the processor cores. The items must be independent and write to places of their own, then the result
// does not depend on which thread takes which item.
#pragma once

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <exception>
#include <thread>
#include <vector>

namespace restta {

// One per core, at most 8: beyond that the single thread that takes the results is what limits.
inline unsigned hardware_threads() {
    return std::clamp(std::thread::hardware_concurrency(), 1u, 8u);
}

// task(i) for i = 0 .. count - 1 on up to threads threads, the caller's among them; returns when all are done. task
// must not throw. ponytail: the helpers are started per call; keep them waiting between the calls if that start ever
// shows up. Thread is another type only in the test.
template <class Thread = std::thread, class Task>
void parallel_for(size_t count, unsigned threads, const Task& task) {
    std::atomic<size_t> next{0};
    const auto work = [&] {
        for (size_t i = next++; i < count; i = next++) task(i);
    };
    std::vector<Thread> helpers;
    helpers.reserve(std::min<size_t>(threads, count));
    try {
        for (size_t k = 1; k < std::min<size_t>(threads, count); ++k) helpers.emplace_back(work);
    } catch (const std::exception&) {  // NOLINT(bugprone-empty-catch)
        // The system refuses a thread now and then: the ones that started and the caller do the work.
    }
    work();
    for (Thread& t : helpers) t.join();
}

}  // namespace restta

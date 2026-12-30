// Tests of core/parallel.h.
#include "test.h"

#include "core/parallel.h"

#include <cstddef>
#include <system_error>
#include <thread>
#include <vector>

using restta::parallel_for;

namespace {

// The system refuses every start, as it did in a long run: nobody caught it, the game ended without a message.
struct RefusedThread : std::thread {
    template <class Work>
    explicit RefusedThread(const Work&) {
        throw std::system_error(std::make_error_code(std::errc::resource_unavailable_try_again));
    }
};

}  // namespace

TEST("core: parallel_for runs every item once") {
    std::vector<int> done(100);
    parallel_for(done.size(), 4, [&](size_t i) { ++done[i]; });
    CHECK(done == std::vector<int>(100, 1));
}

TEST("core: parallel_for finishes when the system refuses a thread") {
    std::vector<int> done(100);
    parallel_for<RefusedThread>(done.size(), 4, [&](size_t i) { ++done[i]; });
    CHECK(done == std::vector<int>(100, 1));
}

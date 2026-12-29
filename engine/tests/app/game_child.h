// The end of a game that a test started as its child. One that hangs is ended at the limit and named (RST-6673).
#pragma once

#include "platform/process.h"
#include "test.h"

#include <string>

inline int finish_game(restta::platform::ChildPipe& child) {
    constexpr int kLimitMs = 120000;
    const int code = child.finish(kLimitMs);
    if (code == restta::platform::ChildPipe::kTimedOut)
        test::fail(__FILE__, __LINE__, "the game did not end within " + std::to_string(kLimitMs) + " ms and was ended");
    return code;
}

// Das Log einer Probe einfangen: auf stderr soll davon nichts erscheinen.
#pragma once

#include "core/log.h"

namespace restta::test_app {

class QuietLog {
public:
    QuietLog() { log::set_echo(false); }
    ~QuietLog() { log::set_echo(true); }
    QuietLog(const QuietLog&) = delete;
    QuietLog& operator=(const QuietLog&) = delete;
    QuietLog(QuietLog&&) = delete;
    QuietLog& operator=(QuietLog&&) = delete;
};

}  // namespace restta::test_app

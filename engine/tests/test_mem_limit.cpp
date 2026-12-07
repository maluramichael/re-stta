// Die Speichergrenze (mem_limit.h, Handbuch 18) gilt für das Testprogramm selbst.
#ifdef _WIN32
#include "mem_limit.h"
#include "test.h"

#include <cstdint>
#include <cstdlib>

TEST("core: Speichergrenze gilt für den Testprozess") {
    const char* env = std::getenv(kTestMemoryEnv);
    const unsigned long long mb = env ? std::strtoull(env, nullptr, 10) : kTestMemoryDefaultMb;
    if (mb == 0) return;  // ausdrücklich abgeschaltet

    JOBOBJECT_EXTENDED_LIMIT_INFORMATION info = {};
    CHECK(QueryInformationJobObject(nullptr, JobObjectExtendedLimitInformation, &info, sizeof(info), nullptr) != 0);
    CHECK((info.BasicLimitInformation.LimitFlags & JOB_OBJECT_LIMIT_PROCESS_MEMORY) != 0);

    // Windows rundet ProcessMemoryLimit auf ganze Seiten ab (32-Bit-Build: aus 4096 MB wird 0xFFFFF000), darum eine
    // Seite Toleranz statt Gleichheit (gruntz 8095c16).
    const unsigned long long bytes = mb * 1024 * 1024;
    const unsigned long long want = bytes < SIZE_MAX ? bytes : SIZE_MAX;
    const unsigned long long got = info.ProcessMemoryLimit;
    CHECK(got <= want && want - got < 4096);
}
#endif

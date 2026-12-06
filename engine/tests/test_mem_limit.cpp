// Die Speichergrenze (mem_limit.h, Handbuch 18) gilt für das Testprogramm selbst.
#ifdef _WIN32
#include "test.h"

#include <windows.h>

#include <cstdlib>

TEST("core: Speichergrenze gilt für den Testprozess") {
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION info = {};
    CHECK(QueryInformationJobObject(nullptr, JobObjectExtendedLimitInformation, &info, sizeof(info), nullptr) != 0);
    const char* env = std::getenv("RESTTA_TEST_MEM_MB");
    const unsigned long long mb = env ? std::strtoull(env, nullptr, 10) : 4096;
    if (mb == 0) return;
    CHECK((info.BasicLimitInformation.LimitFlags & JOB_OBJECT_LIMIT_PROCESS_MEMORY) != 0);
    CHECK(info.ProcessMemoryLimit <= mb * 1024 * 1024);
}
#endif

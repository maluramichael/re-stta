// Tests ohne Spiel: Hook-Hilfen und überlauffeste Taktrechnung. Lauf: ctest oder build/Release/re_tests.exe
#include "re.h"
#include "../src/re/game/tsc.h"

#include <cstdio>

static int g_fail = 0;
#define CHECK(c)                                                  \
    do {                                                          \
        if (!(c)) {                                               \
            std::printf("FEHLER %s:%d: %s\n", __FILE__, __LINE__, #c); \
            ++g_fail;                                             \
        }                                                         \
    } while (0)

int main() {
    std::vector<uint8_t> b;
    CHECK(re::parse_hex("e8 9b 00 00 00", b) && b.size() == 5 && b[0] == 0xe8 && b[1] == 0x9b);
    CHECK(re::parse_hex("a1A0185b00c3", b) && b.size() == 6 && b[1] == 0xa0 && b[5] == 0xc3);
    CHECK(!re::parse_hex("e8 9", b));
    CHECK(!re::parse_hex("zz", b));

    CHECK(re::listed("all", "locale_load"));
    CHECK(re::listed("a,locale_load,b", "locale_load"));
    CHECK(!re::listed("locale_load_x", "locale_load"));
    CHECK(!re::listed("", "locale_load"));

    // Windows 10/11: QPC 10 MHz, 10 ms, TSC 3,39 GHz
    CHECK(re::tsc_rate(33'930'000, 10'000'000, 100'000) == 3'393'000'000u);
    // Windows XP mit TSC als QPC: Frequenz über 2^31 (hier stürzt das Original ab)
    CHECK(re::tsc_rate(32'000'000, 3'200'000'000ull, 32'000'000) == 3'200'000'000u);
    // PM-Timer (3,579545 MHz)
    uint32_t pm = re::tsc_rate(32'145'000, 3'579'545, 35'795);
    CHECK(pm > 3'214'000'000u && pm < 3'215'000'000u);
    // 5 GHz: begrenzt statt Überlauf
    CHECK(re::tsc_rate(50'000'000, 10'000'000, 100'000) == 0xFFFFFFFFu);
    // nicht messbar
    CHECK(re::tsc_rate(1, 10'000'000, 0) == 0);
    // Rest-Multiplikation läuft über, double-Zweig
    CHECK(re::tsc_rate(0xFFFFFFFFull, 0xFFFFFFFFFFull, 0x1FFFFFFFFull) == 0xFFFFFFFFu);

    std::printf(g_fail ? "%d Fehler\n" : "alle Tests ok\n", g_fail);
    return g_fail ? 1 : 0;
}

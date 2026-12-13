// grid_collect_in_range_497ac0 (#3989): eine volle Nachbarliste schreibt nichts mehr. Im Original landet der Treffer
// bei count == Grenze hinter dem Fenster, beim letzten Fenster hinter dem Puffer.
#include "check.h"

namespace {
uint32_t g_filter_on = 0, g_filter_mask = 0;  // Globals 0x5b4634 und 0x5b4638
#include "extract.h"
}  // namespace

int main() {
    uint8_t self[0x100] = {}, other[0x100] = {};
    at<float>(self, 0x88) = 1.0f;
    at<float>(other, 0xa4) = 1.0f;  // beide an derselben Stelle: in Reichweite
    void* list[4] = {};
    int cap = 2;
    int ctx[4] = {reinterpret_cast<int>(self), reinterpret_cast<int>(list), reinterpret_cast<int>(&cap), 0};
    for (int i = 0; i < 4; ++i) CHECK(grid_collect_in_range_497ac0(self, other, ctx) == 1);
    CHECK(ctx[3] == 2);
    CHECK(list[0] == other && list[1] == other);
    CHECK(list[2] == nullptr);
    return g_fail;
}

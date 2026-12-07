// Platzhalter der Vorbereitung von Welle 10 (Umsetzung w10-gefecht-test, Kopf von app/mission_harness.h).
#include "app/mission_harness.h"

namespace restta::app {

Result<FightReport> run_fight(const files::FileSystem& fs, const FightSetup& setup) {
    (void)fs;
    return Error{"run_fight: nicht umgesetzt (w10-gefecht-test), Level " + setup.level};
}

}  // namespace restta::app

// Installer der Engine (#5470, docs/installer.md): die Fälle von src/setup/test_patchcore.c (frisch, Update über den
// Hook-Nachbau und den Community-Patch, Deinstallation byte-gleich) und die Übernahme der Spielstände aus dem
// VirtualStore.
#include "test.h"

#include "app/front_end_host.h"
#include "core/files.h"

#include <string>

using restta::app::take_virtual_store_saves;

#ifdef _WIN32
extern "C" int patchcore_selftest(void);  // src/setup/test_patchcore.c

TEST("app: Installer der Engine (patchcore: frisch, Update, Deinstallation byte-gleich)") {
    CHECK_EQ(patchcore_selftest(), 0);
}
#endif

TEST("app: Installer der Engine, Spielstände aus dem VirtualStore einmalig übernommen") {
    const std::string root = test::temp_dir("virtualstore");
    if (root.size() < 4 || root[1] != ':') return;  // nur mit Laufwerksbuchstaben (Windows)
    const std::string game = "C:/Program Files (x86)/Spiel/";
    const std::string local = root + "local";
    const std::string user = root + "user/";
    restta::files::FileSystem setup(root);
    CHECK(setup.write_text("local/VirtualStore/Program Files (x86)/Spiel/platoons/inplay.plt", "zug"));
    CHECK(setup.write_text("local/VirtualStore/Program Files (x86)/Spiel/platoons/sg1.plt", "eins"));

    CHECK_EQ(take_virtual_store_saves(game, "", user), 0);
    CHECK_EQ(take_virtual_store_saves(game, local, user), 2);
    const restta::files::FileSystem taken(user);
    CHECK_EQ(taken.read_text("platoons/inplay.plt").value_or(""), std::string("zug"));
    CHECK_EQ(taken.read_text("platoons/sg1.plt").value_or(""), std::string("eins"));
    CHECK_EQ(take_virtual_store_saves(game, local, user), 0);  // platoons/ liegt schon da
}

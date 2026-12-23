// restta-launcher: the launcher of anvil ("Big Box", docs/launcher.md there) with the controls of restta_launcher.h.
// Play saves what was changed to restta.ini and starts restta.exe beside the program. Switches for runs without a
// mouse: -data, -ini, -set <id>=<value>, -save, -play, -install <zip>, -tab <page or number>, -shot <png>, -quit,
// -background, -size WxH, -scale N, and every start switch of the engine as a preset. Log: restta-launcher.log.
#ifdef _WIN32
#include <windows.h>

#include <cstdlib>
#endif

#include "re/log.h"
#include "restta_launcher.h"

#include <string>

#ifdef _WIN32
#pragma comment(linker,                                                                        \
                "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' " \
                "version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif

namespace {

int launch(int argc, char** argv) {
    std::string log;
    if (re::launcher::to_ansi(re::launcher::join_path(re::launcher::executable_dir(), "restta-launcher.log"), &log))
        re::log_open(log);
    re::launcher::ui::BoxView view(restta::launcher::theme());
    restta::launcher::Launcher launcher(restta::launcher::info(), view);
    const int code = re::launcher::ui::run(launcher, view, argc, argv);
    re::log_line("restta: end, exit code %d", code);
    return code;
}

}  // namespace

#ifdef _WIN32
// A window program: no console opens beside the launcher.
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    return launch(__argc, __argv);
}
#else
int main(int argc, char** argv) {
    return launch(argc, argv);
}
#endif

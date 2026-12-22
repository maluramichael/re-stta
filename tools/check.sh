#!/bin/sh
# Checks our own C++ code on macOS and Linux, the counterpart of tools/check.ps1 for the pre-push hook (RST-5734):
#   sh tools/check.sh          clang-format over all files, engine tests with AddressSanitizer (without game data)
#   sh tools/check.sh --fix    formats all files
# clang-tidy runs afterwards in tools/sauber.py --gate, which reads the compile_commands.json of this build. Only the
# CI has the lint of .clang-tidy, the leak check and everything 32-bit (src/, setup, launcher): tools/check.ps1.
# clang-format comes from PyPI (wheel of github.com/ssciwr) in the version Visual Studio 2022 ships: another one
# formats differently and the CI would reject the push.
set -eu
cd "$(dirname "$0")/.."
BUILD=.local/build-check/posix  # tools/sauber.py reads it too

setting() { sed -n "s/^\\\$$1 = \"\\([^\"]*\\)\".*/\\1/p" tools/check.ps1; }
folders=$(setting Folders)
extensions=$(setting Extensions)
if [ -z "$folders" ] || [ -z "$extensions" ]; then echo "check.sh: \$Folders or \$Extensions missing in tools/check.ps1" >&2; exit 1; fi

format() {
  git ls-files --cached --others --exclude-standard | grep -E "^($folders)/.*\\.($extensions)\$" |
    while read -r f; do if [ -f "$f" ]; then printf '%s\n' "$f"; fi; done |
    xargs uvx --from clang-format==19.1.5 clang-format "$@"
}

if [ "${1:-}" = "--fix" ]; then
  format -i
  format -i  # trailing comments only settle in the second pass, as in check.ps1
  exit 0
fi

echo "== check: format"
format --dry-run --Werror || { echo "check.sh: format differs, run: sh tools/check.sh --fix" >&2; exit 1; }

echo "== check: asan"
sanitize="-fsanitize=address -fno-omit-frame-pointer"
cmake -S . -B "$BUILD" -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  "-DCMAKE_C_FLAGS=$sanitize" "-DCMAKE_CXX_FLAGS=$sanitize" > /dev/null
nice cmake --build "$BUILD" -j "$(getconf _NPROCESSORS_ONLN)" --target restta_tests
# Without RESTTA_DATA the cases that need game data are skipped, as in the hook on Windows.
unset RESTTA_DATA ASAN_OPTIONS
log="$BUILD/tests.log"
if ! RESTTA_BACKGROUND=1 SDL_AUDIODRIVER=dummy "$BUILD/restta_tests" > "$log" 2>&1 < /dev/null; then
  tail -n 60 "$log"
  echo "check.sh: tests failed, whole output in $log" >&2
  exit 1
fi
tail -n 2 "$log"
echo "check: all good (format, asan)"

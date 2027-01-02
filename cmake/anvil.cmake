# Gemeinsamer Code der Nachbauten: anvil (https://github.com/maluramichael/anvil), immer auf einem festen Tag, nie auf
# master. Genutzt werden anvil::launcher_ui (restta-launcher) und die Header aus anvil::core (Skalierung, Hintergrundmodus, Zeitleiste, Menü, Speichergrenze und
# Leckprüfung der Tests). Tag anheben: uv run --no-project python -I tools/anvil_bump.py --to latest --cmd "<Bau und
# Tests>". Lokal gegen einen Checkout: -DFETCHCONTENT_SOURCE_DIR_ANVIL=<pfad>.
# Eingebunden aus der Wurzel und aus engine/ (auch direkt mit cmake -S engine baubar), je nach den eigenen
# Compiler-Einstellungen, damit anvil dieselbe Laufzeit bekommt.
if(NOT TARGET anvil::core)
  include(FetchContent)
  FetchContent_Declare(anvil GIT_REPOSITORY https://github.com/maluramichael/anvil.git GIT_TAG v0.56.0)
  set(ANVIL_BUILD_TESTS OFF)
  if(NOT WIN32)
    set(ANVIL_SDL ON)  # window (engine/platform/sdl2.cpp) and sound (audio.cpp) of the SDL platform
  endif()
  FetchContent_MakeAvailable(anvil)
endif()

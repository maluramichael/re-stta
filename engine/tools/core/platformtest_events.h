// Part of restta_platformtest on macOS and Linux: the way of an input from SDL through anvil to the events of the
// engine, with SDL events fed into a hidden window (RST-7955). Windows checks its window messages in platformtest.cpp.
#pragma once

#include "core/log.h"
#include "platform/platform.h"
#include "tools/tool_window.h"

#include <SDL.h>

#include <algorithm>
#include <functional>
#include <vector>

namespace restta::tools {

using Check = std::function<void(bool pass, const char* what)>;

inline void push_key(SDL_Scancode scancode, SDL_Keycode sym, Uint32 type, int modifiers = KMOD_NONE) {
    SDL_Event e = {};
    e.type = type;
    e.key.keysym.scancode = scancode;
    e.key.keysym.sym = sym;
    e.key.keysym.mod = static_cast<Uint16>(modifiers);
    SDL_PushEvent(&e);
}

inline void push_motion(int dx, int dy) {
    SDL_Event e = {};
    e.type = SDL_MOUSEMOTION;
    e.motion.x = 100;
    e.motion.y = 50;
    e.motion.xrel = dx;
    e.motion.yrel = dy;
    SDL_PushEvent(&e);
}

inline void push_button(Uint32 type) {
    SDL_Event e = {};
    e.type = type;
    e.button.button = SDL_BUTTON_RIGHT;
    SDL_PushEvent(&e);
}

inline void push_wheel(int notches) {
    SDL_Event e = {};
    e.type = SDL_MOUSEWHEEL;
    e.wheel.y = notches;
#if SDL_VERSION_ATLEAST(2, 0, 18)
    e.wheel.preciseY = static_cast<float>(notches);
#endif
    SDL_PushEvent(&e);
}

// What the system sends is what the game gets, in the same order. Keys by position: the key right of L types an
// umlaut on a German keyboard and stays Semicolon. Without typed text: SDL_PushEvent of sdl2-compat crashes on it.
inline void check_event_order(const Check& check, platform::Window& w) {
    using Type = platform::EventType;
    push_key(SDL_SCANCODE_SEMICOLON, 0xF6, SDL_KEYDOWN);
    push_motion(3, -2);
    push_key(SDL_SCANCODE_RCTRL, SDLK_RCTRL, SDL_KEYDOWN);
    push_button(SDL_MOUSEBUTTONDOWN);
    push_key(SDL_SCANCODE_SEMICOLON, 0xF6, SDL_KEYUP);
    push_button(SDL_MOUSEBUTTONUP);
    push_wheel(-2);
    w.pump();
    const std::vector<platform::Event> e = drain(w);
    const std::vector<Type> want = {Type::KeyDown,   Type::MouseMove, Type::MouseDelta, Type::KeyDown,
                                    Type::MouseDown, Type::KeyUp,     Type::MouseUp,    Type::MouseWheel};
    const bool same = std::equal(e.begin(), e.end(), want.begin(), want.end(),
                                 [](const platform::Event& got, Type type) { return got.type == type; });
    check(same, "Ereignisse: alle da, in der Reihenfolge des Systems");
    if (!same) {
        for (const platform::Event& got : e) log::info("  Ereignis %d", static_cast<int>(got.type));
        return;
    }
    check(e[0].key == platform::Key::Semicolon && e[3].key == platform::Key::RightCtrl, "Tasten nach ihrer Lage");
    check(e[2].dx == 3 && e[2].dy == -2, "Rohbewegung wie gemeldet");
    check(e[4].button == platform::MouseRight && e[6].button == platform::MouseRight, "rechte Maustaste");
    check(e[7].wheel == -2, "Mausrad: zwei Rasten");
    check(w.input().down(platform::Key::RightCtrl) && !w.input().down(platform::Key::Semicolon), "gehaltene Tasten");
}

inline void check_alt_enter(const Check& check, platform::Window& w) {
    push_key(SDL_SCANCODE_RETURN, SDLK_RETURN, SDL_KEYDOWN, KMOD_LALT);
    push_key(SDL_SCANCODE_RETURN, SDLK_RETURN, SDL_KEYUP);
    w.pump();
    const std::vector<platform::Event> e = drain(w);
    check(e.size() == 1 && e[0].type == platform::EventType::DisplayToggle, "Alt+Enter: genau ein DisplayToggle");
}

inline void check_focus_and_quit(const Check& check, platform::Window& w) {
    SDL_Event lost = {};
    lost.type = SDL_WINDOWEVENT;
    lost.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    SDL_PushEvent(&lost);
    w.pump();
    check(!w.input().down(platform::Key::RightCtrl), "Fokus weg: nichts bleibt gehalten");
    drain(w);
    SDL_Event quit = {};
    quit.type = SDL_QUIT;
    SDL_PushEvent(&quit);
    const bool open = w.pump();
    const std::vector<platform::Event> e = drain(w);
    check(!open && e.size() == 1 && e[0].type == platform::EventType::Quit, "Schließen: ein Quit");
    check(!w.pump() && drain(w).empty(), "nach Quit bleibt es dabei");
}

inline void check_events(const Check& check) {
    platform::WindowConfig wc;
    wc.title = "restta ereignisprobe";
    wc.width = 800;
    wc.height = 600;
    wc.visible = false;
    platform::Window w;
    const bool opened = w.open(wc);
    check(opened, "Ereignisprobe: unsichtbares Fenster öffnen");
    if (!opened) return;
    w.pump();
    drain(w);
    int width = 0, height = 0;
    w.size(width, height);
    check(width == 800 && height == 600, "unsichtbares Fenster: genau die verlangten Pixel");
    check_event_order(check, w);
    check_alt_enter(check, w);
    check_focus_and_quit(check, w);
}

}  // namespace restta::tools

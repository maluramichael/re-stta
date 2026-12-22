// SDL2-Backend für Linux und macOS: Fenster, OpenGL-2.1-Kontext, Eingabe-Ereignisse, Rohbewegung, Cursormodus,
// Fenstermodi, Alt+Enter, Mausfang, Bildschirmmodi, Ton, Einstieg main. Regeln wie win32.cpp (Handbuch 7, 8, 18);
// geprüft auf macOS (Apple Silicon, arm64, #3329); Linux nur übersetzt.
// Wird nur außerhalb von Windows gebaut (engine/CMakeLists.txt). Zeit und Dateien kommen aus posix.cpp.
#include "platform/platform.h"

#include "core/log.h"
#include "platform/gl.h"
#include "re/background.h"
#include "re/sdl/audio_output.h"
#include "re/sdl/window.h"

#define SDL_MAIN_HANDLED
#include <SDL.h>

#include <algorithm>
#include <deque>
#include <memory>
#include <tuple>

namespace restta::platform {
namespace {

// SDL-Scancodes (USB HID) auf die Tastencodes der Engine (PC-Scancodes wie DirectInput, siehe platform.h).
Key key_from_scancode(SDL_Scancode sc) {
    if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z) {
        static const Key letters[26] = {Key::A, Key::B, Key::C, Key::D, Key::E, Key::F, Key::G, Key::H, Key::I,
                                        Key::J, Key::K, Key::L, Key::M, Key::N, Key::O, Key::P, Key::Q, Key::R,
                                        Key::S, Key::T, Key::U, Key::V, Key::W, Key::X, Key::Y, Key::Z};
        return letters[sc - SDL_SCANCODE_A];
    }
    if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_0) {
        return static_cast<Key>(static_cast<int>(Key::D1) + (sc - SDL_SCANCODE_1));  // 1..9, 0 liegen hintereinander
    }
    if (sc >= SDL_SCANCODE_F1 && sc <= SDL_SCANCODE_F10) {
        return static_cast<Key>(static_cast<int>(Key::F1) + (sc - SDL_SCANCODE_F1));
    }
    switch (sc) {
        case SDL_SCANCODE_RETURN:
            return Key::Enter;
        case SDL_SCANCODE_ESCAPE:
            return Key::Escape;
        case SDL_SCANCODE_BACKSPACE:
            return Key::Backspace;
        case SDL_SCANCODE_TAB:
            return Key::Tab;
        case SDL_SCANCODE_SPACE:
            return Key::Space;
        case SDL_SCANCODE_MINUS:
            return Key::Minus;
        case SDL_SCANCODE_EQUALS:
            return Key::Equals;
        case SDL_SCANCODE_LEFTBRACKET:
            return Key::LeftBracket;
        case SDL_SCANCODE_RIGHTBRACKET:
            return Key::RightBracket;
        case SDL_SCANCODE_BACKSLASH:
            return Key::Backslash;
        case SDL_SCANCODE_NONUSHASH:
            return Key::Backslash;
        case SDL_SCANCODE_SEMICOLON:
            return Key::Semicolon;
        case SDL_SCANCODE_APOSTROPHE:
            return Key::Apostrophe;
        case SDL_SCANCODE_GRAVE:
            return Key::Grave;
        case SDL_SCANCODE_COMMA:
            return Key::Comma;
        case SDL_SCANCODE_PERIOD:
            return Key::Period;
        case SDL_SCANCODE_SLASH:
            return Key::Slash;
        case SDL_SCANCODE_CAPSLOCK:
            return Key::CapsLock;
        case SDL_SCANCODE_F11:
            return Key::F11;
        case SDL_SCANCODE_F12:
            return Key::F12;
        case SDL_SCANCODE_PRINTSCREEN:
            return Key::PrintScreen;
        case SDL_SCANCODE_SCROLLLOCK:
            return Key::ScrollLock;
        case SDL_SCANCODE_PAUSE:
            return Key::Pause;
        case SDL_SCANCODE_INSERT:
            return Key::Insert;
        case SDL_SCANCODE_HOME:
            return Key::Home;
        case SDL_SCANCODE_PAGEUP:
            return Key::PageUp;
        case SDL_SCANCODE_DELETE:
            return Key::Delete;
        case SDL_SCANCODE_END:
            return Key::End;
        case SDL_SCANCODE_PAGEDOWN:
            return Key::PageDown;
        case SDL_SCANCODE_RIGHT:
            return Key::Right;
        case SDL_SCANCODE_LEFT:
            return Key::Left;
        case SDL_SCANCODE_DOWN:
            return Key::Down;
        case SDL_SCANCODE_UP:
            return Key::Up;
        case SDL_SCANCODE_NUMLOCKCLEAR:
            return Key::NumLock;
        case SDL_SCANCODE_KP_DIVIDE:
            return Key::KpDivide;
        case SDL_SCANCODE_KP_MULTIPLY:
            return Key::KpMultiply;
        case SDL_SCANCODE_KP_MINUS:
            return Key::KpMinus;
        case SDL_SCANCODE_KP_PLUS:
            return Key::KpPlus;
        case SDL_SCANCODE_KP_ENTER:
            return Key::KpEnter;
        case SDL_SCANCODE_KP_1:
            return Key::Kp1;
        case SDL_SCANCODE_KP_2:
            return Key::Kp2;
        case SDL_SCANCODE_KP_3:
            return Key::Kp3;
        case SDL_SCANCODE_KP_4:
            return Key::Kp4;
        case SDL_SCANCODE_KP_5:
            return Key::Kp5;
        case SDL_SCANCODE_KP_6:
            return Key::Kp6;
        case SDL_SCANCODE_KP_7:
            return Key::Kp7;
        case SDL_SCANCODE_KP_8:
            return Key::Kp8;
        case SDL_SCANCODE_KP_9:
            return Key::Kp9;
        case SDL_SCANCODE_KP_0:
            return Key::Kp0;
        case SDL_SCANCODE_KP_PERIOD:
            return Key::KpPeriod;
        case SDL_SCANCODE_NONUSBACKSLASH:
            return Key::NonUsBackslash;
        case SDL_SCANCODE_APPLICATION:
            return Key::Menu;
        case SDL_SCANCODE_LCTRL:
            return Key::LeftCtrl;
        case SDL_SCANCODE_LSHIFT:
            return Key::LeftShift;
        case SDL_SCANCODE_LALT:
            return Key::LeftAlt;
        case SDL_SCANCODE_LGUI:
            return Key::LeftSuper;
        case SDL_SCANCODE_RCTRL:
            return Key::RightCtrl;
        case SDL_SCANCODE_RSHIFT:
            return Key::RightShift;
        case SDL_SCANCODE_RALT:
            return Key::RightAlt;
        case SDL_SCANCODE_RGUI:
            return Key::RightSuper;
        default:
            return Key::Unknown;
    }
}

uint8_t button_bit(Uint8 b) {
    switch (b) {
        case SDL_BUTTON_LEFT:
            return MouseLeft;
        case SDL_BUTTON_RIGHT:
            return MouseRight;
        case SDL_BUTTON_MIDDLE:
            return MouseMiddle;
        default:
            return 0;
    }
}

// Nächster Codepoint aus UTF-8; rückt p weiter. Ungültige Bytes werden einzeln übersprungen (Ergebnis 0).
uint32_t next_utf8(const char*& p) {
    const auto c = static_cast<unsigned char>(*p++);
    int extra = c < 0x80 ? 0 : (c >> 5) == 6 ? 1 : (c >> 4) == 14 ? 2 : (c >> 3) == 30 ? 3 : -1;
    if (extra < 0) return 0;
    uint32_t cp = extra == 0 ? c : c & (0x3F >> extra);
    for (int i = 0; i < extra; ++i) {
        const auto n = static_cast<unsigned char>(*p);
        if ((n & 0xC0) != 0x80) return 0;
        cp = (cp << 6) | (n & 0x3F);
        ++p;
    }
    return cp;
}

constexpr const char* kBackgroundEnv = "RESTTA_BACKGROUND";
bool g_sdl_video = false;

// Starts the video part of SDL once (window and mode list need it). background: macOS registers the process without a
// Dock icon and never brings it to the front; SDL reads the hint only at the first video init.
bool init_video(bool background) {
    if (g_sdl_video) return true;
    if (background) SDL_SetHint(SDL_HINT_MAC_BACKGROUND_APP, "1");
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
        log::error("SDL_Init(VIDEO): %s", SDL_GetError());
        return false;
    }
    g_sdl_video = true;
    return true;
}

}  // namespace

struct Window::Impl {
    SDL_Window* window = nullptr;
    SDL_GLContext context = nullptr;
    bool quit = false;
    WindowMode mode = WindowMode::Windowed;
    SDL_Scancode swallowed_enter = SDL_SCANCODE_UNKNOWN;  // Enter von Alt+Enter kommt nicht an
    bool clipped = false;                                 // set_mouse_clip hat gefangen
    std::deque<Event> events;
    InputState input;
    WindowConfig config;
    CursorMode cursor_mode = CursorMode::Normal;
    bool grab = false;  // Ersatz für Captured ohne relative Maus: SDL_SetWindowGrab gesetzt

    void push(const Event& e) {
        apply_event(input, e);
        events.push_back(e);
    }

    void release_mouse_clip() {
        if (!window || !clipped) return;
#if SDL_VERSION_ATLEAST(2, 0, 18)
        SDL_SetWindowMouseRect(window, nullptr);
#else
        if (!grab) SDL_SetWindowGrab(window, SDL_FALSE);
#endif
        clipped = false;
    }

    // Cursormodus auf SDL abbilden. Captured: relative Maus (Zeiger versteckt und im Fenster gehalten, xrel/yrel
    // laufen am Rand weiter). Fokuswechsel behandelt SDL selbst: ohne Fokus gibt es die Maus frei, mit Fokus nimmt
    // es sie wieder (laut SDL-Doku, hier nicht ausprobiert).
    void apply_cursor_mode() {
        if (!window) return;
        const bool captured = cursor_mode == CursorMode::Captured;
        if (SDL_SetRelativeMouseMode(captured ? SDL_TRUE : SDL_FALSE) != 0 && captured) {
            // Manche Systeme können keine relative Maus: dann Zeiger nur festhalten; xrel/yrel enden dort am Rand.
            log::warn("Captured: SDL_SetRelativeMouseMode: %s, Ersatz SDL_SetWindowGrab", SDL_GetError());
            SDL_SetWindowGrab(window, SDL_TRUE);
            grab = true;
        } else if (grab && !captured) {
            SDL_SetWindowGrab(window, SDL_FALSE);
            grab = false;
        }
        // Hidden: SDL_ShowCursor gilt für alle Fenster des Programms, sichtbar bleibt der Zeiger außerhalb.
        SDL_ShowCursor(cursor_mode == CursorMode::Normal ? SDL_ENABLE : SDL_DISABLE);
    }
};

Window::Window() : impl_(std::make_unique<Impl>()) {}
Window::~Window() {
    close();
}

bool Window::open(const WindowConfig& config) {
    close();
    Impl& w = *impl_;
    const CursorMode mode = w.cursor_mode;  // ein vor open gesetzter Modus gilt weiter
    w = Impl{};
    w.config = config;
    w.cursor_mode = mode;
    // Background run: never shown. The showcase (placed) also takes no focus, but is there to be seen.
    const bool background =
        re::background_mode(kBackgroundEnv) || !config.visible || (!config.activate && !config.placed);
    if (!init_video(background)) return false;
    // OpenGL 2.1 (Kompatibilität); macOS liefert ohne Core-Profil genau den Legacy-Kontext 2.1.
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | (background ? SDL_WINDOW_HIDDEN : SDL_WINDOW_SHOWN);
    w.window = SDL_CreateWindow(config.title ? config.title : "", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                config.width, config.height, flags);
    if (!w.window) {
        log::error("SDL_CreateWindow: %s", SDL_GetError());
        return false;
    }
    w.context = SDL_GL_CreateContext(w.window);
    if (!w.context) {
        log::error("SDL_GL_CreateContext: %s", SDL_GetError());
        close();
        return false;
    }
    if (config.fullscreen) set_window_mode(WindowMode::Fullscreen);
    if (!background && config.activate) SDL_RaiseWindow(w.window);
    SDL_StartTextInput();
    // Rohbewegung braucht unter SDL keine Anmeldung: jedes SDL_MOUSEMOTION trägt xrel/yrel.
    log::info("Rohbewegung: bereit, SDL_MOUSEMOTION xrel/yrel");
    w.apply_cursor_mode();
    return true;
}

void Window::close() {
    Impl& w = *impl_;
    if (w.window && w.cursor_mode != CursorMode::Normal) {
        SDL_SetRelativeMouseMode(SDL_FALSE);
        if (w.grab) SDL_SetWindowGrab(w.window, SDL_FALSE);
        SDL_ShowCursor(SDL_ENABLE);
    }
    w.release_mouse_clip();
    w.grab = false;
    if (w.context) SDL_GL_DeleteContext(w.context);
    if (w.window) SDL_DestroyWindow(w.window);
    w.context = nullptr;
    w.window = nullptr;
}

bool Window::is_open() const {
    return impl_->window != nullptr;
}

bool Window::pump() {
    Impl& w = *impl_;
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        Event e;
        switch (ev.type) {
            case SDL_QUIT:
                e.type = EventType::Quit;
                w.quit = true;
                w.push(e);
                break;
            case SDL_KEYDOWN:
            case SDL_KEYUP:
                e.type = ev.type == SDL_KEYDOWN ? EventType::KeyDown : EventType::KeyUp;
                e.key = key_from_scancode(ev.key.keysym.scancode);
                e.repeat = ev.key.repeat != 0;
                // Alt+Enter: einmal je Druck umschalten, das Enter kommt nicht an; im Hintergrund ohne Wirkung.
                if (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_RETURN && (ev.key.keysym.mod & KMOD_ALT)) {
                    if (!e.repeat && w.config.activate) {
                        Event t;
                        t.type = EventType::DisplayToggle;
                        w.push(t);
                    }
                    w.swallowed_enter = ev.key.keysym.scancode;
                    break;
                }
                if (w.swallowed_enter != SDL_SCANCODE_UNKNOWN && ev.key.keysym.scancode == w.swallowed_enter) {
                    if (ev.type == SDL_KEYUP) w.swallowed_enter = SDL_SCANCODE_UNKNOWN;
                    if (ev.type == SDL_KEYUP || e.repeat) break;
                    w.swallowed_enter = SDL_SCANCODE_UNKNOWN;
                }
                w.push(e);
                break;
            case SDL_TEXTINPUT: {
                const char* p = ev.text.text;
                while (*p) {
                    const uint32_t cp = next_utf8(p);
                    if (cp < 0x20 || cp == 0x7F) continue;
                    Event t;
                    t.type = EventType::Text;
                    t.codepoint = cp;
                    w.push(t);
                }
                break;
            }
            case SDL_MOUSEMOTION:
                e.type = EventType::MouseMove;
                e.x = ev.motion.x;
                e.y = ev.motion.y;
                w.push(e);
                // Rohbewegung: in Captured (relative Maus) ungebremst auch am Rand; sonst die Bewegung des Zeigers in
                // Pixeln, die am Bildrand stehen bleibt (Unterschied zu Win32 mit Raw Input, siehe Bericht
                // w2-plattform).
                if (ev.motion.xrel || ev.motion.yrel) {
                    Event d;
                    d.type = EventType::MouseDelta;
                    d.dx = ev.motion.xrel;
                    d.dy = ev.motion.yrel;
                    w.push(d);
                }
                break;
            case SDL_MOUSEBUTTONDOWN:
            case SDL_MOUSEBUTTONUP:
                e.type = ev.type == SDL_MOUSEBUTTONDOWN ? EventType::MouseDown : EventType::MouseUp;
                e.x = ev.button.x;
                e.y = ev.button.y;
                e.button = button_bit(ev.button.button);
                if (e.button) w.push(e);
                break;
            case SDL_MOUSEWHEEL:
                e.type = EventType::MouseWheel;
                e.wheel = ev.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -ev.wheel.y : ev.wheel.y;
                e.x = w.input.mouse_x;
                e.y = w.input.mouse_y;
                if (e.wheel) w.push(e);
                break;
            case SDL_WINDOWEVENT:
                if (ev.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
                    e.type = EventType::FocusGained;
                    w.push(e);
                } else if (ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST ||
                           ev.window.event == SDL_WINDOWEVENT_MINIMIZED) {
                    w.release_mouse_clip();
                    w.swallowed_enter = SDL_SCANCODE_UNKNOWN;
                    e.type = EventType::FocusLost;
                    w.push(e);
                } else if (ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                    e.type = EventType::Resized;
                    SDL_GL_GetDrawableSize(w.window, &e.x, &e.y);
                    w.push(e);
                }
                break;
            default:
                break;
        }
    }
    return !w.quit;
}

bool Window::poll_event(Event& out) {
    if (impl_->events.empty()) return false;
    out = impl_->events.front();
    impl_->events.pop_front();
    return true;
}

const InputState& Window::input() const {
    return impl_->input;
}
void Window::swap() {
    SDL_GL_SwapWindow(impl_->window);
}
void Window::set_vsync(bool on) {
    SDL_GL_SetSwapInterval(on ? 1 : 0);
}

bool Window::set_fullscreen(bool on) {
    set_window_mode(on ? WindowMode::Fullscreen : WindowMode::Windowed);
    return on == fullscreen();
}

bool Window::fullscreen() const {
    return impl_->mode != WindowMode::Windowed;
}

// Randlos ist SDL_WINDOW_FULLSCREEN_DESKTOP, exklusiv der nächste Modus nach Größe (SDL_GetClosestDisplayMode) mit
// Rückfall auf randlos. Zurück ins Fenster stellt SDL die vorige Lage und Größe selbst her.
bool Window::set_window_mode(WindowMode mode) {
    Impl& w = *impl_;
    if (!w.window || mode == w.mode) return false;
    if (mode != WindowMode::Windowed && !w.config.activate) {
        log::info("Vollbild: im Hintergrundmodus nie");
        return false;
    }
    if (w.mode != WindowMode::Windowed && SDL_SetWindowFullscreen(w.window, 0) != 0) {
        log::warn("Vollbild: %s", SDL_GetError());
        return false;
    }
    w.mode = WindowMode::Windowed;
    if (mode == WindowMode::Fullscreen) {
        SDL_DisplayMode wanted = {}, found = {};
        wanted.w = w.config.width;
        wanted.h = w.config.height;
        const int display = std::max(SDL_GetWindowDisplayIndex(w.window), 0);
        if (SDL_GetClosestDisplayMode(display, &wanted, &found) && SDL_SetWindowDisplayMode(w.window, &found) == 0 &&
            SDL_SetWindowFullscreen(w.window, SDL_WINDOW_FULLSCREEN) == 0) {
            w.mode = mode;
            return true;
        }
        log::warn("Vollbild: %s, randlos", SDL_GetError());
        mode = WindowMode::Borderless;
    }
    if (mode == WindowMode::Borderless) {
        if (SDL_SetWindowFullscreen(w.window, SDL_WINDOW_FULLSCREEN_DESKTOP) != 0) {
            log::warn("Vollbild: %s", SDL_GetError());
            return false;
        }
        w.mode = mode;
    }
    return true;
}

WindowMode Window::window_mode() const {
    return impl_->mode;
}

// Nur mit Fokus. Ab SDL 2.0.18 auf das Rechteck, davor nur auf das ganze Fenster.
void Window::set_mouse_clip(const int* rect) {
    Impl& w = *impl_;
    if (!w.window || !rect || !(SDL_GetWindowFlags(w.window) & SDL_WINDOW_INPUT_FOCUS)) {
        w.release_mouse_clip();
        return;
    }
#if SDL_VERSION_ATLEAST(2, 0, 18)
    const SDL_Rect r = {rect[0], rect[1], rect[2], rect[3]};
    SDL_SetWindowMouseRect(w.window, &r);
#else
    SDL_SetWindowGrab(w.window, SDL_TRUE);
#endif
    w.clipped = true;
}

void Window::size(int& width, int& height) const {
    width = height = 0;
    if (impl_->window) SDL_GL_GetDrawableSize(impl_->window, &width, &height);
}

// main_window_center 0x403a20 über SDL: SDL legt das Fenster mittig auf seinen Bildschirm (ohne Fokuswechsel).
bool Window::center() {
    Impl& w = *impl_;
    if (!w.window || w.mode != WindowMode::Windowed) return false;
    SDL_SetWindowPosition(w.window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    int x = 0, y = 0, cx = 0, cy = 0;
    SDL_GetWindowPosition(w.window, &x, &y);
    SDL_GetWindowSize(w.window, &cx, &cy);
    log::info("Fenster zentriert: %d,%d (%dx%d)", x, y, cx, cy);
    return true;
}

GlInfo Window::gl_info() const {
    auto str = [](GLenum name) {
        const auto* s = reinterpret_cast<const char*>(glGetString(name));
        return std::string(s ? s : "");
    };
    return {str(GL_VENDOR), str(GL_RENDERER), str(GL_VERSION)};
}

void Window::set_cursor_mode(CursorMode mode) {
    Impl& w = *impl_;
    if (mode == w.cursor_mode) return;
    w.cursor_mode = mode;
    w.apply_cursor_mode();
}

CursorMode Window::cursor_mode() const {
    return impl_->cursor_mode;
}

// Modi des ersten Bildschirms (Index 0) über SDL_GetNumDisplayModes/SDL_GetDisplayMode, ohne doppelte, sortiert
// nach Breite, Höhe, Farbtiefe, Hz (platform.h). Farbtiefe: Formate mit 4 Byte je Pixel zählen als 32 Bit wie unter
// Windows (SDL meldet für XRGB8888 nur 24 belegte Bits).
std::vector<DisplayMode> display_modes() {
    std::vector<DisplayMode> out;
    if (!init_video(re::background_mode(kBackgroundEnv))) return out;
    const int n = SDL_GetNumDisplayModes(0);
    if (n < 0) {
        log::warn("SDL_GetNumDisplayModes: %s", SDL_GetError());
        return out;
    }
    for (int i = 0; i < n; ++i) {
        SDL_DisplayMode sm = {};
        if (SDL_GetDisplayMode(0, i, &sm) != 0) continue;
        DisplayMode m;
        m.width = sm.w;
        m.height = sm.h;
        m.bits = SDL_BYTESPERPIXEL(sm.format) == 4 ? 32 : static_cast<int>(SDL_BITSPERPIXEL(sm.format));
        m.hz = sm.refresh_rate > 0 ? sm.refresh_rate : 0;
        out.push_back(m);
    }
    auto key = [](const DisplayMode& m) { return std::make_tuple(m.width, m.height, m.bits, m.hz); };
    std::sort(out.begin(), out.end(), [&](const DisplayMode& a, const DisplayMode& b) { return key(a) < key(b); });
    out.erase(std::unique(out.begin(), out.end(),
                          [&](const DisplayMode& a, const DisplayMode& b) { return key(a) == key(b); }),
              out.end());
    return out;
}

void* gl_proc(const char* name) {
    return SDL_GL_GetProcAddress(name);
}

int fitting_scale(int src_w, int src_h) {
    return re::sdl::Window::fitting_scale(src_w, src_h, kBackgroundEnv);
}

// ---------------------------------------------------------------- Ton

// Ausgabe über anvil::sdl (re::sdl::AudioOutput, Handbuch 27): fester Takt ohne SDL-Umwandlung, Stereo. Ohne Gerät und
// im Hintergrundmodus (RESTTA_BACKGROUND) rendert ein Thread im Takt der Uhr weiter, der Mischer läuft also wie mit
// Ausgabe.
struct AudioDevice::Impl {
    std::unique_ptr<re::sdl::AudioOutput> output;
    AudioSpec spec;
};

AudioDevice::AudioDevice() : impl_(std::make_unique<Impl>()) {}
AudioDevice::~AudioDevice() {
    close();
}

bool AudioDevice::open(const AudioSpec& wanted, AudioCallback callback) {
    close();
    Impl& a = *impl_;
    if (wanted.channels != 2) {
        log::warn("Ton: nur Stereo (verlangt %d Kanäle), weiter ohne Ton", wanted.channels);
        return false;
    }
    if (!callback) return false;
    // Hören tut nur das Gerät; die Engine stellt den Rückruf im Hintergrundmodus selbst stumm.
    a.output = std::make_unique<re::sdl::AudioOutput>(
        static_cast<uint32_t>(wanted.rate),
        [cb = std::move(callback)](int16_t* out, size_t frames) { cb(out, static_cast<int>(frames)); }, kBackgroundEnv);
    a.spec.rate = wanted.rate;
    a.spec.channels = 2;
    a.spec.buffer_frames = 1024;
    log::info("Ton: SDL %d Hz, %d Kanäle, %d Frames je Puffer%s", a.spec.rate, a.spec.channels, a.spec.buffer_frames,
              a.output->has_output() ? "" : " (ohne Gerät, stumm im Takt der Uhr)");
    return true;
}

void AudioDevice::close() {
    impl_->output.reset();
}

bool AudioDevice::is_open() const {
    return impl_->output != nullptr;
}
AudioSpec AudioDevice::spec() const {
    return impl_->spec;
}
void AudioDevice::set_paused(bool) {}  // ungenutzt; AudioOutput hat keine Pause

}  // namespace restta::platform

int main(int argc, char** argv) {
    SDL_SetMainReady();
    if (SDL_Init(0) != 0) return 1;
    const int rc = restta_main(argc, argv);
    SDL_Quit();
    return rc;
}

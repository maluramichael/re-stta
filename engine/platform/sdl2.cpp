// SDL2 backend for Linux and macOS: the thin window of the engine over re::sdl::Window of anvil (window, OpenGL 2.1
// context, modes, mouse), the key table, message box and the entry main. The rules are those of win32.cpp (handbook 7,
// 8, 18). Not built on Windows (engine/CMakeLists.txt). Time and files come from posix.cpp.
#include "platform/platform.h"

#include "core/log.h"
#include "platform/gl.h"
#include "platform/window_backend.h"
#include "re/background.h"
#include "re/sdl/window.h"

#define SDL_MAIN_HANDLED
#include <SDL.h>

#include <algorithm>
#include <array>
#include <exception>
#include <memory>
#include <utility>

namespace restta::platform {
namespace {

// Keys outside the runs of letters, digits and F1 to F10.
constexpr auto kSingleKeys = std::to_array<std::pair<SDL_Scancode, Key>>({
    {SDL_SCANCODE_RETURN, Key::Enter},
    {SDL_SCANCODE_ESCAPE, Key::Escape},
    {SDL_SCANCODE_BACKSPACE, Key::Backspace},
    {SDL_SCANCODE_TAB, Key::Tab},
    {SDL_SCANCODE_SPACE, Key::Space},
    {SDL_SCANCODE_MINUS, Key::Minus},
    {SDL_SCANCODE_EQUALS, Key::Equals},
    {SDL_SCANCODE_LEFTBRACKET, Key::LeftBracket},
    {SDL_SCANCODE_RIGHTBRACKET, Key::RightBracket},
    {SDL_SCANCODE_BACKSLASH, Key::Backslash},
    {SDL_SCANCODE_NONUSHASH, Key::Backslash},
    {SDL_SCANCODE_SEMICOLON, Key::Semicolon},
    {SDL_SCANCODE_APOSTROPHE, Key::Apostrophe},
    {SDL_SCANCODE_GRAVE, Key::Grave},
    {SDL_SCANCODE_COMMA, Key::Comma},
    {SDL_SCANCODE_PERIOD, Key::Period},
    {SDL_SCANCODE_SLASH, Key::Slash},
    {SDL_SCANCODE_CAPSLOCK, Key::CapsLock},
    {SDL_SCANCODE_F11, Key::F11},
    {SDL_SCANCODE_F12, Key::F12},
    {SDL_SCANCODE_PRINTSCREEN, Key::PrintScreen},
    {SDL_SCANCODE_SCROLLLOCK, Key::ScrollLock},
    {SDL_SCANCODE_PAUSE, Key::Pause},
    {SDL_SCANCODE_INSERT, Key::Insert},
    {SDL_SCANCODE_HOME, Key::Home},
    {SDL_SCANCODE_PAGEUP, Key::PageUp},
    {SDL_SCANCODE_DELETE, Key::Delete},
    {SDL_SCANCODE_END, Key::End},
    {SDL_SCANCODE_PAGEDOWN, Key::PageDown},
    {SDL_SCANCODE_RIGHT, Key::Right},
    {SDL_SCANCODE_LEFT, Key::Left},
    {SDL_SCANCODE_DOWN, Key::Down},
    {SDL_SCANCODE_UP, Key::Up},
    {SDL_SCANCODE_NUMLOCKCLEAR, Key::NumLock},
    {SDL_SCANCODE_KP_DIVIDE, Key::KpDivide},
    {SDL_SCANCODE_KP_MULTIPLY, Key::KpMultiply},
    {SDL_SCANCODE_KP_MINUS, Key::KpMinus},
    {SDL_SCANCODE_KP_PLUS, Key::KpPlus},
    {SDL_SCANCODE_KP_ENTER, Key::KpEnter},
    {SDL_SCANCODE_KP_1, Key::Kp1},
    {SDL_SCANCODE_KP_2, Key::Kp2},
    {SDL_SCANCODE_KP_3, Key::Kp3},
    {SDL_SCANCODE_KP_4, Key::Kp4},
    {SDL_SCANCODE_KP_5, Key::Kp5},
    {SDL_SCANCODE_KP_6, Key::Kp6},
    {SDL_SCANCODE_KP_7, Key::Kp7},
    {SDL_SCANCODE_KP_8, Key::Kp8},
    {SDL_SCANCODE_KP_9, Key::Kp9},
    {SDL_SCANCODE_KP_0, Key::Kp0},
    {SDL_SCANCODE_KP_PERIOD, Key::KpPeriod},
    {SDL_SCANCODE_NONUSBACKSLASH, Key::NonUsBackslash},
    {SDL_SCANCODE_APPLICATION, Key::Menu},
    {SDL_SCANCODE_LCTRL, Key::LeftCtrl},
    {SDL_SCANCODE_LSHIFT, Key::LeftShift},
    {SDL_SCANCODE_LALT, Key::LeftAlt},
    {SDL_SCANCODE_LGUI, Key::LeftSuper},
    {SDL_SCANCODE_RCTRL, Key::RightCtrl},
    {SDL_SCANCODE_RSHIFT, Key::RightShift},
    {SDL_SCANCODE_RALT, Key::RightAlt},
    {SDL_SCANCODE_RGUI, Key::RightSuper},
});

// SDL scan codes (USB HID) to the key codes of the engine (PC scan codes like DirectInput, see input_events.h).
Key key_from_scancode(SDL_Scancode sc) {
    if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z) {
        static const Key letters[26] = {Key::A, Key::B, Key::C, Key::D, Key::E, Key::F, Key::G, Key::H, Key::I,
                                        Key::J, Key::K, Key::L, Key::M, Key::N, Key::O, Key::P, Key::Q, Key::R,
                                        Key::S, Key::T, Key::U, Key::V, Key::W, Key::X, Key::Y, Key::Z};
        return letters[sc - SDL_SCANCODE_A];
    }
    if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_0) {
        return static_cast<Key>(static_cast<int>(Key::D1) + (sc - SDL_SCANCODE_1));  // 1..9, 0 in a row
    }
    if (sc >= SDL_SCANCODE_F1 && sc <= SDL_SCANCODE_F10) {
        return static_cast<Key>(static_cast<int>(Key::F1) + (sc - SDL_SCANCODE_F1));
    }
    const auto* const found =
        std::find_if(kSingleKeys.begin(), kSingleKeys.end(), [sc](const auto& k) { return k.first == sc; });
    return found != kSingleKeys.end() ? found->second : Key::Unknown;
}

uint8_t button_bit(int virtual_key) {
    switch (virtual_key) {
        case re::kVkLButton:
            return MouseLeft;
        case re::kVkRButton:
            return MouseRight;
        case re::kVkMButton:
            return MouseMiddle;
        default:
            return 0;
    }
}

constexpr const char* kBackgroundEnv = "RESTTA_BACKGROUND";

re::WindowMode anvil_mode(WindowMode mode) {
    switch (mode) {
        case WindowMode::Windowed:
            return re::WindowMode::Windowed;
        case WindowMode::Borderless:
            return re::WindowMode::Borderless;
        case WindowMode::Fullscreen:
            return re::WindowMode::Exclusive;  // borderless on SDL, see re/window_types.h
    }
    return re::WindowMode::Windowed;
}

WindowMode engine_mode(re::WindowMode mode) {
    switch (mode) {
        case re::WindowMode::Windowed:
            return WindowMode::Windowed;
        case re::WindowMode::Borderless:
            return WindowMode::Borderless;
        case re::WindowMode::Exclusive:
            return WindowMode::Fullscreen;
    }
    return WindowMode::Windowed;
}

// OpenGL 2.1 without a profile: macOS gives its legacy context only then. The engine switches vsync on itself.
re::GlConfig gl_config(bool background) {
    re::GlConfig gl;
    gl.major = 2;
    gl.minor = 1;
    gl.core = false;
    gl.vsync = false;
    gl.background = background;
    return gl;
}

}  // namespace

struct Window::Impl : EventQueue {
    std::unique_ptr<re::sdl::Window> window;
    WindowConfig config;
    CursorMode cursor_mode = CursorMode::Normal;
    bool quit = false;
    bool clip_wanted = false;        // set_mouse_clip
    int motion_x = 0, motion_y = 0;  // of the mouse event anvil handles next
    int wheel = 0;                   // below one notch, in units of re::kWheelNotch

    bool on_sdl_event(const SDL_Event& ev);
    bool on_key(const SDL_KeyboardEvent& ev);
    void take_input();
    void take(const re::WindowEvent& ev);
    void apply_mouse();
};

// Before anvil handles the event. Keys go by their position like in the original, anvil names them by keyboard layout
// and knows no left and right Shift. true: anvil ignores the event.
bool Window::Impl::on_sdl_event(const SDL_Event& ev) {
    take_input();  // everything before this event, so the order stays
    if (ev.type == SDL_KEYDOWN || ev.type == SDL_KEYUP) return on_key(ev.key);
    if (ev.type == SDL_MOUSEMOTION) {
        // Not mouse_delta(): with a confined and hidden pointer that call holds the pointer in place, and the pointer
        // the game draws in a mission needs its position.
        motion_x = ev.motion.xrel;
        motion_y = ev.motion.yrel;
    }
    return false;
}

bool Window::Impl::on_key(const SDL_KeyboardEvent& ev) {
    const bool down = ev.type == SDL_KEYDOWN;
    if (down && ev.keysym.sym == SDLK_RETURN && (ev.keysym.mod & KMOD_ALT)) return false;  // take_alt_enter
    Event e;
    e.type = down ? EventType::KeyDown : EventType::KeyUp;
    e.key = key_from_scancode(ev.keysym.scancode);
    e.repeat = ev.repeat != 0;
    // The rest of a press the game never saw: the Enter of Alt+Enter.
    if ((!down || e.repeat) && !input.down(e.key)) return true;
    push(e);
    return true;
}

void Window::Impl::take_input() {
    for (const re::WindowEvent& ev : window->take_events()) take(ev);
    if (motion_x || motion_y) {
        Event e;
        e.type = EventType::MouseDelta;
        e.dx = std::exchange(motion_x, 0);
        e.dy = std::exchange(motion_y, 0);
        push(e);
    }
    while (window->take_alt_enter()) {
        Event e;
        e.type = EventType::DisplayToggle;
        if (config.activate) push(e);
    }
    if (window->take_resized()) {
        Event e;
        e.type = EventType::Resized;
        e.x = window->width();
        e.y = window->height();
        push(e);
    }
}

void Window::Impl::take(const re::WindowEvent& ev) {
    using Type = re::WindowEvent::Type;
    Event e;
    e.x = ev.x;
    e.y = ev.y;
    switch (ev.type) {
        case Type::Text:
            if (ev.value < 0x20 || ev.value == 0x7F) return;
            e.type = EventType::Text;
            e.codepoint = static_cast<uint32_t>(ev.value);
            break;
        case Type::MouseMove:
            e.type = EventType::MouseMove;
            break;
        case Type::ButtonDown:
        case Type::ButtonUp:
            e.type = ev.type == Type::ButtonDown ? EventType::MouseDown : EventType::MouseUp;
            e.button = button_bit(ev.key);
            break;
        case Type::Wheel:
            wheel += ev.value;
            e.type = EventType::MouseWheel;
            e.wheel = wheel / re::kWheelNotch;
            wheel %= re::kWheelNotch;
            if (!e.wheel) return;
            break;
        case Type::FocusGained:
            e.type = EventType::FocusGained;
            break;
        case Type::FocusLost:
            e.type = EventType::FocusLost;
            break;
        case Type::KeyDown:  // on_key has them
        case Type::KeyUp:
        case Type::MouseLeave:
            return;
    }
    push(e);
}

// Every frame: anvil holds the mouse only in front, and in a window only after a click.
void Window::Impl::apply_mouse() {
    const bool captured = cursor_mode == CursorMode::Captured;
    window->set_cursor_hidden(cursor_mode != CursorMode::Normal);
    window->set_mouse_confined(captured || clip_wanted);
    if (!captured) return;
    int dx = 0, dy = 0;
    window->mouse_delta(dx, dy);  // only to hold the pointer, the motion comes from on_sdl_event
}

Window::Window() : impl_(std::make_unique<Impl>()) {}
Window::~Window() {
    close();
}

bool Window::open(const WindowConfig& config) {
    close();
    Impl& w = *impl_;
    reset_for_open(w, config);
    // Background run: never shown. The showcase (placed) also takes no focus, but is there to be seen.
    const bool background = re::background_mode(kBackgroundEnv) || (!config.activate && !config.placed);
    const re::Rect tile = {config.x, config.y, config.x + config.outer_width, config.y + config.outer_height};
    re::WindowOptions options;
    options.tile = config.placed ? &tile : nullptr;
    options.background_env = kBackgroundEnv;
    options.visible = config.visible;
    options.alt_enter_switches = false;  // app/display_control.h decides
    options.events = true;
    try {
        w.window = std::make_unique<re::sdl::Window>(config.title ? config.title : "", config.width, config.height,
                                                     gl_config(background), options);
    } catch (const std::exception& e) {
        log::error("Fenster: %s", e.what());
        return false;
    }
    // Nobody sees the window: exactly the wanted pixels, a picture of the run is then the same on every screen.
    if (background || !config.visible) w.window->set_client_size(config.width, config.height);
    w.window->take_resized();
    w.window->set_escape_closes(false);
    w.window->set_text_input(true);
    w.window->set_event_hook([&w](const void* ev) { return w.on_sdl_event(*static_cast<const SDL_Event*>(ev)); });
    if (config.fullscreen) set_window_mode(WindowMode::Fullscreen);
    if (!background && config.visible && config.activate)
        SDL_RaiseWindow(static_cast<SDL_Window*>(w.window->native_handle()));
    log::info("Rohbewegung: bereit, SDL_MOUSEMOTION xrel/yrel");
    w.apply_mouse();
    return true;
}

void Window::close() {
    Impl& w = *impl_;
    if (!w.window) return;
    w.window.reset();
    SDL_ShowCursor(SDL_ENABLE);  // holds for the whole program, not for the window
}

bool Window::is_open() const {
    return impl_->window != nullptr;
}

bool Window::pump() {
    Impl& w = *impl_;
    if (!w.window || w.quit) return !w.quit;
    w.apply_mouse();
    const bool open = w.window->pump_messages();
    w.take_input();
    if (!open) {
        w.quit = true;
        w.push(Event{});  // EventType::Quit
    }
    return open;
}

bool Window::poll_event(Event& out) {
    return impl_->pop(out);
}

const InputState& Window::input() const {
    return impl_->input;
}
void Window::swap() {
    if (impl_->window) impl_->window->swap();
}
void Window::set_vsync(bool on) {
    if (impl_->window) impl_->window->set_vsync(on);
}

bool Window::set_fullscreen(bool on) {
    set_window_mode(on ? WindowMode::Fullscreen : WindowMode::Windowed);
    return on == fullscreen();
}

bool Window::fullscreen() const {
    return window_mode() != WindowMode::Windowed;
}

bool Window::set_window_mode(WindowMode mode) {
    Impl& w = *impl_;
    if (!w.window || mode == window_mode()) return false;
    if (mode != WindowMode::Windowed && !w.config.activate) {
        log::info("Vollbild: im Hintergrundmodus nie");
        return false;
    }
    w.window->set_mode(anvil_mode(mode));
    return true;
}

WindowMode Window::window_mode() const {
    return impl_->window ? engine_mode(impl_->window->mode()) : WindowMode::Windowed;
}

// anvil confines to the whole window, not to rect.
void Window::set_mouse_clip(const int* rect) {
    Impl& w = *impl_;
    w.clip_wanted = rect != nullptr;
    if (w.window) w.apply_mouse();
}

void Window::size(int& width, int& height) const {
    width = height = 0;
    if (!impl_->window) return;
    width = impl_->window->width();
    height = impl_->window->height();
}

// main_window_center 0x403a20 over SDL: in the middle of the screen the window is on, without taking the focus.
bool Window::center() {
    const Impl& w = *impl_;
    if (!w.window || w.config.placed || window_mode() != WindowMode::Windowed) return false;
    w.window->set_client_size(w.window->width(), w.window->height());  // centers as well
    int x = 0, y = 0;
    SDL_GetWindowPosition(static_cast<SDL_Window*>(w.window->native_handle()), &x, &y);
    log::info("Fenster zentriert: %d,%d (%dx%d)", x, y, w.window->width(), w.window->height());
    return true;
}

GlInfo Window::gl_info() const {
    if (!impl_->window) return {};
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
    if (!w.window) return;
    w.window->set_mouse_confined(false);  // anvil lets go of a held pointer only here
    w.apply_mouse();
}

CursorMode Window::cursor_mode() const {
    return impl_->cursor_mode;
}

// Modes of the first screen in the order of platform.h. anvil names no colour depth: the modes SDL lists have 4 bytes
// per pixel today, which Windows calls 32 bit.
std::vector<DisplayMode> display_modes() {
    // No Dock icon and no focus in a background run. SDL reads the hint only when video starts, which can be here, and
    // this call of anvil does not know the variable of the game.
    if (re::background_mode(kBackgroundEnv)) SDL_SetHint(SDL_HINT_MAC_BACKGROUND_APP, "1");
    std::vector<DisplayMode> out;
    try {
        for (const re::DisplayMode& m : re::sdl::Window::display_modes()) out.push_back({m.width, m.height, 32, m.hz});
    } catch (const std::exception& e) {
        log::warn("Bildschirmmodi: %s", e.what());
    }
    sort_display_modes(out);
    return out;
}

void* gl_proc(const char* name) {
    return re::sdl::Window::gl_proc(name);
}

int fitting_scale(int src_w, int src_h) {
    return re::sdl::Window::fitting_scale(src_w, src_h, kBackgroundEnv);
}

void show_error(const char* title, const char* text) {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title, text, nullptr);
}

}  // namespace restta::platform

int main(int argc, char** argv) {
    SDL_SetMainReady();
    if (SDL_Init(0) != 0) return 1;
    const int rc = restta_main(argc, argv);
    SDL_Quit();
    return rc;
}

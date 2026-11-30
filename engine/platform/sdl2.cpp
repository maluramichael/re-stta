// SDL2-Backend für Linux und macOS: Fenster, OpenGL-2.1-Kontext, Eingabe-Ereignisse, Vollbild, Ton, Einstieg main.
// Wird nur außerhalb von Windows gebaut (engine/CMakeLists.txt). Zeit und Dateien kommen aus posix.cpp.
#include "platform/platform.h"

#include "core/log.h"
#include "platform/gl.h"

#define SDL_MAIN_HANDLED
#include <SDL.h>

#include <deque>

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
    case SDL_SCANCODE_RETURN: return Key::Enter;
    case SDL_SCANCODE_ESCAPE: return Key::Escape;
    case SDL_SCANCODE_BACKSPACE: return Key::Backspace;
    case SDL_SCANCODE_TAB: return Key::Tab;
    case SDL_SCANCODE_SPACE: return Key::Space;
    case SDL_SCANCODE_MINUS: return Key::Minus;
    case SDL_SCANCODE_EQUALS: return Key::Equals;
    case SDL_SCANCODE_LEFTBRACKET: return Key::LeftBracket;
    case SDL_SCANCODE_RIGHTBRACKET: return Key::RightBracket;
    case SDL_SCANCODE_BACKSLASH: return Key::Backslash;
    case SDL_SCANCODE_NONUSHASH: return Key::Backslash;
    case SDL_SCANCODE_SEMICOLON: return Key::Semicolon;
    case SDL_SCANCODE_APOSTROPHE: return Key::Apostrophe;
    case SDL_SCANCODE_GRAVE: return Key::Grave;
    case SDL_SCANCODE_COMMA: return Key::Comma;
    case SDL_SCANCODE_PERIOD: return Key::Period;
    case SDL_SCANCODE_SLASH: return Key::Slash;
    case SDL_SCANCODE_CAPSLOCK: return Key::CapsLock;
    case SDL_SCANCODE_F11: return Key::F11;
    case SDL_SCANCODE_F12: return Key::F12;
    case SDL_SCANCODE_PRINTSCREEN: return Key::PrintScreen;
    case SDL_SCANCODE_SCROLLLOCK: return Key::ScrollLock;
    case SDL_SCANCODE_PAUSE: return Key::Pause;
    case SDL_SCANCODE_INSERT: return Key::Insert;
    case SDL_SCANCODE_HOME: return Key::Home;
    case SDL_SCANCODE_PAGEUP: return Key::PageUp;
    case SDL_SCANCODE_DELETE: return Key::Delete;
    case SDL_SCANCODE_END: return Key::End;
    case SDL_SCANCODE_PAGEDOWN: return Key::PageDown;
    case SDL_SCANCODE_RIGHT: return Key::Right;
    case SDL_SCANCODE_LEFT: return Key::Left;
    case SDL_SCANCODE_DOWN: return Key::Down;
    case SDL_SCANCODE_UP: return Key::Up;
    case SDL_SCANCODE_NUMLOCKCLEAR: return Key::NumLock;
    case SDL_SCANCODE_KP_DIVIDE: return Key::KpDivide;
    case SDL_SCANCODE_KP_MULTIPLY: return Key::KpMultiply;
    case SDL_SCANCODE_KP_MINUS: return Key::KpMinus;
    case SDL_SCANCODE_KP_PLUS: return Key::KpPlus;
    case SDL_SCANCODE_KP_ENTER: return Key::KpEnter;
    case SDL_SCANCODE_KP_1: return Key::Kp1;
    case SDL_SCANCODE_KP_2: return Key::Kp2;
    case SDL_SCANCODE_KP_3: return Key::Kp3;
    case SDL_SCANCODE_KP_4: return Key::Kp4;
    case SDL_SCANCODE_KP_5: return Key::Kp5;
    case SDL_SCANCODE_KP_6: return Key::Kp6;
    case SDL_SCANCODE_KP_7: return Key::Kp7;
    case SDL_SCANCODE_KP_8: return Key::Kp8;
    case SDL_SCANCODE_KP_9: return Key::Kp9;
    case SDL_SCANCODE_KP_0: return Key::Kp0;
    case SDL_SCANCODE_KP_PERIOD: return Key::KpPeriod;
    case SDL_SCANCODE_NONUSBACKSLASH: return Key::NonUsBackslash;
    case SDL_SCANCODE_APPLICATION: return Key::Menu;
    case SDL_SCANCODE_LCTRL: return Key::LeftCtrl;
    case SDL_SCANCODE_LSHIFT: return Key::LeftShift;
    case SDL_SCANCODE_LALT: return Key::LeftAlt;
    case SDL_SCANCODE_LGUI: return Key::LeftSuper;
    case SDL_SCANCODE_RCTRL: return Key::RightCtrl;
    case SDL_SCANCODE_RSHIFT: return Key::RightShift;
    case SDL_SCANCODE_RALT: return Key::RightAlt;
    case SDL_SCANCODE_RGUI: return Key::RightSuper;
    default: return Key::Unknown;
    }
}

uint8_t button_bit(Uint8 b) {
    switch (b) {
    case SDL_BUTTON_LEFT: return MouseLeft;
    case SDL_BUTTON_RIGHT: return MouseRight;
    case SDL_BUTTON_MIDDLE: return MouseMiddle;
    default: return 0;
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

bool g_sdl_video = false;

}  // namespace

struct Window::Impl {
    SDL_Window* window = nullptr;
    SDL_GLContext context = nullptr;
    bool quit = false;
    bool fullscreen = false;
    std::deque<Event> events;
    InputState input;
    WindowConfig config;

    void push(const Event& e) {
        apply_event(input, e);
        events.push_back(e);
    }
};

Window::Window() : impl_(std::make_unique<Impl>()) {}
Window::~Window() { close(); }

bool Window::open(const WindowConfig& config) {
    close();
    Impl& w = *impl_;
    w = Impl{};
    w.config = config;
    if (!g_sdl_video) {
        if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
            log::error("SDL_Init(VIDEO): %s", SDL_GetError());
            return false;
        }
        g_sdl_video = true;
    }
    // OpenGL 2.1 (Kompatibilität); macOS liefert ohne Core-Profil genau den Legacy-Kontext 2.1.
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN;
    if (config.fullscreen) flags |= SDL_WINDOW_FULLSCREEN;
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
    w.fullscreen = config.fullscreen;
    if (config.activate) SDL_RaiseWindow(w.window);
    SDL_StartTextInput();
    return true;
}

void Window::close() {
    Impl& w = *impl_;
    if (w.context) SDL_GL_DeleteContext(w.context);
    if (w.window) SDL_DestroyWindow(w.window);
    w.context = nullptr;
    w.window = nullptr;
}

bool Window::is_open() const { return impl_->window != nullptr; }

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
            } else if (ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                e.type = EventType::FocusLost;
                w.push(e);
            } else if (ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                e.type = EventType::Resized;
                SDL_GL_GetDrawableSize(w.window, &e.x, &e.y);
                w.push(e);
            }
            break;
        default: break;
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

const InputState& Window::input() const { return impl_->input; }
void Window::swap() { SDL_GL_SwapWindow(impl_->window); }
void Window::set_vsync(bool on) { SDL_GL_SetSwapInterval(on ? 1 : 0); }

bool Window::set_fullscreen(bool on) {
    Impl& w = *impl_;
    if (!w.window) return false;
    if (SDL_SetWindowFullscreen(w.window, on ? SDL_WINDOW_FULLSCREEN : 0) != 0) {
        log::warn("Vollbild: %s", SDL_GetError());
        return false;
    }
    w.fullscreen = on;
    return true;
}

bool Window::fullscreen() const { return impl_->fullscreen; }

void Window::size(int& width, int& height) const {
    width = height = 0;
    if (impl_->window) SDL_GL_GetDrawableSize(impl_->window, &width, &height);
}

GlInfo Window::gl_info() const {
    auto str = [](GLenum name) {
        const auto* s = reinterpret_cast<const char*>(glGetString(name));
        return std::string(s ? s : "");
    };
    return {str(GL_VENDOR), str(GL_RENDERER), str(GL_VERSION)};
}

void* gl_proc(const char* name) { return SDL_GL_GetProcAddress(name); }

// ---------------------------------------------------------------- Ton

struct AudioDevice::Impl {
    SDL_AudioDeviceID device = 0;
    AudioSpec spec;
    AudioCallback callback;

    static void SDLCALL fill(void* user, Uint8* stream, int len) {
        auto* self = static_cast<Impl*>(user);
        const int frames = len / (2 * self->spec.channels);
        if (self->callback) {
            self->callback(reinterpret_cast<int16_t*>(stream), frames);
        } else {
            SDL_memset(stream, 0, static_cast<size_t>(len));
        }
    }
};

AudioDevice::AudioDevice() : impl_(std::make_unique<Impl>()) {}
AudioDevice::~AudioDevice() { close(); }

bool AudioDevice::open(const AudioSpec& wanted, AudioCallback callback) {
    close();
    Impl& a = *impl_;
    if (!SDL_WasInit(SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        log::warn("Ton: SDL_Init(AUDIO): %s, weiter ohne Ton", SDL_GetError());
        return false;
    }
    a.callback = std::move(callback);
    SDL_AudioSpec want = {};
    want.freq = wanted.rate;
    want.format = AUDIO_S16SYS;
    want.channels = static_cast<Uint8>(wanted.channels == 1 ? 1 : 2);
    want.samples = static_cast<Uint16>(wanted.buffer_frames < 64 ? 64 : wanted.buffer_frames);
    want.callback = &Impl::fill;
    want.userdata = &a;
    SDL_AudioSpec have = {};
    // Format und Kanalzahl erzwingen (SDL wandelt selbst), nur die Puffergröße darf abweichen.
    a.device = SDL_OpenAudioDevice(nullptr, 0, &want, &have, SDL_AUDIO_ALLOW_SAMPLES_CHANGE);
    if (!a.device) {
        log::warn("Ton: SDL_OpenAudioDevice: %s, weiter ohne Ton", SDL_GetError());
        a.callback = nullptr;
        return false;
    }
    a.spec.rate = have.freq;
    a.spec.channels = have.channels;
    a.spec.buffer_frames = have.samples;
    SDL_PauseAudioDevice(a.device, 0);
    log::info("Ton: SDL %d Hz, %d Kanäle, %d Frames je Puffer", a.spec.rate, a.spec.channels, a.spec.buffer_frames);
    return true;
}

void AudioDevice::close() {
    Impl& a = *impl_;
    if (a.device) SDL_CloseAudioDevice(a.device);
    a.device = 0;
    a.callback = nullptr;
}

bool AudioDevice::is_open() const { return impl_->device != 0; }
AudioSpec AudioDevice::spec() const { return impl_->spec; }
void AudioDevice::set_paused(bool paused) {
    if (impl_->device) SDL_PauseAudioDevice(impl_->device, paused ? 1 : 0);
}

}  // namespace restta::platform

int main(int argc, char** argv) {
    SDL_SetMainReady();
    if (SDL_Init(0) != 0) return 1;
    const int rc = restta_main(argc, argv);
    SDL_Quit();
    return rc;
}

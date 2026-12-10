// Schaufenster (app/showcase.h): Rechnung und Einblendung.
#include "app/showcase.h"

#include "core/files.h"
#include "core/text.h"

#include <algorithm>
#include <iterator>

namespace restta::app {

namespace {

constexpr int kSteps[] = {1, 2, 4, 8, 16, 32, 64, 128};

}  // namespace

std::optional<ShowcaseWindow> parse_showcase_window(std::string_view value) {
    const std::vector<std::string_view> f = text::split(value, ',');
    if (f.size() != 4) return std::nullopt;
    int32_t n[4] = {};
    for (size_t i = 0; i < 4; ++i)
        if (!text::parse_int(f[i], n[i])) return std::nullopt;
    if (n[2] < 1 || n[3] < 1 || n[2] > kShowcaseMaxSide || n[3] > kShowcaseMaxSide) return std::nullopt;
    return ShowcaseWindow{n[0], n[1], n[2], n[3]};
}

std::optional<int> parse_showcase_speed(std::string_view value) {
    const std::string_view v = text::trim(value);
    if (files::iequals(v, "max")) return 0;
    int32_t n = 0;
    if (!text::parse_int(v, n) || n < 1 || n > kShowcaseMaxSpeed) return std::nullopt;
    return n;
}

int showcase_speed_step(int speed, int direction) {
    if (direction == 0) return speed;
    if (direction > 0) {
        if (speed == 0) return 0;  // max bleibt max
        for (const int s : kSteps)
            if (s > speed) return s;
        return 0;  // über 128: max
    }
    if (speed == 0) return kShowcaseMaxSpeed;
    for (size_t i = std::size(kSteps); i-- > 0;)
        if (kSteps[i] < speed) return kSteps[i];
    return 1;
}

std::string showcase_speed_text(int speed) {
    return speed == 0 ? std::string("max") : std::to_string(speed) + "x";
}

double showcase_frame_seconds(double last_frame_cost_seconds) {
    return std::clamp(2.0 * last_frame_cost_seconds, kShowcaseMinPause, kShowcaseMaxPause);
}

ShowcaseInput showcase_input(const platform::Event& e, bool sound) {
    using platform::EventType;
    using platform::Key;
    switch (e.type) {
        case EventType::Quit:
        case EventType::FocusGained:
        case EventType::FocusLost:
        case EventType::Resized:
            return ShowcaseInput::Pass;
        case EventType::KeyDown:
            return e.key == Key::Escape ? ShowcaseInput::Quit : ShowcaseInput::Drop;
        case EventType::Text:
            // Das Zeichen, nicht die Taste: "+" und "-" liegen je nach Tastatur woanders, und der Ziffernblock schickt
            // dasselbe Zeichen (WM_CHAR). So zählt ein Druck einmal; die Plattform setzt repeat auch am Zeichen.
            if (sound || e.repeat) return ShowcaseInput::Drop;
            if (e.codepoint == '+') return ShowcaseInput::Faster;
            if (e.codepoint == '-') return ShowcaseInput::Slower;
            return ShowcaseInput::Drop;
        default:
            return ShowcaseInput::Drop;
    }
}

std::optional<int> Showcase::on_input(ShowcaseInput in) {
    if (options_.sound || (in != ShowcaseInput::Faster && in != ShowcaseInput::Slower)) return std::nullopt;
    const int next = showcase_speed_step(speed_, in == ShowcaseInput::Faster ? 1 : -1);
    if (next == speed_) return std::nullopt;
    speed_ = next;
    return next;
}

void Showcase::finish(double now, int exit_code) {
    if (finished_) return;
    finished_ = true;
    finished_at_ = now;
    exit_code_ = exit_code;
}

std::vector<std::string> Showcase::overlay(int helps) const {
    std::vector<std::string> lines;
    const std::string helps_text = "Hilfen: " + std::to_string(helps);
    if (finished_) {
        // Ein Skript, das mit Fehler endet (Exit-Code ungleich 0), hat nicht "fertig" gespielt.
        lines.push_back(exit_code_ == 0 ? "fertig, " + helps_text
                                        : "abgebrochen, Exit " + std::to_string(exit_code_) + ", " + helps_text);
        return lines;
    }
    // Außerhalb eines Einsatzes (Menüs, Besprechung) steht "Menu": die Schrift des Spiels liest cp1252, ASCII geht
    // immer.
    std::string first = mission_.empty() ? std::string("Menu") : "Mission " + mission_;
    if (!step_.empty()) first += ": " + step_;
    lines.push_back(std::move(first));
    lines.push_back(helps_text + "   Tempo " + showcase_speed_text(speed_));
    return lines;
}

void draw_showcase_lines(ui::Canvas& canvas, const ui::TextRenderer& text, std::span<const std::string> lines,
                         const ShowcaseArea& area) {
    const int width = area.width, height = area.height;
    if (lines.empty()) return;
    constexpr ui::FontId kFont = ui::FontId::TextBlocks;
    const int scale = std::max(1, height / 480);
    const int pad = 4 * scale;
    const int zoom = area.top_right ? scale : 1;  // im Video sonst unlesbar klein
    const int line_h = text.line_height(kFont) * zoom;
    int widest = 0;
    for (const std::string& l : lines) widest = std::max(widest, text.width(kFont, l) * zoom);
    const int box_w = std::min(widest + 2 * pad, width);
    const int box_h = static_cast<int>(lines.size()) * line_h + 2 * pad;
    const int x = area.top_right ? std::max(0, width - box_w - pad) : pad;
    const int y = area.top_right ? pad : std::max(0, height - box_h - pad);
    canvas.set_layer(940);  // über dem Zeiger (900), unter dem internen Menü (950)
    canvas.quad(ui::kNoTexture,
                ui::RectF::xywh(static_cast<float>(x), static_cast<float>(y), static_cast<float>(box_w),
                                static_cast<float>(box_h)),
                ui::RectF{0, 0, 1, 1}, 0xa0000000);
    ui::TextStyle style;
    style.font = kFont;
    style.colour = 0xffffffff;
    style.scale = static_cast<float>(zoom);
    float ty = static_cast<float>(y + pad);
    for (const std::string& l : lines) {
        text.draw(canvas, l, static_cast<float>(x + pad), ty, style);
        ty += static_cast<float>(line_h);
    }
}

}  // namespace restta::app

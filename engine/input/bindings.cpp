// Tastenbelegung im Einsatz (Beleg: st_user_input_47ca70 0x47ca70, Nvidia-Stand; eingabe.md 3.8).
#include "input/bindings.h"

namespace restta::input {

namespace {

constexpr Binding row(Key key, Trigger trigger, uint8_t mods, Guard guard, Action action, int a, int b, Dynamic dynamic,
                      bool stop_after) {
    Binding r;
    r.key = key;
    r.trigger = trigger;
    r.mods = mods;
    r.guard = guard;
    r.action = action;
    r.a = static_cast<int16_t>(a);
    r.b = static_cast<int16_t>(b);
    r.dynamic = dynamic;
    r.stop_after = stop_after;
    return r;
}

constexpr bool kStop = true;
constexpr bool kGoOn = false;

// "los" ohne Bedingung und ohne verlangte Modifikatoren
constexpr Binding up(Key k, Action act, int a, int b, bool stop) {
    return row(k, Trigger::Released, 0, Guard::None, act, a, b, Dynamic::None, stop);
}
// "los" mit verlangten Modifikatoren
constexpr Binding up_mod(Key k, uint8_t mods, Action act, int a, int b, bool stop) {
    return row(k, Trigger::Released, mods, Guard::None, act, a, b, Dynamic::None, stop);
}
// "ab"
constexpr Binding down(Key k, Action act, int a, int b) {
    return row(k, Trigger::Pressed, 0, Guard::None, act, a, b, Dynamic::None, kGoOn);
}
// Torzeile: Bedingung erfüllt beendet die Auswertung
constexpr Binding gate(Guard g) {
    return row(Key::Unknown, Trigger::Always, 0, g, Action::None, 0, 0, Dynamic::None, kStop);
}

// Reihenfolge und Werte wie st_user_input_47ca70; Kommentar: Sprungmarke des Zweigs im Nachbau (Adresse des
// Originalbefehls), danach die Nachricht. 0x727(a, b) heißt: a als erstes, b als zweites Argument.
// clang-format off
constexpr Binding kMissionBindings[] = {
    // ---- Vorspann: alle Zeilen werden geprüft
    // "/" los (Anfang bis L_47cb15): Schalter st[0] Bit 0x2, nur wenn 0x58cd38[4] == 1 oder st[0] Bit 0x40 aus.
    row(Key::Slash, Trigger::Released, 0, Guard::DebugToggleAllowed, Action::DebugCameraToggle, 0, 0, Dynamic::None,
        kGoOn),
    // L_47cb15: st[0] Bit 0x200: Esc los sendet 0x934 an Mission; mit Bit 0x200 kehrt die Funktion immer zurück,
    // auch ohne Esc (jz L_47da73).
    row(Key::Escape, Trigger::Released, 0, Guard::EscOnly, Action::SkipSequence, 0, 0, Dynamic::None, kStop),
    gate(Guard::EscOnly),
    // L_47cb4e: Leertaste los bei Kommando 0x1e: "Cancel command".
    row(Key::Space, Trigger::Released, 0, Guard::CommandIs1e, Action::CancelCommand, 0, 0, Dynamic::None, kGoOn),
    // L_47cb7b: Esc los: 0x934 an Mission, dann je Kommando (Tabelle 0x47da84) "Cancel command" oder 0x925 (eine
    // Zeile, weil das Original das Kommando dafür einmal liest).
    up(Key::Escape, Action::SkipSequence, 0, 0, kGoOn),
    row(Key::Escape, Trigger::Released, 0, Guard::None, Action::CancelCommand, 0, 0, Dynamic::EscCancelOrMenu, kGoOn),
    // L_47cbec, L_47cc01, L_47cc16, L_47cc2c: Ziffernblock -/+ los löscht, ab setzt st[0] Bit 0x80 bzw. 0x100.
    // ABWEICHUNG: a ist der gehaltene Zustand der Taste statt fest 0 (los) bzw. 1 (ab). Grund: Ein Tipper innerhalb
    // eines Takts ergibt hier beide Kanten (input_frame.h); mit festen Werten bliebe das Bit nach "erst löschen, dann
    // setzen" gesetzt, obwohl die Taste los ist. Bei einzelnen Kanten sind die Werte gleich (los: 0, ab: 1).
    row(Key::KpMinus, Trigger::Released, 0, Guard::None, Action::KeypadMinusHeld, 0, 0, Dynamic::AKeyDown, kGoOn),
    row(Key::KpMinus, Trigger::Pressed, 0, Guard::None, Action::KeypadMinusHeld, 1, 0, Dynamic::AKeyDown, kGoOn),
    row(Key::KpPlus, Trigger::Released, 0, Guard::None, Action::KeypadPlusHeld, 0, 0, Dynamic::AKeyDown, kGoOn),
    row(Key::KpPlus, Trigger::Pressed, 0, Guard::None, Action::KeypadPlusHeld, 1, 0, Dynamic::AKeyDown, kGoOn),
    // L_47cc42: Sondermodi 0xf und 0x10 kehren zurück.
    gate(Guard::SpecialMode),
    up(Key::Tab, Action::HudMessage715, 0, 0, kGoOn),                  // L_47cc42: 0x715 an HUD
    up(Key::Space, Action::CameraCenterGroup, 0, 0, kGoOn),            // L_47cc6b: 0x62c
    up(Key::KpEnter, Action::CameraDynamicDistance, 0, 0, kGoOn),      // L_47cc91: 0x62d
    down(Key::KpMinus, Action::CameraZoomOut, 0, 0),                   // L_47ccba: 0x62e
    down(Key::KpPlus, Action::CameraZoomIn, 0, 0),                     // L_47cce0: 0x62f
    // L_47cd06: 0x630(Umschalt gehalten ? 1 : 0) jeden Takt
    row(Key::Unknown, Trigger::Always, 0, Guard::None, Action::CameraShift, 0, 0, Dynamic::AShift, kGoOn),
    // L_47cd06 bis L_47ce84: Ziffernblock 1 bis 9 ab: 0x631(n)
    down(Key::Kp1, Action::CameraPreset, 1, 0),
    down(Key::Kp2, Action::CameraPreset, 2, 0),
    down(Key::Kp3, Action::CameraPreset, 3, 0),
    down(Key::Kp4, Action::CameraPreset, 4, 0),
    down(Key::Kp5, Action::CameraPreset, 5, 0),
    down(Key::Kp6, Action::CameraPreset, 6, 0),
    down(Key::Kp7, Action::CameraPreset, 7, 0),
    down(Key::Kp8, Action::CameraPreset, 8, 0),
    down(Key::Kp9, Action::CameraPreset, 9, 0),

    // ---- Befehle: erster Treffer sendet und kehrt zurück
    up_mod(Key::A, ModCtrl, Action::HudCommand, 0, 13, kStop),  // L_47ce84
    up(Key::A, Action::HudCommand, 1, 2, kStop),                // L_47ceb7
    up(Key::B, Action::HudCommand, 1, 10, kStop),               // L_47ced6
    up(Key::D, Action::HudCommand, 0, 9, kStop),                // L_47cf04
    up_mod(Key::E, ModCtrl, Action::HudCommand, 0, 2, kStop),   // L_47cf32
    up(Key::E, Action::HudCommand, 0, 14, kStop),               // L_47cf65
    up(Key::F, Action::HudCommand, 0, 16, kStop),               // L_47cf84
    up_mod(Key::G, ModCtrl, Action::HudCommand, 1, 3, kStop),   // L_47cfb2 (a = Strg = 1)
    up(Key::G, Action::HudCommand, 1, 4, kStop),                // L_47cfe4
    up_mod(Key::H, ModCtrl, Action::HudCommand, 0, 7, kStop),   // L_47d003
    up(Key::H, Action::HudCommand, 0, 0, kGoOn),                // L_47d036, zwei Nachrichten
    up(Key::H, Action::HudCommand, 0, 1, kStop),
    up(Key::I, Action::HudCommand, 1, 5, kStop),                // L_47d06c
    up(Key::J, Action::HudCommand, 0, 10, kGoOn),               // L_47d09a, zwei Nachrichten
    up(Key::J, Action::HudCommand, 0, 5, kStop),
    up(Key::K, Action::HudCommand, 0, 3, kStop),                // L_47d0df
    up(Key::L, Action::HudCommand, 0, 6, kStop),                // L_47d10d
    up(Key::M, Action::HudCommand, 1, 0, kStop),                // L_47d13b
    up(Key::N, Action::HudCommand, 0, 8, kStop),                // L_47d169
    up(Key::O, Action::UiSound, 0x3b, 0, kGoOn),                // L_47d197: Klang 0x3b, dann 0x72c(1)
    up(Key::O, Action::HudMessage72c, 1, 0, kStop),
    up_mod(Key::P, ModCtrl, Action::HudCommand, 1, 8, kStop),   // L_47d1c1 (a = Strg = 1)
    up(Key::P, Action::HudCommand, 1, 6, kStop),                // L_47d1f3
    up(Key::Q, Action::HudCommand, 0, 11, kGoOn),               // L_47d212, zwei Nachrichten
    up(Key::Q, Action::HudCommand, 0, 4, kStop),
    up_mod(Key::R, ModCtrl, Action::HudCommand, 0, 12, kStop),  // L_47d257: Strg vor Alt
    up_mod(Key::R, ModAlt, Action::HudCommand, 1, 11, kStop),   // L_47d28a (a = Alt = 1)
    up(Key::R, Action::HudCommand, 1, 9, kStop),                // L_47d2ad
    up(Key::S, Action::HudCommand, 1, 1, kStop),                // L_47d2cc
    up(Key::U, Action::HudCommand, 1, 7, kStop),                // L_47d2fa
    up(Key::W, Action::HudMessage73e, 0, 0, kStop),             // L_47d328
    up(Key::Y, Action::HudCommand, 0, 15, kStop),               // L_47d344
    // L_47d372 bis L_47d6dc: Ziffern 1 bis 9: Alt vor Strg vor ohne; ohne: 0x71a(n, Umschalt)
#define RESTTA_DIGIT(key, n)                                                                                      \
    up_mod(key, ModAlt, Action::SquadAlt, n, 0, kStop), up_mod(key, ModCtrl, Action::SquadAssign, n, 0, kStop), \
        row(key, Trigger::Released, 0, Guard::None, Action::SquadSelect, n, 0, Dynamic::BShift, kStop)
    RESTTA_DIGIT(Key::D1, 1),
    RESTTA_DIGIT(Key::D2, 2),
    RESTTA_DIGIT(Key::D3, 3),
    RESTTA_DIGIT(Key::D4, 4),
    RESTTA_DIGIT(Key::D5, 5),
    RESTTA_DIGIT(Key::D6, 6),
    RESTTA_DIGIT(Key::D7, 7),
    RESTTA_DIGIT(Key::D8, 8),
    RESTTA_DIGIT(Key::D9, 9),
#undef RESTTA_DIGIT
    // L_47d6ea bis L_47d7ac: F1 bis F8: 0x731(0 bis 7)
    up(Key::F1, Action::HudSlot, 0, 0, kStop),
    up(Key::F2, Action::HudSlot, 1, 0, kStop),
    up(Key::F3, Action::HudSlot, 2, 0, kStop),
    up(Key::F4, Action::HudSlot, 3, 0, kStop),
    up(Key::F5, Action::HudSlot, 4, 0, kStop),
    up(Key::F6, Action::HudSlot, 5, 0, kStop),
    up(Key::F7, Action::HudSlot, 6, 0, kStop),
    up(Key::F8, Action::HudSlot, 7, 0, kStop),
    up(Key::Grave, Action::HudMessage725, 0, 0, kStop),  // L_47d7c9: 0x725
    // L_47d7e6 bis L_47d83d: V, C, X, Z: 0x728(0 bis 3)
    up(Key::V, Action::Formation, 0, 0, kStop),
    up(Key::C, Action::Formation, 1, 0, kStop),
    up(Key::X, Action::Formation, 2, 0, kStop),
    up(Key::Z, Action::Formation, 3, 0, kStop),

    // ---- Danach ohne Rückkehr (außer F9)
    up(Key::F10, Action::TacMapCycle, 0, 0, kGoOn),       // L_47d85a bis L_47d942
    up(Key::F9, Action::HudMessage732, 1, 1, kStop),      // L_47d955: 0x732(1, 1), Rückkehr über L_47d6c6
    up(Key::F11, Action::UiSound, 0x3b, 0, kGoOn),        // L_47d972: Klang 0x3b, dann 0x734(1, 0)
    up(Key::F11, Action::HudMessage734, 1, 0, kGoOn),
    up_mod(Key::Insert, ModCtrl, Action::NameEasterEgg, 0, 0, kGoOn),  // L_47d9a4
    // L_47d9c0 bis L_47da73: Objekt aus 0x122: +0x84/+0x88 auf 0, mit st[0] Bit 0x2 Pfeile gehalten je Takt
    // +0x84 -= / += 1.0 (oben, unten), +0x88 -= / += 1.0 (links, rechts).
    row(Key::Unknown, Trigger::Always, 0, Guard::DebugObject, Action::DebugOffsetReset, 0, 0, Dynamic::None, kGoOn),
    row(Key::Up, Trigger::Held, 0, Guard::DebugCamera, Action::DebugOffset, -1, 0, Dynamic::None, kGoOn),
    row(Key::Down, Trigger::Held, 0, Guard::DebugCamera, Action::DebugOffset, 1, 0, Dynamic::None, kGoOn),
    row(Key::Left, Trigger::Held, 0, Guard::DebugCamera, Action::DebugOffset, 0, -1, Dynamic::None, kGoOn),
    row(Key::Right, Trigger::Held, 0, Guard::DebugCamera, Action::DebugOffset, 0, 1, Dynamic::None, kGoOn),
};
// clang-format on

// Exe-Tabelle (architektur.md 15). Stand Nvidia, Basis 0x400000. Bytetabelle 0x47da84, 32 Einträge zu 1 Byte, gelesen
// von st_user_input_47ca70 (L_47cb7b: Index Kommando - 2, Werte 0 und 1 wählen die zwei Ziele der Sprungtabelle
// 0x47da7c). 0 = "Cancel command" (L_47cbbb), 1 = 0x925 an Mission (L_47cbd5).
constexpr std::array<uint8_t, 32> kEscCommandTable = {
    0,  // 0 (Kommando 2)
    1,  // 1 (Kommando 3)
    1,  // 2 (Kommando 4)
    0,  // 3 (Kommando 5)
    0,  // 4 (Kommando 6)
    1,  // 5 (Kommando 7)
    0,  // 6 (Kommando 8)
    0,  // 7 (Kommando 9)
    0,  // 8 (Kommando 10)
    1,  // 9 (Kommando 11)
    0,  // 10 (Kommando 12)
    1,  // 11 (Kommando 13)
    1,  // 12 (Kommando 14)
    1,  // 13 (Kommando 15)
    0,  // 14 (Kommando 16)
    0,  // 15 (Kommando 17)
    0,  // 16 (Kommando 18)
    1,  // 17 (Kommando 19)
    1,  // 18 (Kommando 20)
    1,  // 19 (Kommando 21)
    0,  // 20 (Kommando 22)
    1,  // 21 (Kommando 23)
    0,  // 22 (Kommando 24)
    1,  // 23 (Kommando 25)
    1,  // 24 (Kommando 26)
    1,  // 25 (Kommando 27)
    0,  // 26 (Kommando 28)
    0,  // 27 (Kommando 29)
    0,  // 28 (Kommando 30)
    0,  // 29 (Kommando 31)
    0,  // 30 (Kommando 32)
    0,  // 31 (Kommando 33)
};

bool guard_holds(Guard g, const BindingContext& ctx) {
    switch (g) {
        case Guard::None:
            return true;
        case Guard::DebugToggleAllowed:
            return ctx.debug_toggle_allowed;
        case Guard::EscOnly:
            return ctx.esc_only;
        case Guard::CommandIs1e:
            return ctx.command == 0x1e;
        case Guard::SpecialMode:
            return ctx.special_mode == 0xf || ctx.special_mode == 0x10;
        case Guard::DebugObject:
            return ctx.debug_object;
        case Guard::DebugCamera:
            return ctx.debug_object && ctx.debug_camera;
    }
    return false;
}

bool trigger_holds(const Binding& r, const InputFrame& in) {
    switch (r.trigger) {
        case Trigger::Released:
            return in.released(r.key);
        case Trigger::Pressed:
            return in.pressed(r.key);
        case Trigger::Held:
            return in.down(r.key);
        case Trigger::Always:
            return true;
    }
    return false;
}

}  // namespace

std::span<const Binding> default_mission_bindings() {
    return kMissionBindings;
}

const std::array<uint8_t, 32>& esc_command_table() {
    return kEscCommandTable;
}

bool esc_cancels_command(int command) {
    const uint32_t index = static_cast<uint32_t>(command) - 2u;  // vorzeichenlos wie "add eax, -2; cmp eax, 0x1f; ja"
    if (index > 0x1f) return false;
    return kEscCommandTable[index] == 0;
}

void BindingEvaluator::evaluate(const InputFrame& in, const BindingContext& start, std::span<const Binding> table,
                                const ActionSink& sink) const {
    BindingContext ctx = start;  // Aktionen, die im Original st ändern, wirken auf die folgenden Zeilen
    for (const Binding& r : table) {
        if (!trigger_holds(r, in)) continue;
        if ((in.mods() & r.mods) != r.mods) continue;
        if (!guard_holds(r.guard, ctx)) continue;
        if (r.action != Action::None) {
            ActionEvent e;
            e.action = r.action;
            e.a = r.a;
            e.b = r.b;
            e.binding = &r;
            switch (r.dynamic) {
                case Dynamic::None:
                    break;
                case Dynamic::AShift:
                    e.a = in.shift() ? 1 : 0;
                    break;
                case Dynamic::BShift:
                    e.b = in.shift() ? 1 : 0;
                    break;
                case Dynamic::AKeyDown:
                    e.a = in.down(r.key) ? 1 : 0;
                    break;
                case Dynamic::EscCancelOrMenu:
                    e.action = esc_cancels_command(ctx.command) ? Action::CancelCommand : Action::GameMenu;
                    break;
            }
            if (sink) sink(e);
            if (e.action == Action::CancelCommand) {
                // state_reset_47ca20: +0x68 (Kommando) und +0x50 (Zustand) auf 0; Esc (L_47cb7b) und die Torzeile
                // der Sondermodi (L_47cc42) lesen danach den neuen Wert.
                ctx.command = 0;
                ctx.special_mode = 0;
            } else if (e.action == Action::DebugCameraToggle) {
                ctx.debug_camera = !ctx.debug_camera;  // st[0] Bit 0x2, gelesen von den Pfeilzeilen (L_47d9c0)
            }
        }
        if (r.stop_after) return;
    }
}

std::vector<ActionEvent> BindingEvaluator::evaluate(const InputFrame& in, const BindingContext& ctx,
                                                    std::span<const Binding> table) const {
    std::vector<ActionEvent> out;
    evaluate(in, ctx, table, [&out](const ActionEvent& e) { out.push_back(e); });
    return out;
}

}  // namespace restta::input

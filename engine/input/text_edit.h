// Bearbeitungslogik eines Textfelds nach text_field_keys_406ac0 0x406ac0 (docs/engine/eingabe.md 3.5, 4.3;
// architektur.md 12: das Widget ui/editbox.h nutzt diese Logik).
//
// Zustand wie im Feldobjekt des Originals: Text +0x14, Cursor +0x324, Anker +0x328 (Markierung zwischen beiden),
// Grenze +0x32c, gehaltene Taste +0x320 mit Zeit +0x10. Text ist cp1252 (eine Glyphe je Byte).
#pragma once

#include <string>
#include <string_view>

#include "input/input_frame.h"
#include "input/keyboard_layout.h"

namespace restta::input {

enum class TextEditResult {
    None,
    Confirm,  // Enter oder Ziffernblock-Enter: 0x8ab an das Ziel des Felds
    Cancel,   // Esc: 0x8a5 an das Feld, 0x8ac an das Ziel
};

// Woher die Zeichen kommen. Layout: wie das Original aus den Positionscodes über die eigenen Tabellen US/DE
// (char_for). System: aus platform::EventType::Text (InputFrame::text, cp1252), die Tastaturlage des Systems
// entscheidet; Bearbeitungstasten kommen in beiden Fällen aus den Positionscodes. Welche Quelle das Spiel nutzt,
// ist offen (eingabe.md 7 Frage 6); Vorgabe ist die des Originals.
enum class CharSource { Layout, System };

class TextEdit {
public:
    static constexpr double kRepeatDelay = -0.3;     // Startwert der Zeit bei neuem Druck (0xbe99999a)
    static constexpr double kRepeatInterval = 0.03;  // 0x55c328: Wiederholung, sobald die Zeit darüber liegt

    // limit wie +0x32c: der Text hat höchstens limit - 1 Zeichen (Einfügen nur bei Länge + 1 < Grenze). Werte unter
    // 1 gelten als 1.
    explicit TextEdit(int limit = 256);

    // Setzt den Text (auf limit - 1 Zeichen gekürzt), Cursor und Anker ans Ende.
    void set_text(std::string_view cp1252);
    // Cursor setzen (auf den Text begrenzt); ohne keep_anchor folgt der Anker.
    void set_cursor(int pos, bool keep_anchor = false);
    void set_char_source(CharSource source) { source_ = source; }
    // Vergisst die gehaltene Taste (keine Wiederholung bis zum nächsten Druck).
    void reset_keys();

    // Ein Takt Eingabe. Reihenfolge wie 0x406ac0: Wiederholung der gehaltenen Taste, dann die Tasten des Takts.
    // Das erste Confirm oder Cancel beendet die Auswertung des Takts und wird zurückgegeben.
    TextEditResult update(const InputFrame& in, Layout layout);

    const std::string& text() const { return text_; }
    int cursor() const { return cursor_; }
    int anchor() const { return anchor_; }
    int limit() const { return limit_; }
    bool has_selection() const { return cursor_ != anchor_; }
    Key held_key() const { return held_; }

private:
    bool repeat_due(const InputFrame& in);
    void type_system_text(const InputFrame& in);
    TextEditResult key(Key k, const InputFrame& in, Layout layout);
    void edit_key(Key k, bool shift);
    void type_key(Key k, const InputFrame& in, Layout layout);
    void erase_selection();
    void insert(uint8_t c);
    int length() const { return static_cast<int>(text_.size()); }

    std::string text_;
    int cursor_ = 0, anchor_ = 0, limit_ = 256;
    Key held_ = Key::Unknown;
    double held_time_ = 0;
    CharSource source_ = CharSource::Layout;
};

}  // namespace restta::input

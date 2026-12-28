// Spielstand platoons/*.plt (Schnittstelle und Belege in game_data/platoon_file.h).
//
// Fehlerbedingung von parse_platoon: Prüfsumme falsch, GUID fehlt, ist kein UUID-Text oder eine andere GUID, ein
// Pflichtfeld fehlt (Name leer, LtName, PlatoonName, CurrentLevel leer; Profile, Insignia, UP gleich -1) oder eine
// Einheitenzeile hat nicht genau 29 Felder. Alles andere (Text nach Feld 29, mehr als 214 Upgrades, Name fehlt)
// ist eine Diagnostic. Werte werden wie GetPrivateProfileStringA/IntA gelesen (data::Ini) und mit den Puffergrößen
// des Lesers fn_4af440 gekürzt, die Einheitenzeile wie sscanf mit dem Format 0x56d6a8 (data::Scanner).
#include "game_data/platoon_file.h"

#include "core/binary.h"
#include "data/ini.h"
#include "data/scan.h"
#include "game_data/mod_save.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstring>
#include <string>
#include <utility>

namespace restta::game_data {
namespace {

// Puffergrößen des Lesers fn_4af440 (GetPrivateProfileStringA kürzt auf Größe - 1).
constexpr size_t kFieldBuffer = 0x40;  // Name, LtName, PlatoonName, CurrentLevel, guid (ini_uuid_check_4af3b0)
constexpr size_t kLineBuffer = 0x400;  // Unit%d, unit%d

// Kopfzeilen des Schreibers (Formatstrings 0x56db6c, 0x56db44, 0x56db24, 0x56dac0). l0 und l3 sind gleich bis auf den
// Schlüssel: "//+", 87 mal '-', "+".
const std::string& rule_line() {
    static const std::string s = "//+" + std::string(87, '-') + "+";
    return s;
}
constexpr std::string_view kCopyrightLine = "// Blue Tongue Software (c) 2000";
constexpr std::string_view kGeneratedPrefix = "// Auto-Generated on ";

// Vorgaben des Schreibers für leere Namen (0x56d474, 0x56d7b4, 0x56d460).
constexpr std::string_view kDefaultSaveName = "NoName";
constexpr std::string_view kDefaultLieutenant = "LtName";
constexpr std::string_view kDefaultPlatoon = "PlatName";

Error fail(std::string_view code, const std::string& text) {
    return Error{std::string(code) + ": " + text};
}

void note(Diagnostics* diag, std::string_view code, const std::string& text, int line = 0) {
    if (diag) diag->push_back(Diagnostic{line, std::string(code), text});
}

int hex_value(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

std::string int_text(int64_t v) {
    char buf[24];
    const auto r = std::to_chars(buf, buf + sizeof buf, v);
    return std::string(buf, r.ptr);
}

// ---- Genaue Dezimaldarstellung eines float (für %f) ----

// Natürliche Zahl in Basis 1e9, niedrigste Stelle zuerst.
class BigDec {
public:
    explicit BigDec(uint32_t v) {
        if (v >= kBase) {
            limbs_.push_back(v % kBase);
            limbs_.push_back(v / kBase);
        } else {
            limbs_.push_back(v);
        }
    }
    void mul(uint32_t m) {
        uint64_t carry = 0;
        for (uint32_t& l : limbs_) {
            const uint64_t x = static_cast<uint64_t>(l) * m + carry;
            l = static_cast<uint32_t>(x % kBase);
            carry = x / kBase;
        }
        while (carry) {
            limbs_.push_back(static_cast<uint32_t>(carry % kBase));
            carry /= kBase;
        }
    }
    // Mit 2^n bzw. 5^n malnehmen, in Schritten, die in 32 Bit passen.
    void mul_pow(uint32_t base, int n) {
        const int step = base == 2 ? 29 : 13;  // 2^29, 5^13 < 2^32
        while (n > 0) {
            const int k = std::min(n, step);
            uint32_t m = 1;
            for (int i = 0; i < k; ++i) m *= base;
            mul(m);
            n -= k;
        }
    }
    std::string text() const {
        std::string s = std::to_string(limbs_.back());
        for (size_t i = limbs_.size() - 1; i-- > 0;) {
            const std::string part = std::to_string(limbs_[i]);
            s.append(9 - part.size(), '0');
            s += part;
        }
        return s;
    }

private:
    static constexpr uint32_t kBase = 1000000000u;
    std::vector<uint32_t> limbs_;
};

// Ziffernfolge um eins erhöhen; Überlauf setzt eine '1' davor (true).
bool increment_digits(std::string& d) {
    for (size_t i = d.size(); i-- > 0;) {
        if (d[i] != '9') {
            ++d[i];
            return false;
        }
        d[i] = '0';
    }
    d.insert(d.begin(), '1');
    return true;
}

// Das Original schreibt eine Datei Zeichen für Zeichen im Textmodus "wt": jedes '\n' wird "\r\n".
void append_text_mode(std::vector<uint8_t>& out, std::string_view text) {
    for (const char c : text) {
        if (c == '\n') out.push_back('\r');
        out.push_back(static_cast<uint8_t>(c));
    }
}

std::string name_or_default(const std::string& name, std::string_view def, std::string_view what, Diagnostics* diag) {
    if (!name.empty()) return name;
    // Original: bt_fatal "ARGH! Empty ..." (0x56dc14, 0x56dbf4, 0x56dbd8), dann Vorgabe.
    note(diag, kPltDiagEmptyName, std::string(what) + " leer, geschrieben als " + std::string(def));
    return std::string(def);
}

// ctime-Text aus der Zeile l2 der Rohdatei: alles nach "l2=\"// Auto-Generated on " bis zum nächsten '"', mit
// "\r\n" als '\n' (Gegenstück zum Textmodus des Schreibers). data::Ini trennt die Zeile am '\r' und taugt dafür nicht.
std::string find_created(std::string_view text) {
    const std::string marker = "l2=\"" + std::string(kGeneratedPrefix);
    const size_t at = text.find(marker);
    if (at == std::string_view::npos) return {};
    const size_t begin = at + marker.size();
    const size_t end = text.find('"', begin);
    const std::string_view raw =
        text.substr(begin, end == std::string_view::npos ? std::string_view::npos : end - begin);
    std::string out;
    for (size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '\r' && i + 1 < raw.size() && raw[i + 1] == '\n') continue;
        out += raw[i];
    }
    return out;
}

}  // namespace

std::string_view platoon_error_code(std::string_view error_text) {
    const size_t colon = error_text.find(": ");
    if (colon == std::string_view::npos || error_text.substr(0, 4) != "plt.") return {};
    return error_text.substr(0, colon);
}

uint32_t platoon_checksum(std::span<const uint8_t> bytes) {
    uint32_t sum = 0;
    for (const uint8_t b : bytes) sum += b;
    return sum;
}

bool platoon_checksum_ok(std::span<const uint8_t> file) {
    // ABWEICHUNG: file_verify_checksum 0x403550 liest bei Dateien unter 4 Byte vor dem Puffer; hier ungültig.
    if (file.size() < 4) return false;
    const size_t n = file.size() - 4;
    return load_le32(file.data() + n) == platoon_checksum(file.first(n));
}

std::optional<std::array<uint8_t, 16>> parse_uuid(std::string_view text) {
    // Form wie UuidFromStringA (rpcrt4): 8-4-4-4-12 Hexziffern, genau 36 Zeichen, ohne Klammern (Differenztest unter
    // Windows in tests/game_data/test_platoon_file.cpp).
    if (text.size() != 36) return std::nullopt;
    uint8_t nibbles[32]{};
    int n = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (text[i] != '-') return std::nullopt;
            continue;
        }
        const int v = hex_value(text[i]);
        if (v < 0) return std::nullopt;
        nibbles[n++] = static_cast<uint8_t>(v);
    }
    auto byte_at = [&](int k) { return static_cast<uint8_t>(nibbles[2 * k] << 4 | nibbles[2 * k + 1]); };
    // Textreihenfolge: Data1 (4 Byte), Data2 (2), Data3 (2) als Zahlen, im Speicher little endian; Data4 (8) wie
    // gelesen.
    std::array<uint8_t, 16> u{};
    u[0] = byte_at(3);
    u[1] = byte_at(2);
    u[2] = byte_at(1);
    u[3] = byte_at(0);
    u[4] = byte_at(5);
    u[5] = byte_at(4);
    u[6] = byte_at(7);
    u[7] = byte_at(6);
    for (int k = 8; k < 16; ++k) u[static_cast<size_t>(k)] = byte_at(k);
    return u;
}

std::string format_uuid(const std::array<uint8_t, 16>& u) {
    static constexpr char kHex[] = "0123456789abcdef";
    static constexpr int kOrder[16] = {3, 2, 1, 0, 5, 4, 7, 6, 8, 9, 10, 11, 12, 13, 14, 15};
    std::string s;
    for (int i = 0; i < 16; ++i) {
        if (i == 4 || i == 6 || i == 8 || i == 10) s += '-';
        const uint8_t b = u[static_cast<size_t>(kOrder[i])];
        s += kHex[b >> 4];
        s += kHex[b & 15];
    }
    return s;
}

std::string format_crt_f6(float v) {
    // printf "%f" der CRT im Original (VC6, statisch gelinkt; Gegenprobe msvcrt.dll gleicher Herkunft im Test):
    // _cftof holt über _fltout2 die Ziffern mit $I10_OUTPUT auf 17 gültige Stellen (bei '5' aufwärts gerundet), dann
    // rundet _fptostr diese Ziffernfolge auf die Nachkommastellen, wieder bei '5' aufwärts. Der Aufbau der beiden
    // Stufen ist nach der VC6-CRT vermutet; belegt durch den Differenztest sind große Werte (Nullen nach 17 Stellen),
    // Gleichstände wie 0.0078125 (aufwärts, nicht zur geraden Ziffer) und -0.0 ("-0.000000").
    // ABWEICHUNG: NaN und Unendlich schreibt die CRT als "1.#QNAN0" bzw. "1.#INF00"; das liest %f nur bis '#', der
    // Spielstand wäre unlesbar. Hier "0.000000" (der Schreiber meldet es als Diagnostic).
    if (!std::isfinite(v)) return "0.000000";
    uint32_t bits = 0;
    std::memcpy(&bits, &v, 4);
    const bool negative = (bits >> 31) != 0;
    const uint32_t exp_field = (bits >> 23) & 0xff;
    const uint32_t frac = bits & 0x7fffff;
    const uint32_t mant = exp_field ? (frac | 0x800000u) : frac;
    const int exp2 = exp_field ? static_cast<int>(exp_field) - 150 : -149;

    std::string kept;  // Wert mal 10^6, gerundet, als Ziffern (leer = 0)
    if (mant != 0) {
        // Wert = mant * 2^exp2 = N / 10^k genau.
        BigDec n(mant);
        int k = 0;
        if (exp2 >= 0) {
            n.mul_pow(2, exp2);
        } else {
            n.mul_pow(5, -exp2);
            k = -exp2;
        }
        std::string digits = n.text();
        int point = static_cast<int>(digits.size()) - k;  // Stellen vor dem Komma (negativ: führende Nullen danach)
        if (digits.size() > 17) {
            const bool up = digits[17] >= '5';
            digits.resize(17);
            if (up && increment_digits(digits)) {
                digits.pop_back();
                ++point;
            }
        }
        const int keep = point + 6;  // Ziffern bis zur sechsten Nachkommastelle
        if (keep >= 0) {
            const size_t uk = static_cast<size_t>(keep);
            kept = digits.substr(0, std::min(uk, digits.size()));
            kept.append(uk - kept.size(), '0');
            if (uk < digits.size() && digits[uk] >= '5') increment_digits(kept);
        }
        // keep < 0: die Rundungsstelle liegt hinter der Ausgabe, _fptostr rundet dann nicht (Ergebnis 0).
    }
    const size_t first = kept.find_first_not_of('0');
    kept = first == std::string::npos ? std::string() : kept.substr(first);
    if (kept.size() < 7) kept.insert(0, 7 - kept.size(), '0');
    std::string out = negative ? "-" : "";
    out.append(kept, 0, kept.size() - 6);
    out += '.';
    out.append(kept, kept.size() - 6, 6);
    return out;
}

namespace {

// Prüfsumme der ganzen Datei (ini_uuid_check_4af3b0).
Status check_checksum(std::span<const uint8_t> file) {
    if (platoon_checksum_ok(file)) return Ok{};
    if (file.size() < 4) return fail(kPltChecksum, "Datei kürzer als 4 Byte");
    return fail(kPltChecksum, "gespeicherte Prüfsumme " + int_text(load_le32(file.data() + file.size() - 4)) +
                                  ", berechnet " + int_text(platoon_checksum(file.first(file.size() - 4))));
}

// GUID in [GUID] vorhanden, lesbar und gleich 0x55c830 (ini_uuid_check_4af3b0).
Status check_guid(const data::Ini& ini) {
    const std::string guid = ini.get_string("GUID", "guid", "", kFieldBuffer);
    if (guid.empty()) return fail(kPltNoGuid, "kein Schlüssel guid in [GUID]");
    const auto uuid = parse_uuid(guid);
    if (!uuid) return fail(kPltBadGuid, "guid ist kein UUID-Text: " + guid);
    if (*uuid != kPlatoonGuid) return fail(kPltOldFormat, "guid " + guid + " statt " + format_uuid(kPlatoonGuid));
    return Ok{};
}

// Felder in [Info] und [Platoon] (fn_4af440). GetPrivateProfileStringA liefert die Länge; 0 gilt als fehlend.
Status read_fields(const data::Ini& ini, std::string_view text, PlatoonFile& p, Diagnostics* diag) {
    p.created = find_created(text);
    if (!ini.get("Info", "Name")) note(diag, kPltDiagName, "[Info] Name fehlt, Vorgabe UnNamed");
    p.save_name = ini.get_string("Info", "Name", "UnNamed", kFieldBuffer);
    if (p.save_name.empty()) return fail(kPltField, "[Info] Name leer");
    struct TextField {
        const char* key;
        std::string* out;
    };
    for (const TextField& f : {TextField{"LtName", &p.lieutenant}, TextField{"PlatoonName", &p.platoon_name}}) {
        *f.out = ini.get_string("Platoon", f.key, "", kFieldBuffer);
        if (f.out->empty()) return fail(kPltField, std::string("[Platoon] ") + f.key + " fehlt oder leer");
    }
    // ORIGINAL: GetPrivateProfileIntA mit Vorgabe -1, und -1 gilt als Fehler; ein echtes "Profile=-1" lehnt der Leser
    // darum ebenso ab wie ein fehlendes Feld (Test "game_data: plt -1 in Zahlenfeld").
    p.profile = ini.get_int("Platoon", "Profile", -1);
    if (p.profile == -1) return fail(kPltField, "[Platoon] Profile fehlt oder -1");
    p.insignia = ini.get_int("Platoon", "Insignia", -1);
    if (p.insignia == -1) return fail(kPltField, "[Platoon] Insignia fehlt oder -1");
    p.current_level = ini.get_string("Platoon", "CurrentLevel", "", kFieldBuffer);
    if (p.current_level.empty()) return fail(kPltField, "[Platoon] CurrentLevel fehlt oder leer");
    p.upgrade_points = ini.get_int("Platoon", "UP", -1);
    if (p.upgrade_points == -1) return fail(kPltField, "[Platoon] UP fehlt oder -1");
    return Ok{};
}

// Einheiten: leerer Wert lässt den Platz frei, sonst sscanf mit dem Format 0x56d6a8, genau 29 Felder.
// ABWEICHUNG: Das Original liest Name und Typnamen ohne Breitenangabe in Puffer zu 0x40 Byte (Überlauf bei
// längeren Texten); hier ohne Grenze.
Status read_units(const data::Ini& ini, PlatoonFile& p, Diagnostics* diag) {
    for (int i = 0; i < kPlatoonFileSlots; ++i) {
        const std::string key = "Unit" + int_text(i);
        const std::string line = ini.get_string("Platoon", key, "", kLineBuffer);
        if (line.empty()) continue;
        SavedUnit u;
        data::Scanner s(line);
        s.quoted(u.name).space().u32_wrap(u.flags);
        for (float& f : u.values) s.space().f32(f);
        for (int32_t& x : u.ints_a) s.space().i32(x);
        for (std::string& t : u.type_names) s.space().word(t);
        for (int32_t& x : u.ints_b) s.space().i32(x);
        if (s.result() != 29) {
            return fail(kPltUnit, key + ": " + int_text(s.result()) + " von 29 Feldern lesbar");
        }
        if (!s.at_end()) note(diag, kPltDiagUnitRest, key + ": Text nach Feld 29 übergangen");
        p.units[static_cast<size_t>(i)] = std::move(u);
    }
    return Ok{};
}

// [UPGRADES]: unit0, unit1, ... bis zum ersten leeren Wert, höchstens 214.
void read_upgrades(const data::Ini& ini, PlatoonFile& p, Diagnostics* diag) {
    for (int k = 0; k < kPlatoonMaxUpgrades; ++k) {
        std::string v = ini.get_string("UPGRADES", "unit" + int_text(k), "", kLineBuffer);
        if (v.empty()) break;
        p.upgrades.push_back(std::move(v));
    }
    if (p.upgrades.size() == static_cast<size_t>(kPlatoonMaxUpgrades) &&
        !ini.get_string("UPGRADES", "unit" + int_text(kPlatoonMaxUpgrades), "", kLineBuffer).empty()) {
        note(diag, kPltDiagUpgrades, "[UPGRADES] mehr als 214 Einträge, Rest übergangen");
    }
}

// The value of a Unit line, format 0x56d974.
void append_unit(std::string& t, const SavedUnit& u, int slot, Diagnostics* diag) {
    t += "\"" + u.name + "\" " + int_text(static_cast<int32_t>(u.flags));
    for (const float f : u.values) {
        if (!std::isfinite(f)) note(diag, kPltDiagNotFinite, "Unit" + int_text(slot) + ": Wert nicht endlich");
        t += " " + format_crt_f6(f);
    }
    for (const int32_t x : u.ints_a) t += " " + int_text(x);
    // ABWEICHUNG: Ein leerer Typname würde mit %s nichts schreiben und die Zeile unlesbar machen; er wird wie "kein
    // Typ" als NULL geschrieben.
    for (const std::string& n : u.type_names) t += " " + (n.empty() ? std::string(kNoTypeName) : n);
    for (const int32_t x : u.ints_b) t += " " + int_text(x);
}

}  // namespace

Result<PlatoonFile> parse_platoon(std::span<const uint8_t> file, Diagnostics* diag) {
    // 1. Prüfsumme und GUID (ini_uuid_check_4af3b0).
    if (const Status st = check_checksum(file); !st) return Error{st.error()};
    // GetPrivateProfileStringA liest die ganze Datei samt Prüfsumme; die 4 Byte stehen hinter "[END]\r\n" in einer
    // eigenen Zeile und sind für keinen gelesenen Schlüssel sichtbar. Hier ohne sie, damit Bytes wie '[' oder '=' dort
    // nie einen Abschnitt oder Schlüssel bilden.
    const std::string_view text(reinterpret_cast<const char*>(file.data()), file.size() - 4);
    const data::Ini ini = data::Ini::parse(text);
    if (const Status st = check_guid(ini); !st) return Error{st.error()};
    // 2. Felder, 3. Einheiten, 4. [UPGRADES].
    PlatoonFile p;
    if (const Status st = read_fields(ini, text, p, diag); !st) return Error{st.error()};
    if (const Status st = read_units(ini, p, diag); !st) return Error{st.error()};
    read_upgrades(ini, p, diag);
    read_mod_section(ini, p, diag);
    return p;
}

std::string_view platoon_path(int slot) {
    static constexpr std::string_view kSaves[kSaveSlotCount] = {
        "platoons/sg0.plt", "platoons/sg1.plt", "platoons/sg2.plt", "platoons/sg3.plt",
        "platoons/sg4.plt", "platoons/sg5.plt", "platoons/sg6.plt", "platoons/sg7.plt",
        "platoons/sg8.plt", "platoons/sg9.plt", "platoons/sg10.plt"};
    if (slot >= 0 && slot < kSaveSlotCount) return kSaves[slot];
    if (slot == kSlotInPlay) return "platoons/inplay.plt";
    if (slot == kSlotTraining) return "platoons/training.plt";
    return {};
}

Result<PlatoonFile> load_platoon(const files::FileSystem& fs, int slot, Diagnostics* diag) {
    const std::string_view path = platoon_path(slot);
    if (path.empty()) return fail(kPltMissing, "kein Spielstand-Platz " + int_text(slot));
    // Original: fehlt die Datei, liefert file_verify_checksum 0 und fn_4af440 meldet "checksum invalid" (0x56d890).
    const auto bytes = fs.read_all(path);
    if (!bytes) return fail(kPltMissing, std::string(path) + " fehlt");
    auto r = parse_platoon(*bytes, diag);
    if (!r) return Error{r.error() + " (" + std::string(path) + ")"};
    return r;
}

Status check_platoon_types(const PlatoonFile& p, const UnitTypeLookup& types, Diagnostics* diag) {
    // unit_type_index_by_name_49b890 liefert -1 für unbekannte Namen und für "NULL" (kein Typ dieses Namens).
    auto known = [&](const std::string& name) { return types.index_of(name).has_value(); };
    for (int i = 0; i < kPlatoonFileSlots; ++i) {
        const auto& u = p.units[static_cast<size_t>(i)];
        if (!u) continue;
        const bool base = known(u->type_names[0]);
        if (!base && !known(u->type_names[1]) && !known(u->type_names[2])) {
            note(diag, kPltDiagNoTypes, "Unit" + int_text(i) + ": keine gültigen Grundtypen");
        }
        if (!base) note(diag, kPltDiagNoBase, "Unit" + int_text(i) + ": erster Grundtyp ungültig");
    }
    for (size_t k = 0; k < p.upgrades.size(); ++k) {
        if (!known(p.upgrades[k])) {
            return fail(kPltUpgrade, "unit" + int_text(static_cast<int64_t>(k)) + "=" + p.upgrades[k] + " unbekannt");
        }
    }
    return Ok{};
}

std::vector<uint8_t> write_platoon(const PlatoonFile& p, std::string_view ctime_text, Diagnostics* diag) {
    std::string t;
    t += "[Info]\n";
    t += "l0=\"" + rule_line() + "\"\n";
    t += "l1=\"" + std::string(kCopyrightLine) + "\"\n";
    t += "l2=\"" + std::string(kGeneratedPrefix) + std::string(ctime_text) + "\"\n";
    t += "l3=\"" + rule_line() + "\"\n";
    t += "Name=\"" + name_or_default(p.save_name, kDefaultSaveName, "Name", diag) + "\"\n";
    t += "[GUID]\n";
    t += "guid=" + format_uuid(kPlatoonGuid) + "\n";
    t += "[Platoon]\n";
    t += "LtName=\"" + name_or_default(p.lieutenant, kDefaultLieutenant, "LtName", diag) + "\"\n";
    t += "PlatoonName=\"" + name_or_default(p.platoon_name, kDefaultPlatoon, "PlatoonName", diag) + "\"\n";
    t += "Profile=" + int_text(p.profile) + "\n";
    t += "Insignia=" + int_text(p.insignia) + "\n";
    t += "CurrentLevel=\"" + p.current_level + "\"\n";
    t += "UP=" + int_text(p.upgrade_points) + "\n";
    for (int i = 0; i < kPlatoonFileSlots; ++i) {
        const auto& u = p.units[static_cast<size_t>(i)];
        // Leerer Name ergibt "Unit%d=" wie im Original (sonst läse "%[^\"]" nichts und der Zug wäre unlesbar).
        const bool named = u && !u->name.empty();
        // A slot of the original has its line even when empty, one of a bigger platoon only with a soldier.
        if (i >= kPlatoonUnitSlots && !named) continue;
        t += "Unit" + int_text(i) + "=";
        if (named) append_unit(t, *u, i, diag);
        t += "\n";
    }
    t += "[UPGRADES]\n";
    for (size_t k = 0; k < p.upgrades.size(); ++k) {
        t += "unit" + int_text(static_cast<int64_t>(k)) + "=" + p.upgrades[k] + "\n";
    }
    write_mod_section(t, p);
    t += "[END]\n";

    std::vector<uint8_t> out;
    out.reserve(t.size() + t.size() / 16 + 4);
    append_text_mode(out, t);
    const uint32_t sum = platoon_checksum(out);
    out.resize(out.size() + 4);
    store_le32(out.data() + out.size() - 4, sum);
    return out;
}

Status save_platoon(files::FileSystem& fs, int slot, const PlatoonFile& p, std::string_view ctime_text) {
    const std::string_view path = platoon_path(slot);
    if (path.empty()) return fail(kPltMissing, "kein Spielstand-Platz " + int_text(slot));
    const std::vector<uint8_t> bytes = write_platoon(p, ctime_text);
    if (!fs.write_all(path, bytes)) return Error{"Schreiben fehlgeschlagen: " + std::string(path)};
    return Ok{};
}

std::string ctime_text(const std::tm& t) {
    static constexpr std::string_view kDays[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    static constexpr std::string_view kMonths[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                                     "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    auto two = [](int v) {
        const std::string s = int_text(v);
        return s.size() < 2 ? "0" + s : s;
    };
    const std::string_view day = t.tm_wday >= 0 && t.tm_wday < 7 ? kDays[t.tm_wday] : "???";
    const std::string_view month = t.tm_mon >= 0 && t.tm_mon < 12 ? kMonths[t.tm_mon] : "???";
    return std::string(day) + " " + std::string(month) + " " + two(t.tm_mday) + " " + two(t.tm_hour) + ":" +
           two(t.tm_min) + ":" + two(t.tm_sec) + " " + int_text(1900 + static_cast<int64_t>(t.tm_year)) + "\n";
}

}  // namespace restta::game_data

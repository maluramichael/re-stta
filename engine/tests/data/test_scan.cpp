// Tests für data/scan.h: Leseregeln der MSVC-CRT. Erwartete Werte gemessen am 30.11.2026 mit sscanf aus msvcrt.dll
// (Windows 11) und, wo das Original abweicht, aus dem Code der CRT in StarshipTroopers.exe (Adressen in scan.h).
// Unter Windows zusätzlich Differenztests gegen msvcrt.dll (sscanf, fopen/fread) und gegen die UCRT des Builds.
#include "test.h"

#include "core/random.h"
#include "data/scan.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>

#ifdef _WIN32
#include <windows.h>

#include <cstdio>
#endif

using namespace restta::data;

namespace {

uint32_t float_bits(float f) {
    uint32_t b;
    std::memcpy(&b, &f, sizeof b);
    return b;
}

// Liest mit scan_i32_wrap und liefert den Wert, ok und die Zahl verbrauchter Zeichen.
struct IntResult {
    bool ok = false;
    uint32_t value = 0;
    size_t used = 0;
};
IntResult read_int(std::string_view s) {
    IntResult r;
    std::string_view in = s;
    r.ok = scan_i32_wrap(in, r.value);
    r.used = s.size() - in.size();
    return r;
}

struct FloatResult {
    bool ok = false;
    uint32_t bits = 0;
    size_t used = 0;
};
FloatResult read_float(std::string_view s, detail::FloatRounding rounding = detail::FloatRounding::Original) {
    FloatResult r;
    std::string_view in = s;
    float f = 0;
    r.ok = detail::scan_float(in, f, rounding);
    r.bits = float_bits(f);
    r.used = s.size() - in.size();
    return r;
}

}  // namespace

TEST("data: scan_i32_wrap liest %d mit Überlauf als Bitmuster") {
    // Befund: 3758161984 ist genau 0xE0010040 (kleiner als 2^32, also gar kein Überlauf). Die Angabe 0xE0000040 in
    // dateien-formate.md 5 ist verrechnet. Gemessen: sscanf von UCRT und msvcrt.dll, GetPrivateProfileIntA.
    auto r = read_int("3758161984");
    CHECK(r.ok);
    CHECK_EQ(r.value, 0xE0010040u);
    CHECK_EQ(r.used, size_t{10});
    CHECK_EQ(read_int("99999999999").value, 0x4876E7FFu);
    CHECK_EQ(read_int("4294967295").value, 0xFFFFFFFFu);
    CHECK_EQ(read_int("4294967296").value, 0u);
    CHECK_EQ(read_int("-2147483649").value, 0x7FFFFFFFu);
    // ORIGINAL: auch bei mehr als 20 Ziffern mod 2^32 (msvcrt.dll und 0x54fe69); die UCRT sättigt hier auf 0xFFFFFFFF.
    CHECK_EQ(read_int("12345678901234567890123").value, 0x714244CBu);
    CHECK_EQ(read_int("00000000000000000000000000000000000000001").value, 1u);
    r = read_int("  -12x");
    CHECK(r.ok);
    CHECK_EQ(r.value, 0xFFFFFFF4u);
    CHECK_EQ(r.used, size_t{5});
    CHECK_EQ(read_int("\x0b\x0c\r\n 7").value, 7u);
    CHECK_EQ(read_int("-0").value, 0u);
    r = read_int("0x10");
    CHECK_EQ(r.value, 0u);
    CHECK_EQ(r.used, size_t{1});
    CHECK_EQ(read_int("1e5").used, size_t{1});
    for (const char* bad : {"+-5", "-", "+", "", "   ",
                            "\x1a"
                            "5",
                            "\xa0"
                            "5",
                            "x1"}) {
        std::string_view in = bad;
        uint32_t v = 123;
        CHECK(!scan_i32_wrap(in, v));
        CHECK_EQ(in.size(), std::strlen(bad));  // bei Fehler unverändert
        CHECK_EQ(v, 123u);
    }
    // Nullbyte beendet die Eingabe wie bei sscanf.
    r =
        read_int(std::string_view("12\0"
                                  "34",
                                  5));
    CHECK_EQ(r.value, 12u);
    CHECK_EQ(r.used, size_t{2});
    std::string_view in = " -5 7";
    int32_t a = 0, b = 0;
    CHECK(scan_i32(in, a) && scan_i32(in, b));
    CHECK_EQ(a, -5);
    CHECK_EQ(b, 7);
    CHECK(in.empty());
}

TEST("data: scan_float liest %f wie die CRT des Originals") {
    struct Case {
        const char* text;
        bool ok;
        uint32_t bits;
        size_t used;
    };
    // Werte aus msvcrt.dll, wo nicht anders vermerkt.
    const Case cases[] = {
        {"1.5", true, 0x3fc00000u, 3},
        {"0.1", true, 0x3dcccccdu, 3},
        {"-.5", true, 0xbf000000u, 3},
        {"1.e2", true, 0x42c80000u, 4},
        {"  +2.5e+1x", true, 0x41c80000u, 9},
        {"1E5", true, 0x47c35000u, 3},
        {"1.5E-3", true, 0x3ac49ba6u, 6},
        {"-0", true, 0x80000000u, 2},
        {"00000.000001", true, 0x358637bdu, 12},
        // ORIGINAL: 'e' nach Ziffern wird auch ohne Exponentziffern verbraucht (UCRT: Fehler).
        {"1e", true, 0x3f800000u, 2},
        {"1e+", true, 0x3f800000u, 3},
        {"1e-", true, 0x3f800000u, 3},
        {"1ex", true, 0x3f800000u, 2},
        // Kein inf, nan, Hex (UCRT liest sie), kein 'd' als Exponent, Dezimalzeichen immer '.'.
        {"inf", false, 0, 0},
        {"nan", false, 0, 0},
        {"0x1p3", true, 0x00000000u, 1},
        {"1d5", true, 0x3f800000u, 1},
        {"2,5", true, 0x40000000u, 1},
        {".", false, 0, 0},
        {".e1", false, 0, 0},
        {"e5", false, 0, 0},
        {"-e5", false, 0, 0},
        {"", false, 0, 0},
        {"  ", false, 0, 0},
        // Grenzen: Überlauf zu inf, Gleichstand bei FLT_MAX bleibt unten.
        {"1e39", true, 0x7f800000u, 4},
        {"-1e39", true, 0xff800000u, 5},
        {"3.4028235e38", true, 0x7f7fffffu, 12},
        {"3.4028236e38", true, 0x7f800000u, 12},
        {"340282356779733661637539395458142568448", true, 0x7f7fffffu, 39},
        {"1e99999999999", true, 0x7f800000u, 13},
        {"1e-99999999999", true, 0x00000000u, 14},
        // ORIGINAL: Gleichstand rundet zur Null hin (UCRT: zur geraden Zahl, 0x4b800002 usw.).
        {"16777217", true, 0x4b800000u, 8},
        {"16777219", true, 0x4b800001u, 8},
        {"-16777219", true, 0xcb800001u, 9},
        {"9420049.5", true, 0x4b0fbd11u, 9},
        {"1.5e10", true, 0x505f8475u, 6},
        // ORIGINAL: mehr als 24 Ziffern werden gekürzt, das Ergebnis liegt dann auf dem Gleichstand (UCRT 0x3f800001).
        {"1.0000000596046447753906250001", true, 0x3f800000u, 30},
        {"16777219.00000000000000006", true, 0x4b800001u, 26},
        // ORIGINAL: unnormalisierte Werte doppelt gerundet (UCRT: 1e-45 -> 1, 2.2e-45 -> 2, 1.1754943e-38 -> 0x800000).
        {"1e-45", true, 0x00000000u, 5},
        {"-1e-45", true, 0x80000000u, 6},
        {"1.4e-45", true, 0x00000001u, 7},
        {"2.2e-45", true, 0x00000001u, 7},
        {"2.9e-45", true, 0x00000002u, 7},
        {"1.1754943e-38", true, 0x007fffffu, 13},
        {"1e-40", true, 0x000116c2u, 5},
        {"1.2e-38", true, 0x0082ab1eu, 7},
    };
    for (const Case& c : cases) {
        const FloatResult r = read_float(c.text);
        if (r.ok != c.ok || (c.ok && (r.bits != c.bits || r.used != c.used))) {
            test::fail(__FILE__, __LINE__,
                       std::string("scan_float(\"") + c.text + "\"): ok=" + std::to_string(r.ok) +
                           " bits=" + std::to_string(r.bits) + " used=" + std::to_string(r.used) +
                           ", erwartet bits=" + std::to_string(c.bits) + " used=" + std::to_string(c.used));
        }
    }
    std::string_view in = "1.25 -3";
    float a = 0, b = 0;
    CHECK(scan_float(in, a) && scan_float(in, b));
    CHECK_EQ(a, 1.25f);
    CHECK_EQ(b, -3.0f);
    CHECK(in.empty());
}

TEST("data: scan_float rundet wie 0x556b4e (Bit unter dem Rundungsbit zählt nicht)") {
    // ORIGINAL: 0x556b4e ruft 0x556aaf mit Rundungsbit + 1, und 0x556aaf prüft nur Bits unterhalb dieser Stelle
    // (Disassembly der Exe). 33554435 = 2^25 + 3: Rundungsbit und das Bit darunter gesetzt, sonst nichts. Das
    // Original rundet ab, msvcrt.dll und die UCRT runden auf.
    CHECK_EQ(read_float("33554435").bits, 0x4c000000u);
    CHECK_EQ(read_float("33554435", detail::FloatRounding::Msvcrt).bits, 0x4c000001u);
    // Rundungsbit mit tieferem Bit rundet in beiden Fällen auf.
    CHECK_EQ(read_float("33554437").bits, 0x4c000001u);
    CHECK_EQ(read_float("67108871").bits, 0x4c800001u);
    CHECK_EQ(read_float("67108871", detail::FloatRounding::Msvcrt).bits, 0x4c800001u);
    // Text direkt (wie _atoflt): Vorzeichen, Exponent mit Nullen.
    CHECK_EQ(detail::float_bits_from_text("-1.5e00001", detail::FloatRounding::Original), 0xc1700000u);
}

TEST("data: scan_float begrenzt den Zahlentext auf 0x15d Zeichen") {
    // conv_fp in 0x54fe69: Breite 0x15d, Vorzeichen zählt nicht mit.
    const std::string digits(400, '1');
    const FloatResult r = read_float("-" + digits);
    CHECK(r.ok);
    CHECK_EQ(r.used, size_t{1 + 0x15d});
}

TEST("data: scan_quoted und scan_word wie %[^\"] und %s") {
    std::string s;
    std::string_view in = "\"abc def\" 5";
    CHECK(scan_quoted(in, s));
    CHECK_EQ(s, std::string("abc def"));
    CHECK_EQ(in, std::string_view(" 5"));
    in = "\"\" 5";
    CHECK(!scan_quoted(in, s));
    CHECK_EQ(in.size(), size_t{4});
    in = "\"abc";  // ohne schließendes Anführungszeichen: Zuweisung zählt (sscanf liefert 1)
    CHECK(scan_quoted(in, s));
    CHECK_EQ(s, std::string("abc"));
    CHECK(in.empty());
    in = "  \"x\"";  // kein Leerraum vor dem Literal
    CHECK(!scan_quoted(in, s));
    in = "abc";
    CHECK(!scan_quoted(in, s));

    in = "\"abc def\" 5";
    CHECK(scan_word(in, s));
    CHECK_EQ(s, std::string("\"abc"));
    CHECK_EQ(in, std::string_view(" def\" 5"));
    in = "\x0b ab\x1a"
         "c d";
    CHECK(scan_word(in, s));
    CHECK_EQ(s, std::string("ab\x1a"
                            "c"));
    in = "a\xa0"
         "b c";
    CHECK(scan_word(in, s));
    CHECK_EQ(s, std::string("a\xa0"
                            "b"));
    in = "   ";
    CHECK(!scan_word(in, s));
    CHECK_EQ(in.size(), size_t{3});

    in = "  x";
    skip_space(in);
    CHECK_EQ(in, std::string_view("x"));
    CHECK(scan_literal(in, 'x'));
    CHECK(!scan_literal(in, 'x'));
}

TEST("data: text_mode wie fopen rt") {
    CHECK_EQ(text_mode("a\r\nb\rc\n\r\nd\x1a"
                       "e"),
             std::string("a\nb\rc\n\nd"));
    CHECK_EQ(text_mode("\r\r\n"), std::string("\r\n"));
    CHECK_EQ(text_mode("x\r"), std::string("x\r"));
    CHECK_EQ(text_mode("\r\x1a\n"), std::string("\r"));
    CHECK_EQ(text_mode(std::string_view("a\0b", 3)), std::string("a\0b", 3));
}

// Früher detail::CrtScanner in game/units/attr_table.h (Welle 2), jetzt data::Scanner.
TEST("data: Scanner liest wie %d und %f nacheinander") {
    Scanner a("3.5  -.5e1 1e +7 1e-1x");
    int32_t i = 0;
    float f[4] = {};
    a.i32(i).f32(f[0]).f32(f[1]).f32(f[2]);
    CHECK_EQ(i, 3);
    CHECK_EQ(f[0], 0.5f);  // ".5" nach der 3
    CHECK_EQ(f[1], -5.0f);
    CHECK_EQ(f[2], 1.0f);  // "1e": 'e' verbraucht, Wert 1
    a.i32(i).f32(f[3]);
    CHECK_EQ(i, 7);
    CHECK_NEAR(f[3], 0.1, 1e-7);
    CHECK_EQ(a.fields(), 6);
    a.i32(i);  // 'x'
    CHECK(a.failed());
    CHECK(!a.input_end());
    CHECK_EQ(a.result(), 6);
    CHECK_EQ(a.rest(), std::string_view("x"));

    Scanner b("  \r\n");
    b.i32(i);
    CHECK(b.input_end());
    CHECK_EQ(b.result(), -1);  // Zeile nur aus Leerraum: sscanf liefert EOF
    CHECK(b.at_end());
    Scanner c("-");
    c.i32(i);
    CHECK(c.input_end());
    Scanner e(".x");
    e.f32(f[0]);
    CHECK(e.failed());
    CHECK(!e.input_end());
    CHECK_EQ(e.result(), 0);
}

TEST("data: Scanner mit Literalen, %c und %s") {
    char ch = 0;
    int32_t id = 0;
    float x = 0, y = 0;
    std::string w;
    Scanner s("  N 12 ( 1.5 ,-2 ) rest");
    s.space().chr(ch).i32(id).space().literal('(').f32(x).space().literal(',').f32(y).space().literal(')').word(w);
    CHECK_EQ(s.fields(), 5);
    CHECK_EQ(ch, 'N');
    CHECK_EQ(id, 12);
    CHECK_EQ(x, 1.5f);
    CHECK_EQ(y, -2.0f);
    CHECK_EQ(w, std::string("rest"));
    CHECK(s.at_end());

    Scanner t("N 1 (");
    t.space().chr(ch).i32(id).space().literal('(').f32(x);
    CHECK_EQ(t.fields(), 2);
    CHECK(t.input_end());
    CHECK_EQ(t.result(), 2);  // Ende nach Zuweisungen: Zahl der Zuweisungen, nicht EOF

    Scanner u("Count = 4");
    uint32_t n = 0;
    u.space().literal("Count").space().literal('=').u32_wrap(n);
    CHECK_EQ(u.fields(), 1);
    CHECK_EQ(n, 4u);
    Scanner v("Coun");
    v.space().literal("Count");
    CHECK(v.failed());
    CHECK(v.input_end());
    CHECK_EQ(v.result(), -1);
}

#ifdef _WIN32

namespace {

using SscanfFn = int(__cdecl*)(const char*, const char*, ...);
using FopenFn = void*(__cdecl*)(const char*, const char*);
using FreadFn = size_t(__cdecl*)(void*, size_t, size_t, void*);
using FcloseFn = int(__cdecl*)(void*);

struct Msvcrt {
    SscanfFn sscanf = nullptr;
    FopenFn fopen = nullptr;
    FreadFn fread = nullptr;
    FcloseFn fclose = nullptr;
};

const Msvcrt& msvcrt() {
    static const Msvcrt m = [] {
        Msvcrt r;
        if (HMODULE h = LoadLibraryA("msvcrt.dll")) {
            r.sscanf = reinterpret_cast<SscanfFn>(GetProcAddress(h, "sscanf"));
            r.fopen = reinterpret_cast<FopenFn>(GetProcAddress(h, "fopen"));
            r.fread = reinterpret_cast<FreadFn>(GetProcAddress(h, "fread"));
            r.fclose = reinterpret_cast<FcloseFn>(GetProcAddress(h, "fclose"));
        }
        return r;
    }();
    return m;
}

std::string random_text(restta::MsvcRand& rnd, std::string_view alphabet, int max_len) {
    std::string s;
    const int n = rnd.next() % (max_len + 1);
    for (int i = 0; i < n; ++i) s += alphabet[static_cast<size_t>(rnd.next()) % alphabet.size()];
    return s;
}

std::string random_digits(restta::MsvcRand& rnd, int n) {
    std::string s;
    for (int i = 0; i < n; ++i) s += static_cast<char>('0' + rnd.next() % 10);
    return s;
}

// Zahlentext mit Struktur: Vorzeichen, Ziffern, Punkt, Exponent, gelegentlich Müll am Ende.
std::string random_number(restta::MsvcRand& rnd) {
    std::string s;
    if (rnd.next() % 4 == 0) s += " \t\n"[rnd.next() % 3];
    if (rnd.next() % 3 == 0) s += "+-"[rnd.next() % 2];
    const int kind = rnd.next() % 4;
    if (kind == 0) {
        // große ganze Zahlen: Gleichstände zwischen zwei floats sind hier häufig
        s += random_digits(rnd, 8 + rnd.next() % 4);
        if (rnd.next() % 2) s += ".0";
    } else {
        const int n = 1 + rnd.next() % (kind == 3 ? 30 : 12);
        const int dot = rnd.next() % (n + 2);
        const std::string d = random_digits(rnd, n);
        s += d.substr(0, static_cast<size_t>(std::min(dot, n)));
        if (dot <= n) s += '.';
        if (dot < n) s += d.substr(static_cast<size_t>(dot));
    }
    if (rnd.next() % 3 == 0) {
        s += "eE"[rnd.next() % 2];
        if (rnd.next() % 2) s += "+-"[rnd.next() % 2];
        const int range = kind == 3 ? 120 : 50;
        s += std::to_string(rnd.next() % range);
    }
    if (rnd.next() % 5 == 0) s += "x.e+-1 "[rnd.next() % 7];
    return s;
}

}  // namespace

TEST("data: scan_i32_wrap gegen sscanf %d (msvcrt.dll, UCRT)") {
    const Msvcrt& ms = msvcrt();
    if (!ms.sscanf) SKIP("msvcrt.dll ohne sscanf");
    restta::MsvcRand rnd(20261130);
    int compared = 0, mismatches = 0, ucrt_compared = 0;
    for (int i = 0; i < 200000; ++i) {
        std::string s = i % 2 ? random_text(rnd,
                                            " \t\n+-0123456789012345678901234567890x\x1a"
                                            "a",
                                            28)
                              : random_number(rnd);
        unsigned v = 0xdeadbeefu;
        int n = -1;
        const int r = ms.sscanf(s.c_str(), "%d%n", &v, &n);
        const IntResult mine = read_int(s);
        ++compared;
        const bool same = (r == 1) == mine.ok && (r != 1 || (v == mine.value && static_cast<size_t>(n) == mine.used));
        if (!same && ++mismatches <= 10)
            test::fail(__FILE__, __LINE__, "msvcrt %d '" + s + "': r=" + std::to_string(r) + " v=" + std::to_string(v));
        // UCRT: gleich, solange der Betrag unter 2^63 bleibt (darüber sättigt sie, gemessen: 19 Ziffern ab 9.3e18).
        const size_t first = s.find_first_of("123456789");
        size_t run = 0;
        while (first != std::string::npos && first + run < s.size() && s[first + run] >= '0' && s[first + run] <= '9')
            ++run;
        if (run < 19) {
            int u = 0;
            int un = -1;
            const int ur = std::sscanf(s.c_str(), "%d%n", &u, &un);
            if (ur == 1 && mine.ok) {
                ++ucrt_compared;
                if (static_cast<uint32_t>(u) != mine.value || static_cast<size_t>(un) != mine.used)
                    test::fail(__FILE__, __LINE__, "UCRT %d '" + s + "'");
            }
        }
    }
    CHECK_EQ(mismatches, 0);
    std::printf("    %d Eingaben gegen msvcrt.dll, %d davon auch gegen die UCRT\n", compared, ucrt_compared);
}

TEST("data: scan_float gegen sscanf %f (msvcrt.dll)") {
    const Msvcrt& ms = msvcrt();
    if (!ms.sscanf) SKIP("msvcrt.dll ohne sscanf");
    restta::MsvcRand rnd(4711);
    int compared = 0, mismatches = 0, original_differs = 0;
    auto compare = [&](const std::string& s) {
        float f = -999.0f;
        int n = -1;
        const int r = ms.sscanf(s.c_str(), "%f%n", &f, &n);
        const FloatResult mine = read_float(s, detail::FloatRounding::Msvcrt);
        ++compared;
        const bool same =
            (r == 1) == mine.ok && (r != 1 || (float_bits(f) == mine.bits && static_cast<size_t>(n) == mine.used));
        if (!same && ++mismatches <= 20) {
            test::fail(__FILE__, __LINE__,
                       "msvcrt %f '" + s + "': r=" + std::to_string(r) + " bits=" + std::to_string(float_bits(f)) +
                           " n=" + std::to_string(n) + " | eigen ok=" + std::to_string(mine.ok) +
                           " bits=" + std::to_string(mine.bits) + " used=" + std::to_string(mine.used));
        }
        if (mine.ok && read_float(s).bits != mine.bits) ++original_differs;
    };
    for (const char* s : {"1.5",
                          "1e",
                          "1e+",
                          "1e-",
                          "1ex",
                          ".",
                          "-.5",
                          ".e1",
                          "1.e2",
                          "inf",
                          "nan",
                          "0x1p3",
                          "1e39",
                          "-1e39",
                          "1e-46",
                          "1e-45",
                          "7e-46",
                          "8e-46",
                          "-0",
                          "3.4028235e38",
                          "3.4028236e38",
                          "340282356779733661637539395458142568448",
                          "1.17549435e-38",
                          "0.1",
                          "16777217",
                          "  +2.5e+1x",
                          "1e99999999999",
                          "1e-99999999999",
                          "00000.000001",
                          "1.00000005960464477539062",
                          "1.0000000596046447753906250001",
                          "infinity",
                          "-e5",
                          "e5",
                          "1E5",
                          "1.5E-3",
                          "1d5",
                          "2,5",
                          "16777219.0",
                          "167772170e-1",
                          "1e-40",
                          "1.2e-38",
                          "1.1754942e-38",
                          "1.1754943e-38",
                          "5e-39",
                          "2.2e-45",
                          "4.3e-45",
                          "1.4e-45",
                          "33554435",
                          "16777219.00000000000000006",
                          "16777219.0000000000000006",
                          "0.000000000000000000001234567890123456789012",
                          "123456789012345678901234567",
                          "9999999999999999999999999",
                          "1e4096",
                          "1e-4096",
                          "1e5200",
                          "1e5201",
                          "1e-5201",
                          "0e99999",
                          "0.0e-99999"})
        compare(s);
    {
        // ORIGINAL: Die CRT des Originals begrenzt den Zahlentext auf 0x15d Zeichen (conv_fp in 0x54fe69), msvcrt.dll
        // liest weiter (gemessen: 400 Ziffern ganz). Wert und Ende vergleichen, wo beide gleich weit lesen.
        const std::string s(400, '7');
        float f = 0;
        int n = -1;
        CHECK_EQ(ms.sscanf(s.c_str(), "%f%n", &f, &n), 1);
        CHECK_EQ(n, 400);
        CHECK_EQ(read_float(s).used, size_t{0x15d});
        CHECK_EQ(read_float(s).bits, float_bits(f));  // beides inf
        compare(std::string(0x15d, '7'));
        compare("0." + std::string(0x15d - 3, '0') + "1");
    }
    for (int i = 0; i < 300000; ++i) {
        compare(i % 3 == 0 ? random_text(rnd, " +-.eE0123456789012345678901234567890", 24) : random_number(rnd));
    }
    CHECK_EQ(mismatches, 0);
    std::printf("    %d Eingaben gleich msvcrt.dll; Rundung des Originals weicht bei %d davon ab (0x556aaf)\n",
                compared - mismatches, original_differs);
}

TEST("data: scan_float gegen sscanf %f der UCRT ohne Gleichstände") {
    // Höchstens 7 Ziffern ohne Exponent: Wert < 2^24 mit endlicher Dezimalform, daher nie genau zwischen zwei floats
    // und nie unnormalisiert. Dort müssen Original, msvcrt und die IEEE-genaue UCRT übereinstimmen.
    restta::MsvcRand rnd(99);
    int compared = 0;
    for (int i = 0; i < 100000; ++i) {
        const int n = 1 + rnd.next() % 7;
        const std::string d = random_digits(rnd, n);
        const int dot = rnd.next() % (n + 1);
        const std::string s = (rnd.next() % 2 ? "-" : "") + d.substr(0, static_cast<size_t>(dot)) + "." +
                              d.substr(static_cast<size_t>(dot));
        float f = -999.0f;
        int un = -1;
        const int r = std::sscanf(s.c_str(), "%f%n", &f, &un);
        const FloatResult mine = read_float(s);
        if (r != 1) {
            CHECK(!mine.ok);
            continue;
        }
        ++compared;
        if (float_bits(f) != mine.bits || static_cast<size_t>(un) != mine.used) {
            test::fail(__FILE__, __LINE__, "UCRT %f '" + s + "'");
            break;
        }
    }
    std::printf("    %d Eingaben gleich der UCRT\n", compared);
}

TEST("data: scan_quoted und scan_word gegen sscanf (msvcrt.dll)") {
    const Msvcrt& ms = msvcrt();
    if (!ms.sscanf) SKIP("msvcrt.dll ohne sscanf");
    restta::MsvcRand rnd(7);
    int mismatches = 0;
    for (int i = 0; i < 50000; ++i) {
        const std::string s = random_text(rnd, "\"\" ab\t\x1a\xa0\n", 12);
        for (int which = 0; which < 2; ++which) {
            char buf[64];
            std::strcpy(buf, "UNSET");
            int n = -1;
            const int r =
                which == 0 ? ms.sscanf(s.c_str(), "\"%[^\"]\"%n", buf, &n) : ms.sscanf(s.c_str(), "%s%n", buf, &n);
            std::string_view in = s;
            std::string out;
            const bool ok = which == 0 ? scan_quoted(in, out) : scan_word(in, out);
            const size_t used = s.size() - in.size();
            bool same = (r == 1) == ok;
            if (same && ok) {
                same = out == buf;
                // Ohne schließendes Anführungszeichen setzt sscanf %n nicht; scan_quoted steht dann am Ende.
                same = same && (n == -1 ? used == s.size() : used == static_cast<size_t>(n));
            }
            if (!same && ++mismatches <= 10)
                test::fail(__FILE__, __LINE__, "'" + s + "' Form " + std::to_string(which));
        }
    }
    CHECK_EQ(mismatches, 0);
}

TEST("data: text_mode gegen fopen rt (msvcrt.dll, UCRT)") {
    const Msvcrt& ms = msvcrt();
    if (!ms.fopen || !ms.fread || !ms.fclose) SKIP("msvcrt.dll ohne fopen/fread");
    const std::string dir = test::temp_dir("scan_text_mode");
    restta::MsvcRand rnd(3);
    int mismatches = 0;
    for (int i = 0; i < 300; ++i) {
        std::string raw = random_text(rnd, "a\r\n\x1a\r\nb", 40);
        if (i == 0) raw = std::string(5000, '\r') + "\n" + std::string(5000, 'x') + "\r";  // über Puffergrenzen
        const std::string path = dir + "t" + std::to_string(i) + ".txt";
        std::FILE* f = std::fopen(path.c_str(), "wb");
        REQUIRE(f);
        std::fwrite(raw.data(), 1, raw.size(), f);
        std::fclose(f);
        std::string got_ms, got_ucrt;
        char buf[4096];
        if (void* mf = ms.fopen(path.c_str(), "rt")) {
            for (size_t n; (n = ms.fread(buf, 1, sizeof buf, mf)) > 0;) got_ms.append(buf, n);
            ms.fclose(mf);
        }
        if (std::FILE* uf = std::fopen(path.c_str(), "rt")) {
            size_t n = 0;
            do {
                n = std::fread(buf, 1, sizeof buf, uf);
                got_ucrt.append(buf, n);
            } while (n > 0 && std::feof(uf) == 0 && std::ferror(uf) == 0);
            std::fclose(uf);
        }
        const std::string mine = text_mode(raw);
        if ((mine != got_ms || mine != got_ucrt) && ++mismatches <= 5)
            test::fail(__FILE__, __LINE__, "Fall " + std::to_string(i));
    }
    CHECK_EQ(mismatches, 0);
}

// Gleich oder ein Bit Abstand: msvcrt.dll rundet in wenigen Fällen anders als das Original (detail::FloatRounding).
static bool same_float(float a, float b) {
    uint32_t x = 0, y = 0;
    std::memcpy(&x, &a, 4);
    std::memcpy(&y, &b, 4);
    return x == y || x + 1 == y || y + 1 == x;
}

// Rückgabewert (auch -1) und Werte des Scanners gegen sscanf aus msvcrt.dll, mit dem N-Format der Wegnetz-Datei
// (0x48c040) und einem Format mit Wort und Literal am Ende.
TEST("data: Scanner gegen sscanf (msvcrt.dll)") {
    const Msvcrt& ms = msvcrt();
    if (!ms.sscanf) SKIP("msvcrt.dll ohne sscanf");
    restta::MsvcRand rnd(3251);
    int mismatches = 0;
    for (int i = 0; i < 100000; ++i) {
        const std::string s = random_text(rnd, " \t\r\nNL()+-.,=ab0123456789e", 24);
        {
            char c = 0, mc = 0;
            int32_t a = 0, b = 0, ma = 0, mb = 0;
            float x = 0, y = 0, z = 0, r = 0, mx = 0, my = 0, mz = 0, mr = 0;
            const int want = ms.sscanf(s.c_str(), " %c %d %d ( %f , %f , %f ) %f ", &mc, &ma, &mb, &mx, &my, &mz, &mr);
            Scanner sc(s);
            sc.space()
                .chr(c)
                .i32(a)
                .i32(b)
                .space()
                .literal('(')
                .f32(x)
                .space()
                .literal(',')
                .f32(y)
                .space()
                .literal(',')
                .f32(z)
                .space()
                .literal(')')
                .f32(r)
                .space();
            bool same = sc.result() == want;
            const int n = sc.fields();
            if (same && n >= 1) same = c == mc;
            if (same && n >= 2) same = a == ma;
            if (same && n >= 3) same = b == mb;
            if (same && n >= 4) same = same_float(x, mx);
            if (same && n >= 5) same = same_float(y, my);
            if (same && n >= 6) same = same_float(z, mz);
            if (same && n >= 7) same = same_float(r, mr);
            if (!same && ++mismatches <= 10)
                test::fail(__FILE__, __LINE__,
                           "N-Format '" + s + "': sscanf " + std::to_string(want) + ", Scanner " +
                               std::to_string(sc.result()));
        }
        {
            char buf[64];
            int32_t a = 0, ma = 0;
            const int want = ms.sscanf(s.c_str(), " %d %s =", &ma, buf);
            std::string w;
            Scanner sc(s);
            sc.space().i32(a).word(w).space().literal('=');
            bool same = sc.result() == want;
            if (same && sc.fields() >= 1) same = a == ma;
            if (same && sc.fields() >= 2) same = w == buf;
            if (!same && ++mismatches <= 10)
                test::fail(__FILE__, __LINE__,
                           "Wort-Format '" + s + "': sscanf " + std::to_string(want) + ", Scanner " +
                               std::to_string(sc.result()));
        }
    }
    CHECK_EQ(mismatches, 0);
}

#endif  // _WIN32

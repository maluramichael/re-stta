// Leseregeln der MSVC-CRT (Belege in scan.h). Eigene Umsetzung der Rechenwege, keine Adressen, keine Kopie.
#include "data/scan.h"

#include <cstring>

namespace restta::data {

namespace {

// Zeichen an Stelle i oder -1 am Ende; ein Nullbyte zählt als Ende (C-String bei sscanf).
int peek(std::string_view in, size_t i) {
    if (i >= in.size() || in[i] == '\0') return -1;
    return static_cast<unsigned char>(in[i]);
}

bool is_digit(int c) {
    return c >= '0' && c <= '9';
}

size_t skip_space_at(std::string_view in, size_t i) {
    for (int c = peek(in, i); c != -1 && crt_isspace(static_cast<char>(c)); c = peek(in, ++i)) {
    }
    return i;
}

// ---- 12-Byte-Gleitkommawert der CRT (Zwischenformat von 0x55768d) ----
//
// Mantisse 80 Bit mit ausdrücklicher führender Eins: w[4] oben (Bit 15 = Eins), w[0] unten. w[5]: Vorzeichen in
// Bit 15, Exponent mit Versatz 0x3fff. Wert = Mantisse * 2^(Exponent - 0x3fff - 79).
struct Ext80 {
    uint16_t w[6] = {};
};

bool mantissa_zero(const Ext80& a) {
    return a.w[0] == 0 && a.w[1] == 0 && a.w[2] == 0 && a.w[3] == 0 && a.w[4] == 0;
}

void set_infinite(Ext80& a, uint32_t sign) {
    a = Ext80{};
    a.w[4] = 0x8000;
    a.w[5] = static_cast<uint16_t>(0x7fff | sign);
}

// Zehnerpotenz als 12-Byte-Wert: 10^p auf 80 Bit gerundet (halb auf), hi = obere 64 Bit, lo = untere 16 Bit.
// Eigene Rechnung mit ganzen Zahlen; verglichen mit den Tabellen der CRT des Originals (0x5b047c positiv,
// 0x5b05dc negativ, 58 Einträge gleich). Die Tabelle dort speichert hi auf 64 Bit gerundet und zieht 1 ab, wenn
// lo >= 0x8000 ist (0x5588f1); das ergibt genau den Wert hier.
struct Power {
    uint64_t hi;
    uint16_t lo;
    uint16_t exponent;
};

// Je Vorzeichen Gruppen zu je 7 Einträgen: 10^(k * 8^g), k = 1..7, g = 0..3, dazu 10^4096 (g = 4, k = 1). Mehr
// braucht es nicht: Exponenten jenseits von 0x1450 = 5200 = 0o12120 behandelt der Leser vorher.
constexpr Power kPowPositive[29] = {
    {0xa000000000000000ull, 0x0000, 0x4002},  // 10^1
    {0xc800000000000000ull, 0x0000, 0x4005},  // 10^2
    {0xfa00000000000000ull, 0x0000, 0x4008},  // 10^3
    {0x9c40000000000000ull, 0x0000, 0x400c},  // 10^4
    {0xc350000000000000ull, 0x0000, 0x400f},  // 10^5
    {0xf424000000000000ull, 0x0000, 0x4012},  // 10^6
    {0x9896800000000000ull, 0x0000, 0x4016},  // 10^7
    {0xbebc200000000000ull, 0x0000, 0x4019},  // 10^8
    {0x8e1bc9bf04000000ull, 0x0000, 0x4034},  // 10^16
    {0xd3c21bcecceda100ull, 0x0000, 0x404e},  // 10^24
    {0x9dc5ada82b70b59dull, 0xf020, 0x4069},  // 10^32
    {0xeb194f8e1ae525fdull, 0x5dd0, 0x4083},  // 10^40
    {0xaf298d050e4395d6ull, 0x9671, 0x409e},  // 10^48
    {0x82818f1281ed449full, 0xbff9, 0x40b9},  // 10^56
    {0xc2781f49ffcfa6d5ull, 0x3cbf, 0x40d3},  // 10^64
    {0x93ba47c980e98cdfull, 0xc66f, 0x41a8},  // 10^128
    {0xe070f78d3927556aull, 0x85bc, 0x427c},  // 10^192
    {0xaa7eebfb9df9de8dull, 0xddbc, 0x4351},  // 10^256
    {0x81842f29f2cce375ull, 0xe6a1, 0x4426},  // 10^320
    {0xc4c5e310aef8aa17ull, 0x1028, 0x44fa},  // 10^384
    {0x957a4ae1ebf7f3d3ull, 0xa7eb, 0x45cf},  // 10^448
    {0xe319a0aea60e91c6ull, 0xcc65, 0x46a3},  // 10^512
    {0xc976758681750c17ull, 0x650d, 0x4d48},  // 10^1024
    {0xb2b8353b3993a7e4ull, 0x4258, 0x53ed},  // 10^1536
    {0x9e8b3b5dc53d5de4ull, 0xa74d, 0x5a92},  // 10^2048
    {0x8ca554c020a1f0a6ull, 0x5dff, 0x6137},  // 10^2560
    {0xf9895d25d88b5a8aull, 0xfdd1, 0x67db},  // 10^3072
    {0xdd5dc8a2bf27f3f7ull, 0x95aa, 0x6e80},  // 10^3584
    {0xc46052028a20979aull, 0xc94c, 0x7525},  // 10^4096
};
constexpr Power kPowNegative[29] = {
    {0xccccccccccccccccull, 0xcccd, 0x3ffb},  // 10^-1
    {0xa3d70a3d70a3d70aull, 0x3d71, 0x3ff8},  // 10^-2
    {0x83126e978d4fdf3bull, 0x645a, 0x3ff5},  // 10^-3
    {0xd1b71758e219652bull, 0xd3c3, 0x3ff1},  // 10^-4
    {0xa7c5ac471b478423ull, 0x0fd0, 0x3fee},  // 10^-5
    {0x8637bd05af6c69b5ull, 0xa640, 0x3feb},  // 10^-6
    {0xd6bf94d5e57a42bcull, 0x3d33, 0x3fe7},  // 10^-7
    {0xabcc77118461cefcull, 0xfdc2, 0x3fe4},  // 10^-8
    {0xe69594bec44de15bull, 0x4c2f, 0x3fc9},  // 10^-16
    {0x9abe14cd44753b52ull, 0xc492, 0x3faf},  // 10^-24
    {0xcfb11ead453994baull, 0x67de, 0x3f94},  // 10^-32
    {0x8b61313bbabce2c6ull, 0x2324, 0x3f7a},  // 10^-40
    {0xbb127c53b17ec159ull, 0x5561, 0x3f5f},  // 10^-48
    {0xfb158592be068d2eull, 0xeed7, 0x3f44},  // 10^-56
    {0xa87fea27a539e9a5ull, 0x3f24, 0x3f2a},  // 10^-64
    {0xddd0467c64bce4a0ull, 0xac7d, 0x3e55},  // 10^-128
    {0x91ff83775423cc06ull, 0x7b63, 0x3d81},  // 10^-192
    {0xc0314325637a1939ull, 0xfa91, 0x3cac},  // 10^-256
    {0xfd00b897478238d0ull, 0x8921, 0x3bd7},  // 10^-320
    {0xa686e3e8b11b0857ull, 0x88dc, 0x3b03},  // 10^-384
    {0xdb377599b6074244ull, 0x84c6, 0x3a2e},  // 10^-448
    {0x9049ee32db23d21cull, 0x7133, 0x395a},  // 10^-512
    {0xa2a682a5da57c0bdull, 0x87a6, 0x32b5},  // 10^-1024
    {0xb759449f52a711b2ull, 0x68e2, 0x2c10},  // 10^-1536
    {0xceae534f34362de4ull, 0x4925, 0x256b},  // 10^-2048
    {0xe8fb7dc2dec0a404ull, 0x598f, 0x1ec6},  // 10^-2560
    {0x8350bf3c91575a87ull, 0xe79e, 0x1822},  // 10^-3072
    {0x9406af8f83fd6265ull, 0x4b4e, 0x117d},  // 10^-3584
    {0xa6dd04c8d2ce9fdeull, 0x2de4, 0x0ad8},  // 10^-4096
};

Ext80 from_power(const Power& p) {
    Ext80 r;
    r.w[0] = p.lo;
    r.w[1] = static_cast<uint16_t>(p.hi);
    r.w[2] = static_cast<uint16_t>(p.hi >> 16);
    r.w[3] = static_cast<uint16_t>(p.hi >> 32);
    r.w[4] = static_cast<uint16_t>(p.hi >> 48);
    r.w[5] = p.exponent;
    return r;
}

// 96-Bit-Rahmen in 16-Bit-Worten, f[0] unten.
void shl96(uint16_t f[6]) {
    for (int i = 5; i > 0; --i) f[i] = static_cast<uint16_t>((f[i] << 1) | (f[i - 1] >> 15));
    f[0] = static_cast<uint16_t>(f[0] << 1);
}

void shr96(uint16_t f[6]) {
    for (int i = 0; i < 5; ++i) f[i] = static_cast<uint16_t>((f[i] >> 1) | (f[i + 1] << 15));
    f[5] = static_cast<uint16_t>(f[5] >> 1);
}

// Sonderfälle von ext_mul (Unendlich, zu klein, Null); true, wenn a damit feststeht. e: Summe der Exponenten,
// bei unnormalisierten Faktoren um je 1 erhöht.
bool ext_mul_special(Ext80& a, const Ext80& b, uint32_t sign, uint32_t& e) {
    const uint32_t ea = a.w[5] & 0x7fffu;
    const uint32_t eb = b.w[5] & 0x7fffu;
    e = ea + eb;
    if (ea >= 0x7fff || eb >= 0x7fff || (e & 0xffffu) > 0xbffd) {
        set_infinite(a, sign);
        return true;
    }
    if ((e & 0xffffu) <= 0x3fbf) {
        a = Ext80{};
        return true;
    }
    if (ea == 0) {
        ++e;
        if (mantissa_zero(a)) {
            a.w[5] = 0;
            return true;
        }
    }
    if (eb == 0) {
        ++e;
        if (mantissa_zero(b)) {
            a = Ext80{};
            return true;
        }
    }
    return false;
}

// Teilprodukte der 16-Bit-Worte mit Indexsumme >= 4 in den 96-Bit-Rahmen f (die unteren fallen weg).
void mul_frame(const Ext80& a, const Ext80& b, uint16_t f[6]) {
    for (int i = 0; i < 5; ++i) {
        for (int t = 0; t <= 4 - i; ++t) {
            const uint32_t prod = static_cast<uint32_t>(a.w[i + t]) * b.w[4 - t];
            const uint32_t sum = (f[i] | (static_cast<uint32_t>(f[i + 1]) << 16)) + prod;
            f[i] = static_cast<uint16_t>(sum);
            f[i + 1] = static_cast<uint16_t>(sum >> 16);
            // Übertrag in das übernächste Wort, ohne weiterzureichen. Bei i == 4 fiele er im Original in den
            // Schleifenzähler; das kann nicht eintreten, weil der Rahmen kleiner als 2^96 bleibt.
            if (sum < prod && i + 2 < 6) ++f[i + 2];
        }
    }
}

// Rahmen nach links schieben, bis das oberste Bit steht; reicht der Exponent nicht, unnormalisiert nach rechts
// (herausgeschobene Bits bleiben im untersten Bit hängen).
void normalize_frame(uint16_t f[6], uint32_t& e) {
    bool normalized = false;
    if (static_cast<int16_t>(e) > 0) {
        do {
            if (f[5] & 0x8000) break;
            shl96(f);
            e += 0xffff;
        } while (static_cast<int16_t>(e) > 0);
        normalized = static_cast<int16_t>(e) > 0;
    }
    if (normalized) return;
    e += 0xffff;
    if (static_cast<int16_t>(e) >= 0) return;
    const int count = -static_cast<int16_t>(e);
    e += static_cast<uint32_t>(count);
    bool sticky = false;
    for (int k = 0; k < count; ++k) {
        if (f[0] & 1) sticky = true;
        shr96(f);
    }
    if (sticky) f[0] |= 1;
}

// Mit dem untersten Wort runden (halb zur geraden Zahl); Übertrag aus dem obersten Wort erhöht e.
void round_frame(uint16_t f[6], uint32_t& e) {
    if (f[0] < 0x8000 || (f[0] == 0x8000 && !(f[1] & 1))) return;
    int i = 1;
    while (i <= 5 && ++f[i] == 0) ++i;
    if (i > 5) {
        f[5] = 0x8000;
        ++e;
    }
}

// a *= b wie 0x5586d1: nur die Teilprodukte der 16-Bit-Worte mit Indexsumme >= 4 (die unteren fallen weg),
// Ergebnis in einem 96-Bit-Rahmen, normalisieren, mit dem untersten Wort runden (halb zur geraden Zahl).
void ext_mul(Ext80& a, const Ext80& b) {
    const uint32_t sign = (a.w[5] ^ b.w[5]) & 0x8000u;
    uint32_t e = 0;
    if (ext_mul_special(a, b, sign, e)) return;
    uint16_t f[6] = {};
    mul_frame(a, b, f);
    e += 0xc002;
    normalize_frame(f, e);
    round_frame(f, e);
    if ((e & 0xffffu) >= 0x7fff) {
        set_infinite(a, sign);
        return;
    }
    for (int i = 0; i < 5; ++i) a.w[i] = f[i + 1];
    a.w[5] = static_cast<uint16_t>(e | sign);
}

// a *= 10^p wie 0x5588f1: unterstes Wort vorher löschen, dann je Oktalziffer von p ein Tabelleneintrag.
void ext_mul_pow10(Ext80& a, int p) {
    if (p == 0) return;
    const Power* table = kPowPositive;
    if (p < 0) {
        p = -p;
        table = kPowNegative;
    }
    a.w[0] = 0;
    for (int group = 0; p != 0; ++group, p >>= 3) {
        const int k = p & 7;
        if (k != 0) ext_mul(a, from_power(table[group * 7 + k - 1]));
    }
}

// Ziffern (0 bis 10, siehe ext_from_text) als ganze Zahl, normalisiert wie 0x558271.
Ext80 ext_from_digits(const uint8_t* digits, int n) {
    uint16_t m[6] = {};
    for (int d = 0; d < n; ++d) {
        uint32_t carry = digits[d];
        for (uint16_t& word : m) {
            const uint32_t t = word * 10u + carry;
            word = static_cast<uint16_t>(t);
            carry = t >> 16;
        }
    }
    uint32_t ex = 0x404e;
    while (m[4] == 0 && m[5] == 0) {
        for (int i = 5; i > 0; --i) m[i] = m[i - 1];
        m[0] = 0;
        ex -= 16;
    }
    while ((m[4] & 0x8000) == 0) {
        shl96(m);
        --ex;
    }
    Ext80 r;
    for (int i = 0; i < 5; ++i) r.w[i] = m[i];
    r.w[5] = static_cast<uint16_t>(ex);
    return r;
}

// Zeichen eines Zahlentexts für ext_from_text; hinter dem Ende 0.
struct TextCursor {
    std::string_view t;
    size_t i = 0;

    int at() const { return i < t.size() ? static_cast<unsigned char>(t[i]) : 0; }
};

// Gespeicherte Ziffern eines Zahlentexts (höchstens 25) und der Zehnerexponent dazu.
struct DecimalDigits {
    uint8_t digits[25] = {};
    int count = 0;
    int exponent = 0;
};

// Ziffern vor dem Punkt ohne führende Nullen; jede über 25 hinaus erhöht den Exponenten.
void read_integer_digits(TextCursor& c, DecimalDigits& d) {
    while (c.at() == '0') ++c.i;
    while (is_digit(c.at())) {
        if (d.count < 25)
            d.digits[d.count++] = static_cast<uint8_t>(c.at() - '0');
        else
            ++d.exponent;
        ++c.i;
    }
}

// Ziffern hinter dem Punkt (der Punkt ist gelesen); Nullen vor der ersten Ziffer zählen nur im Exponenten.
void read_fraction_digits(TextCursor& c, DecimalDigits& d) {
    if (d.count == 0) {
        while (c.at() == '0') {
            --d.exponent;
            ++c.i;
        }
    }
    while (is_digit(c.at())) {
        if (d.count < 25) {
            d.digits[d.count++] = static_cast<uint8_t>(c.at() - '0');
            --d.exponent;
        }
        ++c.i;
    }
}

// Exponent hinter e oder E mit Vorzeichen, Betrag höchstens 0x1451; ohne e 0.
int read_text_exponent(TextCursor& c) {
    int expv = 0;
    int exp_sign = 1;
    if (c.at() != 'e' && c.at() != 'E') return 0;
    ++c.i;
    if (c.at() == '+' || c.at() == '-') {
        if (c.at() == '-') exp_sign = -1;
        ++c.i;
    }
    while (c.at() == '0') ++c.i;
    while (is_digit(c.at())) {
        expv = expv * 10 + (c.at() - '0');
        if (expv > 0x1450) {
            expv = 0x1451;
            break;
        }
        ++c.i;
    }
    return exp_sign * expv;
}

// Zahlentext zu 12-Byte-Wert wie 0x55768d (Teil, den der Text aus %f erreicht): höchstens 25 Ziffern gespeichert,
// bei mehr als 24 bleibt die 24. stehen und wird um 1 erhöht, wenn sie selbst >= 5 ist (ORIGINAL: geprüft wird
// die 24., nicht die weggelassene 25. Ziffer), Nullen am Ende fallen weg, Exponent höchstens 0x1451.
Ext80 ext_from_text(std::string_view t) {
    TextCursor c{t};
    uint16_t sign = 0;
    if (c.i < t.size() && (t[c.i] == '-' || t[c.i] == '+')) {
        if (t[c.i] == '-') sign = 0x8000;
        ++c.i;
    }
    DecimalDigits d;
    read_integer_digits(c, d);
    if (c.at() == '.') {
        ++c.i;
        read_fraction_digits(c, d);
    }
    const int text_exponent = read_text_exponent(c);
    Ext80 r;
    if (d.count > 24) {
        if (d.digits[23] >= 5) ++d.digits[23];
        d.count = 24;
        ++d.exponent;
    }
    while (d.count > 0 && d.digits[d.count - 1] == 0) {
        --d.count;
        ++d.exponent;
    }
    if (d.count != 0) {
        r = ext_from_digits(d.digits, d.count);
        const int e = text_exponent + d.exponent;
        if (e > 0x1450) {
            set_infinite(r, 0);
        } else if (e < -0x1450) {
            r = Ext80{};
        } else {
            ext_mul_pow10(r, e);
        }
    }
    r.w[5] = static_cast<uint16_t>(r.w[5] | sign);
    return r;
}

// ---- 96-Bit-Mantisse für die Umwandlung in float: m[0] oben, Bitstelle 0 = oberstes Bit ----

bool bit_at(const uint32_t m[3], int pos) {
    if (pos < 0 || pos >= 96) return false;
    return ((m[pos / 32] >> (31 - pos % 32)) & 1u) != 0;
}

bool any_from(const uint32_t m[3], int pos) {
    if (pos >= 96) return false;
    if (pos < 0) pos = 0;
    const int idx = pos / 32;
    const int rem = pos % 32;
    if (m[idx] & (0xffffffffu >> rem)) return true;
    for (int i = idx + 1; i < 3; ++i) {
        if (m[i] != 0) return true;
    }
    return false;
}

void clear_from(uint32_t m[3], int pos) {
    if (pos >= 96) return;
    const int idx = pos / 32;
    const int rem = pos % 32;
    m[idx] &= rem == 0 ? 0u : ~(0xffffffffu >> rem);
    for (int i = idx + 1; i < 3; ++i) m[i] = 0;
}

// 1 an Bitstelle pos addieren; Rückgabe: Übertrag aus dem obersten Bit.
bool add_bit(uint32_t m[3], int pos) {
    int idx = pos / 32;
    uint32_t add = 1u << (31 - pos % 32);
    for (; idx >= 0; --idx) {
        const uint32_t old = m[idx];
        m[idx] = old + add;
        if (m[idx] >= old) return false;
        add = 1;
    }
    return true;
}

void shift_right(uint32_t m[3], int n) {
    for (int k = 0; k < n; ++k) {
        m[2] = (m[2] >> 1) | (m[1] << 31);
        m[1] = (m[1] >> 1) | (m[0] << 31);
        m[0] >>= 1;
    }
}

// Auf n Bit runden wie 0x556b4e; Rückgabe: Übertrag aus dem obersten Bit.
bool round_bits(uint32_t m[3], int n, detail::FloatRounding rounding) {
    bool carry = false;
    if (bit_at(m, n)) {
        // ORIGINAL: 0x556aaf prüft erst ab Stelle n + 2, ein gesetztes Bit direkt unter dem Rundungsbit allein
        // rundet nicht auf. msvcrt.dll prüft ab n + 1 (Differenztest).
        const int tail = rounding == detail::FloatRounding::Original ? n + 2 : n + 1;
        if (any_from(m, tail)) carry = add_bit(m, n - 1);
    }
    clear_from(m, n + 1);  // das Rundungsbit selbst bleibt wie im Original stehen und fällt später weg
    return carry;
}

// 12-Byte-Wert in float wie 0x556ca9 mit dem Format für float (24 Bit, Exponent -127 bis 128, Versatz 0x7f).
uint32_t ext_to_float_bits(const Ext80& x, detail::FloatRounding rounding) {
    const uint32_t sign = (x.w[5] & 0x8000u) ? 0x80000000u : 0u;
    uint32_t m[3] = {(static_cast<uint32_t>(x.w[4]) << 16) | x.w[3], (static_cast<uint32_t>(x.w[2]) << 16) | x.w[1],
                     static_cast<uint32_t>(x.w[0]) << 16};
    int e = static_cast<int>(x.w[5] & 0x7fffu) - 0x3fff;
    uint32_t ex = 0;
    if (e == -0x3fff) {
        m[0] = 0;  // Null (auch ein unnormalisierter Rest wird Null)
    } else {
        const uint32_t save[3] = {m[0], m[1], m[2]};
        if (round_bits(m, 24, rounding)) ++e;
        if (e < -127 - 24) {
            m[0] = 0;
        } else if (e <= -127) {
            // Unnormalisiert: ungerundeten Wert verschieben, auf 24 Bit runden, um 9 weiterschieben. Das letzte
            // der 24 Bit fällt dabei weg (doppelte Rundung wie im Original).
            m[0] = save[0];
            m[1] = save[1];
            m[2] = save[2];
            shift_right(m, -127 - e);
            round_bits(m, 24, rounding);
            shift_right(m, 9);
        } else if (e >= 128) {
            m[0] = 0;
            ex = 0xff;
        } else {
            m[0] &= 0x7fffffffu;
            ex = static_cast<uint32_t>(0x7f + e);
            shift_right(m, 8);
        }
    }
    return (ex << 23) | sign | m[0];
}

// Sammelt den Zahlentext wie conv_fp in 0x54fe69. Breite höchstens 0x15d Zeichen ohne das führende Vorzeichen.
struct FloatCollector {
    std::string_view in;
    std::string& text;
    size_t i;
    int digits = 0;
    int width = 0x15d;
    int c = 0;

    void next() { c = peek(in, ++i); }
    void take_digit() {
        ++digits;
        text += static_cast<char>(c);
    }
    void collect_digits() {
        while (is_digit(c) && width-- != 0) {
            take_digit();
            next();
        }
    }
    void collect_exponent() {
        text += 'e';
        next();
        bool fetch = false;
        if (c == '-') text += '-';  // wie im Original auch ohne verbleibende Breite
        if (c == '-' || c == '+') {
            if (width-- == 0) {
                width = 0;
            } else {
                fetch = true;
            }
        }
        for (;;) {
            if (fetch) next();
            fetch = true;
            if (!is_digit(c) || width-- == 0) break;
            take_digit();
        }
    }
};

// Zahlentext wie conv_fp in 0x54fe69 sammeln, ab Stelle i (nach dem Leerraum). Breite höchstens 0x15d Zeichen
// ohne das führende Vorzeichen. Rückgabe: Stelle hinter dem letzten verbrauchten Zeichen, digits: Ziffern.
size_t collect_float(std::string_view in, size_t i, std::string& text, int& digits) {
    FloatCollector f{in, text, i};
    f.c = peek(in, f.i);
    if (f.c == '-') text += '-';
    if (f.c == '-' || f.c == '+') f.next();
    f.collect_digits();
    if (f.c == '.' && f.width-- != 0) {
        text += '.';
        f.next();
        f.collect_digits();
    }
    if (f.digits != 0 && (f.c == 'e' || f.c == 'E') && f.width-- != 0) f.collect_exponent();
    digits = f.digits;
    return f.i;
}

}  // namespace

bool crt_isspace(char c) {
    return c == ' ' || (c >= '\t' && c <= '\r');
}

void skip_space(std::string_view& in) {
    in.remove_prefix(skip_space_at(in, 0));
}

bool scan_literal(std::string_view& in, char c) {
    if (peek(in, 0) != static_cast<unsigned char>(c)) return false;
    in.remove_prefix(1);
    return true;
}

bool scan_i32_wrap(std::string_view& in, uint32_t& out) {
    size_t i = skip_space_at(in, 0);
    int c = peek(in, i);
    bool negative = false;
    if (c == '-' || c == '+') {
        negative = c == '-';
        c = peek(in, ++i);
    }
    uint32_t v = 0;
    int n = 0;
    while (is_digit(c)) {
        v = v * 10u + static_cast<uint32_t>(c - '0');  // ORIGINAL: Überlauf läuft über (uint32 in 0x54fe69)
        ++n;
        c = peek(in, ++i);
    }
    if (n == 0) return false;
    out = negative ? 0u - v : v;
    in.remove_prefix(i);
    return true;
}

bool scan_i32(std::string_view& in, int32_t& out) {
    uint32_t v = 0;
    if (!scan_i32_wrap(in, v)) return false;
    out = static_cast<int32_t>(v);
    return true;
}

bool scan_float(std::string_view& in, float& out) {
    return detail::scan_float(in, out, detail::FloatRounding::Original);
}

bool scan_quoted(std::string_view& in, std::string& out) {
    if (peek(in, 0) != '"') return false;
    size_t i = 1;
    for (int c = peek(in, i); c != -1 && c != '"'; c = peek(in, ++i)) {
    }
    if (i == 1) return false;  // %[ braucht mindestens ein Zeichen
    out.assign(in.data() + 1, i - 1);
    if (peek(in, i) == '"') ++i;
    in.remove_prefix(i);
    return true;
}

bool scan_word(std::string_view& in, std::string& out) {
    const size_t start = skip_space_at(in, 0);
    size_t i = start;
    for (int c = peek(in, i); c != -1 && !crt_isspace(static_cast<char>(c)); c = peek(in, ++i)) {
    }
    if (i == start) return false;
    out.assign(in.data() + start, i - start);
    in.remove_prefix(i);
    return true;
}

bool scan_char(std::string_view& in, char& out) {
    const int c = peek(in, 0);
    if (c == -1) return false;
    out = static_cast<char>(c);
    in.remove_prefix(1);
    return true;
}

bool at_end(std::string_view in) {
    return peek(in, skip_space_at(in, 0)) == -1;
}

void Scanner::fail(std::string_view skip_chars) {
    failed_ = true;
    // Höchstens ein Zeichen je Art aus skip_chars in dieser Reihenfolge (Vorzeichen, dann Punkt), wie die Umwandlung
    // sie vor der ersten Ziffer liest: "-" am Ende ist Ende der Eingabe, "--" ein unpassendes Zeichen.
    size_t i = skip_space_at(in_, 0);
    for (const char want : skip_chars) {
        const int c = peek(in_, i);
        if (want == '+' && (c == '+' || c == '-')) ++i;
        if (want == '.' && c == '.') ++i;
    }
    input_end_ = peek(in_, i) == -1;
}

bool Scanner::done(bool ok, std::string_view skip_chars) {
    if (ok) {
        ++fields_;
    } else {
        fail(skip_chars);
    }
    return ok;
}

Scanner& Scanner::space() {
    if (!failed_) skip_space(in_);
    return *this;
}

Scanner& Scanner::literal(char c) {
    if (failed_) return *this;
    if (!scan_literal(in_, c)) {
        failed_ = true;
        input_end_ = peek(in_, 0) == -1;
    }
    return *this;
}

Scanner& Scanner::literal(std::string_view s) {
    for (const char c : s) literal(c);
    return *this;
}

Scanner& Scanner::chr(char& out) {
    if (failed_) return *this;
    if (scan_char(in_, out)) {
        ++fields_;
    } else {
        failed_ = true;
        input_end_ = true;
    }
    return *this;
}

Scanner& Scanner::i32(int32_t& out) {
    if (!failed_) done(scan_i32(in_, out), "+");
    return *this;
}

Scanner& Scanner::u32_wrap(uint32_t& out) {
    if (!failed_) done(scan_i32_wrap(in_, out), "+");
    return *this;
}

Scanner& Scanner::f32(float& out) {
    if (!failed_) done(scan_float(in_, out), "+.");
    return *this;
}

Scanner& Scanner::word(std::string& out) {
    if (!failed_) done(scan_word(in_, out), "");
    return *this;
}

Scanner& Scanner::quoted(std::string& out) {
    if (failed_) return *this;
    if (scan_quoted(in_, out)) {
        ++fields_;
    } else {
        failed_ = true;
        // Ohne Leerraum davor: Ende nur, wenn gar nichts oder nur das öffnende Anführungszeichen da ist.
        input_end_ = peek(in_, 0) == -1 || (peek(in_, 0) == '"' && peek(in_, 1) == -1);
    }
    return *this;
}

std::string text_mode(std::string_view raw) {
    std::string out;
    out.reserve(raw.size());
    for (size_t i = 0; i < raw.size(); ++i) {
        const char c = raw[i];
        if (c == '\x1a') break;
        if (c == '\r' && i + 1 < raw.size() && raw[i + 1] == '\n') continue;
        out += c;
    }
    return out;
}

namespace detail {

uint32_t float_bits_from_text(std::string_view text, FloatRounding rounding) {
    return ext_to_float_bits(ext_from_text(text), rounding);
}

bool scan_float(std::string_view& in, float& out, FloatRounding rounding) {
    const size_t start = skip_space_at(in, 0);
    if (peek(in, start) == -1) return false;
    std::string text;
    int digits = 0;
    const size_t end = collect_float(in, start, text, digits);
    if (digits == 0) return false;
    const uint32_t bits = float_bits_from_text(text, rounding);
    std::memcpy(&out, &bits, sizeof out);
    in.remove_prefix(end);
    return true;
}

}  // namespace detail

}  // namespace restta::data

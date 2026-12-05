// Tests ohne Spiel: Hook-Hilfen und überlauffeste Taktrechnung. Lauf: ctest oder build/Release/re_tests.exe
#include "re.h"
#include "../src/re/game/checksum.h"
#include "../src/re/game/cursor.h"
#include "../src/re/game/heap.h"
#include "../src/re/game/keys.h"
#include "../src/re/game/list.h"
#include "../src/re/game/motion.h"
#include "../src/re/game/mouse_scale.h"
#include "../src/re/game/tsc.h"
#include "../src/d3d/reloc.h"
#include "../src/d3d/letterbox.h"
#include "../src/d3d/border_blur.h"
#include "image.h"
#include "../src/launcher/mode.h"

#include <cstdio>
#include <cstring>

static int g_fail = 0;
#define CHECK(c)                                                  \
    do {                                                          \
        if (!(c)) {                                               \
            std::printf("FEHLER %s:%d: %s\n", __FILE__, __LINE__, #c); \
            ++g_fail;                                             \
        }                                                         \
    } while (0)

int main() {
    // #3315: keine Tab-Kante aus Alt+Tab oder nach der Rückkehr ins Fenster (src/re/game/keys.h).
    {
        uint8_t cur[256] = {}, prev[256] = {};
        prev[re::keys::kTab] = 0x80;  // vor dem Fokusverlust gedrückt, losgelassen außerhalb des Spiels
        re::keys::sanitize(cur, prev, true);
        CHECK(prev[re::keys::kTab] == 0);  // also keine "los"-Kante
        cur[re::keys::kLeftAlt] = cur[re::keys::kTab] = 0x80;
        re::keys::sanitize(cur, prev, false);
        CHECK(cur[re::keys::kTab] == 0);  // Alt+Tab im Spiel: Tab zählt nicht
        cur[re::keys::kEnter] = 0x80;
        re::keys::sanitize(cur, prev, false);
        CHECK(cur[re::keys::kEnter] == 0);  // Alt+Enter (#3314): Enter zählt nicht
        std::memset(cur, 0, 256);
        prev[re::keys::kRightAlt] = 0x80;
        prev[re::keys::kTab] = 0x80;
        re::keys::sanitize(cur, prev, false);
        CHECK(prev[re::keys::kTab] == 0);  // Alt im vorigen Stand: auch beim Loslassen keine Kante
        std::memset(prev, 0, 256);
        prev[re::keys::kTab] = 0x80;
        re::keys::sanitize(cur, prev, false);
        CHECK(prev[re::keys::kTab] == 0x80 && cur[re::keys::kTab] == 0);  // Tab allein bleibt eine Kante
    }

    // #3316: Rohbewegung skalieren, Rest geht nicht verloren (src/re/game/mouse_scale.h).
    {
        re::mouse::Scaler s;  // 25 %
        int sum = 0;
        for (int i = 0; i < 8; ++i) sum += s.apply(1);
        CHECK(sum == 2);  // 8 Impulse zu je 1 ergeben 2, nicht 0
        CHECK(s.apply(-40) == -10);
        s.factor = 1.0f;
        s.rest = 0.0f;
        CHECK(s.apply(7) == 7);
    }

    std::vector<uint8_t> b;
    CHECK(re::parse_hex("e8 9b 00 00 00", b) && b.size() == 5 && b[0] == 0xe8 && b[1] == 0x9b);
    CHECK(re::parse_hex("a1A0185b00c3", b) && b.size() == 6 && b[1] == 0xa0 && b[5] == 0xc3);
    CHECK(!re::parse_hex("e8 9", b));
    CHECK(!re::parse_hex("zz", b));

    CHECK(re::listed("all", "locale_load"));
    CHECK(re::listed("a,locale_load,b", "locale_load"));
    CHECK(!re::listed("locale_load_x", "locale_load"));
    CHECK(!re::listed("", "locale_load"));
    CHECK(re::listed("a,0x500000-0x510000", "x", 0x50abcd));
    CHECK(!re::listed("0x500000-0x510000", "x", 0x510000));
    CHECK(!re::listed("0x500000-0x510000", "x"));

    // RE_REDIRECT: Zeiger wird nur umgebogen, wenn er den Originalwert hat und der owner nicht per STTA_RE_OFF aus ist.
    {
        static uint32_t ok_slot = 0x551fdd, wrong_slot = 0x123456, off_slot = 0x551fdd;
        static int target = 0;
        const auto at = [](uint32_t& s) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&s)); };
        re::register_redirect(at(ok_slot), &target, 0x551fdd, "redir_ok");
        re::register_redirect(at(wrong_slot), &target, 0x551fdd, "redir_wrong");
        re::register_redirect(at(off_slot), &target, 0x551fdd, "redir_off");
        re::install_all("redir_off");
        CHECK(ok_slot == static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&target)));
        CHECK(wrong_slot == 0x123456);
        CHECK(off_slot == 0x551fdd);
    }

    // D3D_HOOK-Byteprüfung bei verschoben geladener DLL: SPPD_SetTerrainAmbientColour 0x1000e8d0 mit Rand 3 Byte,
    // absolute Adresse 0x1002847c an 0x1000e8d5 (ganz im Fenster) und eine zweite an 0x1000e8db (ragt hinaus).
    {
        const intptr_t delta = 0x1340000 - 0x10000000;
        const uint32_t moved = 0x1002847c + static_cast<uint32_t>(delta);
        uint8_t win[15] = {0xcc, 0xcc, 0xcc, 0x8b, 0x4c, 0x24, 0x04, 0xa1, 0, 0, 0, 0, 0x89, 0x0d, 0x11};
        std::memcpy(win + 8, &moved, 4);
        const std::vector<uint32_t> relocs = {0x1000e8d5, 0x1000e8db};
        d3d::unrelocate(win, sizeof win, 0x1000e8cd, relocs, delta);
        const uint8_t file[] = {0x8b, 0x4c, 0x24, 0x04, 0xa1, 0x7c, 0x84, 0x02, 0x10};
        CHECK(std::memcmp(win + 3, file, sizeof file) == 0);
        CHECK(win[12] == 0x89 && win[13] == 0x0d && win[14] == 0x11);  // ragt hinaus: unverändert
        uint8_t same[15];
        std::memcpy(same, win, sizeof same);
        d3d::unrelocate(same, sizeof same, 0x1000e8cd, relocs, 0);
        CHECK(std::memcmp(same, win, sizeof same) == 0);  // delta 0: nichts zu tun
    }

    // Windows 10/11: QPC 10 MHz, 10 ms, TSC 3,39 GHz
    CHECK(re::tsc_rate(33'930'000, 10'000'000, 100'000) == 3'393'000'000u);
    // Windows XP mit TSC als QPC: Frequenz über 2^31 (hier stürzt das Original ab)
    CHECK(re::tsc_rate(32'000'000, 3'200'000'000ull, 32'000'000) == 3'200'000'000u);
    // PM-Timer (3,579545 MHz)
    uint32_t pm = re::tsc_rate(32'145'000, 3'579'545, 35'795);
    CHECK(pm > 3'214'000'000u && pm < 3'215'000'000u);
    // 5 GHz: begrenzt statt Überlauf
    CHECK(re::tsc_rate(50'000'000, 10'000'000, 100'000) == 0xFFFFFFFFu);
    // nicht messbar
    CHECK(re::tsc_rate(1, 10'000'000, 0) == 0);
    // Rest-Multiplikation läuft über, double-Zweig
    CHECK(re::tsc_rate(0xFFFFFFFFull, 0xFFFFFFFFFFull, 0x1FFFFFFFFull) == 0xFFFFFFFFu);

    // Pool-Allokator: anlegen, teilen, in jeder Reihenfolge verschmelzen
    {
        alignas(4) static uint8_t mem[4096 + 3];
        namespace h = re::heap;
        h::Pool* pool = h::init(mem + 1, 4096, "Test");  // unausgerichteter Start wird ausgerichtet
        CHECK(pool && reinterpret_cast<uintptr_t>(pool) % 4 == 0 && std::strcmp(pool->name, "Test") == 0);
        const uint32_t whole = pool->total - 0x68;
        CHECK(pool->free == &pool->first && pool->first.size == whole);
        CHECK(h::alloc(pool, 0, 0) == nullptr);
        CHECK(h::alloc(pool, whole + 1, 0) == nullptr);
        void* a = h::alloc(pool, 10, 2);  // auf 12 gerundet, Kennung 2
        void* blk = h::alloc(pool, 100, 0);
        void* c = h::alloc(pool, 200, 0);
        CHECK(a && blk && c && static_cast<uint8_t*>(blk) == static_cast<uint8_t*>(a) + 12 + 0x10);
        CHECK(h::at(a, static_cast<uint32_t>(-0x10))->size == (12u | 2 | 1));
        CHECK(h::at(a, static_cast<uint32_t>(-0x10))->next == pool);
        CHECK(h::free(static_cast<uint8_t*>(blk) + 1) == 0 && h::free(nullptr) == 0);
        CHECK(h::free(blk) == 1);                                   // Mitte: neuer Freiblock
        CHECK(h::alloc(pool, 100, 0) == blk);                       // First Fit nimmt ihn wieder
        CHECK(h::free(blk) == 1 && h::free(a) == 1);                // a verschmilzt mit b
        CHECK(h::free(c) == 1);                                   // c verschmilzt mit a+b und dem Rest
        CHECK(pool->free && pool->free->size == whole && pool->free->next == nullptr);
        void* d = h::alloc(pool, whole, 0);                       // passt genau, kein Teilen
        CHECK(d && pool->free == nullptr && h::alloc(pool, 4, 0) == nullptr);
        CHECK(h::free(d) == 1 && pool->free->size == whole);
    }

    // Mausfix: Windows-Cursor im Fenster auf den Cursorbereich des Spiels
    {
        auto p = re::cursor_to_game(320, 240, 640, 480, 0, 0, 640, 480);
        CHECK(p.x == 320 && p.y == 240);
        p = re::cursor_to_game(640, 480, 1280, 960, 10, 20, 640, 480);  // doppelt so großes Fenster
        CHECK(p.x == 330 && p.y == 260);
        p = re::cursor_to_game(-5, 9999, 640, 480, 0, 0, 640, 480);     // außerhalb: begrenzt
        CHECK(p.x == 0 && p.y == 479);
        p = re::cursor_to_game(5, 5, 0, 0, 0, 0, 0, 0);                 // Größe 0 ohne Division durch 0
        CHECK(p.x == 0 && p.y == 0);
    }

    // Menü 4:3 mit Rand auf breiterem Bildschirm (d3d::letterbox)
    {
        auto lb = d3d::letterbox(1920, 1080, 640, 480);
        CHECK(lb.x == 240 && lb.y == 0 && lb.w == 1440 && lb.h == 1080);
        lb = d3d::letterbox(1280, 1024, 640, 480);  // 5:4: volle Breite, Rand oben und unten
        CHECK(lb.x == 0 && lb.y == 32 && lb.w == 1280 && lb.h == 960);
        lb = d3d::letterbox(1024, 768, 640, 480);   // gleiches Verhältnis: ganzer Bildschirm
        CHECK(lb.x == 0 && lb.y == 0 && lb.w == 1024 && lb.h == 768);
        lb = d3d::letterbox(800, 600, 0, 0);        // ungültige Quelle: ganzer Bildschirm
        CHECK(lb.x == 0 && lb.y == 0 && lb.w == 800 && lb.h == 600);
    }
    // Unscharfe Ränder (#3321, d3d::blur): gleichmäßiges Bild wird gleichmäßig und halb so hell, 565 und XRGB
    {
        const d3d::blur::Format x8(0xff0000, 0xff00, 0xff, 32), r565(0xf800, 0x7e0, 0x1f, 16);
        static uint32_t src32[120][160];
        for (auto& row : src32) for (auto& p : row) p = 0x00c86440;  // 200, 100, 64
        d3d::blur::Grid g;
        d3d::blur::downsample(reinterpret_cast<const uint8_t*>(src32), 160, 120, 160 * 4, x8, g);
        CHECK(g.rgb[0][0][0] == 200 && g.rgb[23][31][1] == 100 && g.rgb[12][16][2] == 64);
        static uint32_t dst32[36][64];
        d3d::blur::upsample_dark(g, reinterpret_cast<uint8_t*>(dst32), 64, 36, 64 * 4, x8);
        CHECK(dst32[0][0] == 0x00643220 && dst32[35][63] == 0x00643220);  // 100, 50, 32
        static uint16_t dst16[10][10];
        d3d::blur::upsample_dark(g, reinterpret_cast<uint8_t*>(dst16), 10, 10, 10 * 2, r565);
        const uint32_t p = dst16[5][5];
        CHECK(r565.r.get(p) / 8 == 100 / 8 && r565.g.get(p) / 4 == 50 / 4 && r565.b.get(p) / 8 == 32 / 8);
    }
    // Fenster und randlos (#3311, d3d::fit, Regeln re-playbook Abschnitt 5)
    {
        auto f = d3d::fit(2560, 1440, 640, 480);  // Faktor 3 genau
        CHECK(f.x == 320 && f.y == 0 && f.w == 1920 && f.h == 1440);
        f = d3d::fit(1920, 1080, 640, 480);  // 2,25: abrunden auf 2
        CHECK(f.x == 320 && f.y == 60 && f.w == 1280 && f.h == 960);
        f = d3d::fit(2400, 1350, 640, 480);  // 2,8125: aufrunden auf 3 ragt 6,7 % über die Höhe, also 3
        CHECK(f.w == 1920 && f.h == 1440 && f.y == -45);
        f = d3d::fit(1000, 900, 640, 480);  // 1,5625: abrunden auf 1 wäre unter 75 %, also gebrochen
        CHECK(f.w == 1000 && f.h == 750);
        f = d3d::fit(1280, 720, 1280, 720);  // gleiche Größe: Faktor 1
        CHECK(f.x == 0 && f.y == 0 && f.w == 1280 && f.h == 720);
        f = d3d::fit(1280, 720, 2560, 1440);  // verkleinert, gebrochen
        CHECK(f.w == 1280 && f.h == 720);
    }

    // Prüfsumme der Spielstände: Summe aller Bytes
    {
        const uint8_t data[] = {1, 2, 3, 250};
        CHECK(re::byte_sum(data, 4) == 256);
        CHECK(re::byte_sum(data, 0) == 0);
        CHECK(re::byte_sum(data, -1) == 0);
    }

    // Ringliste: sortiertes Einfügen (gleiche Schlüssel dahinter), Umhängen, Herausnehmen
    {
        namespace l = re::list;
        struct Item {
            l::Node n;
            uint32_t key;
        };
        l::Node la, lb;
        Item x[4] = {{{}, 5}, {{}, 2}, {{}, 5}, {{}, 9}};
        CHECK(l::init(&la) && l::empty(&la) && !l::first(&la) && l::count(&la) == 0 && l::init(nullptr) == 0);
        for (auto& i : x) l::insert_sorted(&la, &i.n);
        CHECK(l::count(&la) == 4 && l::first(&la) == &x[1].n && l::last(&la) == &x[3].n);
        CHECK(l::next(&la, &x[0].n) == &x[2].n && l::next(&la, &x[3].n) == nullptr);   // 5 vor der späteren 5
        CHECK(l::next_wrap(&la, &x[3].n) == &x[1].n && l::prev(&la, &x[1].n) == nullptr);
        l::init(&lb);
        CHECK(l::append_all(&lb, &la) == &lb && l::empty(&la) && l::count(&lb) == 4 && l::last(&lb) == &x[3].n);
        CHECK(l::remove(&x[0].n) && x[0].n.next == &x[0].n && l::count(&lb) == 3);
        CHECK(l::take_first(&lb) == &x[1].n && l::first(&lb) == &x[2].n && lb.next->prev == &lb);
        l::insert_after(&lb, &x[0].n);
        CHECK(l::first(&lb) == &x[0].n && l::prev(&lb, &x[2].n) == &x[0].n);
        CHECK(l::append_all(&lb, &la) == &lb && l::count(&lb) == 3);                      // leere Quelle: nichts
    }

    // Bewegungsbegrenzung (0x536d60, 0x536eb0): Betrag kürzen, Achsen klemmen, Beschleunigung nullen
    {
        namespace m = re::motion;
        alignas(4) uint8_t owner[0x70] = {}, n[0x120] = {};
        auto f = [&](int off) -> float& { return m::field<float>(n, off); };
        CHECK(m::clamp_velocity(nullptr) == 0 && m::clamp_velocity(n) == 0);   // ohne Eigentümer +0xe4
        m::field<void*>(n, 0xe4) = owner;
        m::field<uint32_t>(n, 0x98) = 0x08 | 0x10 | 0x40 | 0x100;
        f(0x34) = 3; f(0x38) = 4; f(0x3c) = -9; f(0x40) = 1; f(0x48) = 1; f(0x70) = 2.5f; f(0x74) = 2;
        CHECK(m::clamp_velocity(n) == 1);
        CHECK(f(0x34) == 1.5f && f(0x38) == 2.0f && f(0x40) == 0 && f(0x3c) == -2 && f(0x48) == 0);
        f(0x58) = 5; f(0x64) = 1; f(0x78) = 1; f(0x5c) = 7; f(0x68) = 1; f(0x60) = -0.5f; f(0x6c) = 1; f(0x80) = 1;
        CHECK(m::clamp_spin(n) == 1 && f(0x58) == 1 && f(0x64) == 0 && f(0x5c) == 7 && f(0x68) == 1 && f(0x6c) == 1);
        m::field<uint32_t>(owner, 0x68) = 0x20;   // Eigentümer angehalten: nichts ändern, trotzdem 1
        f(0x34) = 30;
        CHECK(m::clamp_velocity(n) == 1 && f(0x34) == 30);
    }

    // Punkt mal Matrix (0x53c760): Zeilenvektor, Verschiebung in m[12..14], Ausgabe darf die Eingabe sein
    {
        float m[16] = {0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 2, 0, 10, 20, 30, 1};
        float v[3] = {1, 2, 3};
        re::motion::vec3_transform(m, v, v);
        CHECK(v[0] == 8 && v[1] == 21 && v[2] == 36);
    }

    // stta-image.bin (#3175): nur Rümpfe ersetzter Funktionen im Abschnitt löschen, Rest bleibt
    {
        uint8_t file[0x40];
        std::memset(file, 0x11, sizeof file);
        const re::Body bodies[] = {
            {0x1000, 0x1000, 0x1003},  // ersetzt: Datei 0x10..0x13
            {0x1008, 0x1008, 0x100b},  // nicht ersetzt
            {0x1000, 0x1012, 0x1015},  // zweiter Bereich derselben Funktion: Datei 0x22..0x25
            {0x1030, 0x1030, 0x1031},  // außerhalb des Abschnitts (0x1000 + 0x20)
        };
        size_t n = re::wipe_bodies(file, sizeof file, 0x1000, 0x10, 0x20, bodies,
                                   [](uint32_t e) { return e == 0x1000 || e == 0x1030; });
        CHECK(n == 8);
        CHECK(file[0x0f] == 0x11 && file[0x10] == 0xcc && file[0x13] == 0xcc && file[0x14] == 0x11);
        CHECK(file[0x18] == 0x11 && file[0x21] == 0x11 && file[0x22] == 0xcc && file[0x25] == 0xcc);
        CHECK(file[0x26] == 0x11 && file[0x30] == 0x11 && file[0x31] == 0x11);
    }

    // Startweg von stta.exe (#3175): Image, sobald stta-image.bin da ist; STTA_IMAGE=0, Off und Poison erzwingen Hooks
    {
        using launcher::use_image;
        CHECK(use_image(true, "", false) && !use_image(false, "", false));
        CHECK(use_image(false, "1", false) && !use_image(true, "0", false));
        CHECK(!use_image(true, "", true) && !use_image(true, "1", true));
        CHECK(use_image(true, "10", false) && !use_image(false, "10", false));
    }

    std::printf(g_fail ? "%d Fehler\n" : "alle Tests ok\n", g_fail);
    return g_fail ? 1 : 0;
}

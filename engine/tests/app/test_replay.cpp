// Aufzeichnung und Wiederholung der Eingabe (app/replay.h).
#include "app/replay.h"

#include "core/random.h"
#include "tests/test.h"

#include <map>

using namespace restta;

namespace {

// Laufender Einsatz (Parameter in_mission von ReplayControl::filter) als benannter Wert.
constexpr bool kInMission = true;
constexpr bool kOutsideMission = false;

using Frame = input::InputFrameData;

// Zufällige Takte

bool chance(MsvcRand& r, int percent) {
    return r.next() % 100 < percent;
}
int range(MsvcRand& r, int lo, int hi) {
    return lo + r.next() % (hi - lo + 1);
}
int wide(MsvcRand& r) {
    return (r.next() << 16 | r.next()) - 0x20000000;
}

void random_keys(MsvcRand& r, std::array<bool, 256>& set) {
    set.fill(false);
    if (chance(r, 40)) return;
    for (int i = range(r, 1, 5); i > 0; --i) set[static_cast<size_t>(range(r, 0, 255))] = true;
}

// Teil von mutate: Tasten, Tastendrücke und Umschalter.
void mutate_keys(MsvcRand& r, Frame& f) {
    if (chance(r, 20)) random_keys(r, f.down);
    if (chance(r, 20)) random_keys(r, f.pressed);
    if (chance(r, 20)) random_keys(r, f.released);
    if (chance(r, 20)) {
        f.presses.clear();
        for (int i = range(r, 0, 4); i > 0; --i)  // Beliebige Scancodes sind Absicht (Key hat uint8_t darunter).
            f.presses.push_back(
                static_cast<input::Key>(range(r, 0, 255)));  // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)
    }
    if (chance(r, 15)) f.mods = static_cast<uint8_t>(range(r, 0, 7));
}

// Teil von mutate: Maus.
void mutate_mouse(MsvcRand& r, Frame& f) {
    if (chance(r, 40)) {
        f.mouse.x = chance(r, 90) ? range(r, 0, 1023) : wide(r);
        f.mouse.y = chance(r, 90) ? range(r, 0, 767) : wide(r);
    }
    if (chance(r, 20)) {
        f.mouse.dx = range(r, -50, 50);
        f.mouse.dy = range(r, -50, 50);
    }
    if (chance(r, 10)) f.mouse.wheel = range(r, -3, 3);
    if (chance(r, 20)) f.mouse.buttons = static_cast<uint8_t>(range(r, 0, 255));
    if (chance(r, 15)) f.mouse.pressed = static_cast<uint8_t>(range(r, 0, 31));
    if (chance(r, 15)) f.mouse.released = static_cast<uint8_t>(range(r, 0, 31));
}

// Teil von mutate: Text, Taktlänge, Cursorbereich und Schalter.
void mutate_state(MsvcRand& r, Frame& f) {
    if (chance(r, 15)) {
        f.text.clear();
        // Jedes Byte, auch 0, Zeilenende, Leerzeichen und '#'.
        for (int i = range(r, 0, 6); i > 0; --i) f.text.push_back(static_cast<char>(range(r, 0, 255)));
    }
    if (chance(r, 15)) f.dt = chance(r, 50) ? 1.0 / 30.0 : static_cast<double>(r.next()) / 983041.0;
    if (chance(r, 8)) f.area = input::Rect{range(r, -5, 5), range(r, -5, 5), range(r, 1, 2000), range(r, 1, 2000)};
    if (chance(r, 8)) f.yz_swapped = !f.yz_swapped;
    if (chance(r, 8)) f.focus_lost = !f.focus_lost;
    if (chance(r, 8)) f.focused = !f.focused;
}

// Ändert einige Felder von f; über viele Aufrufe jedes Feld, auch zurück auf die Vorgabe. Reihenfolge der Ziehungen
// wie zuvor in einer Funktion: Tasten, Maus, Rest.
void mutate(MsvcRand& r, Frame& f) {
    mutate_keys(r, f);
    mutate_mouse(r, f);
    mutate_state(r, f);
}

app::InputLog random_log(uint32_t seed) {
    MsvcRand r(seed);
    app::InputLog log;
    log.header.level = "C" + std::to_string(range(r, 1, 3)) + "M" + std::to_string(range(r, 1, 7));
    log.header.seed = static_cast<uint32_t>(r.next()) * 131071u;
    log.header.training = chance(r, 50);
    if (chance(r, 50)) log.header.platoon = "C:/ein Ordner/#2/platoons/test.plt";
    log.header.area_width = range(r, 1, 2000);
    log.header.area_height = range(r, 1, 2000);
    uint64_t tick = 0;
    Frame f;
    for (int i = range(r, 0, 200); i > 0; --i) {
        tick += static_cast<uint64_t>(range(r, 1, 20));
        f = app::held_frame(f);
        mutate(r, f);
        log.entries.push_back({tick, f});
    }
    log.end_tick = tick + static_cast<uint64_t>(range(r, 0, 30));
    return log;
}

void check_same(const app::InputLog& a, const app::InputLog& b) {
    CHECK_EQ(a.header.version, b.header.version);
    CHECK_EQ(a.header.level, b.header.level);
    CHECK_EQ(a.header.seed, b.header.seed);
    CHECK_EQ(a.header.training, b.header.training);
    CHECK_EQ(a.header.platoon, b.header.platoon);
    CHECK_EQ(a.header.area_width, b.header.area_width);
    CHECK_EQ(a.header.area_height, b.header.area_height);
    CHECK_EQ(a.end_tick, b.end_tick);
    CHECK_EQ(a.entries.size(), b.entries.size());
    for (size_t i = 0; i < a.entries.size() && i < b.entries.size(); ++i) {
        CHECK_EQ(a.entries[i].tick, b.entries[i].tick);
        CHECK(app::same_frame(a.entries[i].frame, b.entries[i].frame));
    }
}

// Umgebung der Steuerung

struct Disk {
    std::map<std::string, std::string> files;
    bool read_only = false;

    app::ReplayControl::Links links() {
        app::ReplayControl::Links l;
        l.write_file = [this](const std::string& path, const std::string& text) {
            if (read_only) return false;
            files[path] = text;
            return true;
        };
        l.read_file = [this](const std::string& path) -> std::optional<std::string> {
            const auto it = files.find(path);
            if (it == files.end()) return std::nullopt;
            return it->second;
        };
        return l;
    }
};

app::InputLogHeader header(const char* level = "C1M2", uint32_t seed = 1) {
    app::InputLogHeader h;
    h.level = level;
    h.seed = seed;
    return h;
}

// Takt mit Spielcursor, Taktlänge wie in der Engine.
Frame at(int x, int y) {
    Frame f;
    f.mouse.x = x;
    f.mouse.y = y;
    f.dt = 1.0 / 30.0;
    return f;
}

input::InputFrame frame_of(const Frame& f) {
    return input::InputFrame::from_data(f);
}

struct Command {
    bool ok = false;
    std::vector<std::string> lines;
};

Command run(const debug::Registry& reg, const std::string& line) {
    Command c;
    const Result<debug::ParsedLine> p = debug::parse_line(line);
    if (!p) return c;
    const debug::Handler* h = reg.find(p->name);
    if (!h) return c;
    debug::Output out;
    c.ok = (*h)(p->args, out).kind() == debug::Outcome::Kind::Done;
    c.lines = out.lines();
    return c;
}

bool has_line(const Command& c, const std::string& line) {
    for (const std::string& l : c.lines)
        if (l == line) return true;
    return false;
}

}  // namespace

// Datei

TEST("app: Eingabeaufzeichnung verlustfrei für zufällige Takte") {
    for (uint32_t seed = 1; seed <= 200; ++seed) {
        const app::InputLog log = random_log(seed);
        const std::string text = app::format_input_log(log);
        const Result<app::InputLog> back = app::parse_input_log(text);
        REQUIRE(back);
        check_same(log, *back);
        CHECK_EQ(app::format_input_log(*back), text);
    }
}

TEST("app: Eingabeaufzeichnung schreibt nur Änderungen") {
    app::InputLog log;
    log.header = header();
    Frame f = at(320, 240);
    f.mouse.buttons = 1;
    f.mouse.pressed = 1;
    log.entries.push_back({1, f});
    log.entries.push_back({5, app::held_frame(f)});
    log.end_tick = 9;
    const std::string text = app::format_input_log(log);
    CHECK(text.find("t 1 pos=320,240 mb=1 mbp=1 dt=0.03333333333333333\n") != std::string::npos);
    CHECK(text.find("t 5\n") != std::string::npos);
    CHECK(text.rfind("restta-input 1\nlevel C1M2\nseed 1\ntraining 0\nplatoon -\narea 640 480\nend 9\n", 0) == 0);
}

TEST("app: Eingabeaufzeichnung mit CRLF, Kommentaren und leeren Zeilen") {
    const Result<app::InputLog> log = app::parse_input_log(
        "# Kopf\r\nrestta-input 1\r\n\r\nlevel C1M2  # Name\r\nseed 7\r\ntraining 1\r\nplatoon a b.plt\r\n"
        "area 800 600\r\nend 40\r\nt 3 down=1e,2a keys=1e text=4142 mods=1 # Taste\r\nt 4 pos=1,2\r\n");
    REQUIRE(log);
    CHECK_EQ(log->header.level, std::string("C1M2"));
    CHECK_EQ(log->header.seed, 7u);
    CHECK(log->header.training);
    CHECK_EQ(log->header.platoon, std::string("a b.plt"));
    CHECK_EQ(log->header.area_height, 600);
    REQUIRE(log->entries.size() == 2);
    CHECK(log->entries[0].frame.down[0x1e] && log->entries[0].frame.down[0x2a]);
    CHECK_EQ(log->entries[0].frame.text, std::string("AB"));
    // Der zweite Takt behält Gehaltenes, ohne Kanten und Text.
    CHECK(log->entries[1].frame.down[0x1e]);
    CHECK(log->entries[1].frame.presses.empty());
    CHECK(log->entries[1].frame.text.empty());
    CHECK_EQ(static_cast<int>(log->entries[1].frame.mods), 1);
}

TEST("app: kaputte Eingabeaufzeichnung nennt die Zeile") {
    const std::string head = "restta-input 1\nlevel C1M2\nseed 1\ntraining 0\nplatoon -\narea 640 480\nend 10\n";
    REQUIRE(app::parse_input_log(head));
    const struct {
        std::string text;
        int line;
    } cases[] = {
        {"", 0},
        {"restta-eingabe 1\n", 1},
        {"restta-input 2\n", 1},
        {"restta-input 1\nlevel\n", 2},
        {"restta-input 1\nlevel C1M2\nseed -1\n", 3},
        {"restta-input 1\nlevel C1M2\n", 2},       // Kopf unvollständig
        {"restta-input 1\nlevel C1M2\nt 1\n", 3},  // t vor dem Kopf
        {head + "seed 2\n", 8},                    // doppelt
        {head + "unsinn 1\n", 8},
        {head + "t 0\n", 8},
        {head + "t 3\nt 3\n", 9},  // nicht aufsteigend
        {head + "t 11\n", 8},      // hinter end
        {head + "t 1\nt x\n", 9},
        {head + "t 1 pos=1\n", 8},
        {head + "t 1 mb=256\n", 8},
        {head + "t 1 down=100\n", 8},
        {head + "t 1 text=4\n", 8},
        {head + "t 1 text=zz\n", 8},
        {head + "t 1 dt=nan\n", 8},
        {head + "t 1 area=0,0,0,480\n", 8},
        {head + "t 1 focus=2\n", 8},
        {head + "t 1 neu=1\n", 8},
        {head + "t 1 pos\n", 8},
    };
    for (const auto& c : cases) {
        const Result<app::InputLog> r = app::parse_input_log(c.text);
        CHECK(!r);
        if (r) continue;
        const std::string want = "Zeile " + std::to_string(c.line) + ":";
        if (r.error().find(want) == std::string::npos)
            test::fail(__FILE__, __LINE__, "erwartet " + want + " bekommen " + r.error());
    }
}

TEST("app: held_frame nimmt Kanten weg und behält Gehaltenes") {
    MsvcRand r(5);
    Frame f;
    for (int i = 0; i < 50; ++i) mutate(r, f);
    const Frame h = app::held_frame(f);
    CHECK(h.down == f.down);
    CHECK_EQ(h.mouse.x, f.mouse.x);
    CHECK_EQ(h.dt, f.dt);
    CHECK(h.presses.empty() && h.text.empty() && !h.focus_lost);
    CHECK_EQ(h.mouse.wheel + h.mouse.dx + h.mouse.dy + h.mouse.pressed + h.mouse.released, 0);
    CHECK(app::same_frame(h, app::held_frame(h)));
}

// Aufzeichnung

TEST("app: Aufzeichnung zählt die Takte des Einsatzes und schreibt beim Ende") {
    Disk disk;
    app::CommandLine cl;
    cl.record_path = "lauf.rinp";
    app::ReplayControl rc(cl, disk.links());
    REQUIRE(rc.load());
    CHECK(rc.replay_header() == nullptr);
    CHECK(!rc.replaying());

    // Vor dem Einsatz und während des Ladens: durchreichen, nicht zählen.
    CHECK_EQ(rc.filter(frame_of(at(1, 1)), false, 1).mouse().x, 1);
    rc.mission_started(header());
    CHECK_EQ(rc.filter(frame_of(at(2, 2)), false, 2).mouse().x, 2);

    for (uint64_t t = 1; t <= 10; ++t) {
        Frame f = at(t < 5 ? 100 : 200, 50);
        if (t == 7) f.mouse.wheel = 1;
        CHECK_EQ(rc.filter(frame_of(f), true, 100 + t).mouse().x, f.mouse.x);
    }
    CHECK(disk.files.empty());
    rc.mission_ended();
    const Result<app::InputLog> log = app::parse_input_log(disk.files["lauf.rinp"]);
    REQUIRE(log);
    CHECK_EQ(log->end_tick, 10u);
    REQUIRE(log->entries.size() == 3);  // 1 erster Takt, 5 Bewegung, 7 Rad (8 gleicht dem gehaltenen Zustand)
    CHECK_EQ(log->entries[0].tick, 1u);
    CHECK_EQ(log->entries[1].tick, 5u);
    CHECK_EQ(log->entries[2].tick, 7u);

    // Ein zweiter Aufruf von mission_ended schreibt nichts mehr; der nächste Einsatz bekommt eine eigene Datei.
    disk.files.clear();
    rc.mission_ended();
    CHECK(disk.files.empty());
    rc.mission_started(header("C1M3", 4));
    rc.filter(frame_of(at(3, 3)), true, 200);
    rc.mission_ended();
    CHECK_EQ(disk.files.size(), size_t{1});
    const Result<app::InputLog> second = app::parse_input_log(disk.files["lauf-2.rinp"]);
    REQUIRE(second);
    CHECK_EQ(second->header.level, std::string("C1M3"));
    CHECK_EQ(second->end_tick, 1u);
}

TEST("app: Rauschen der Taktlänge ergibt keinen Eintrag, die Wiederholung nimmt die laufende Uhr") {
    Disk disk;
    app::CommandLine cl;
    cl.record_path = "l";
    app::ReplayControl rc(cl, disk.links());
    rc.mission_started(header());
    for (uint64_t t = 1; t <= 90; ++t) {
        // Wie die logische Uhr: Differenz zweier Zeiten n / 30.
        Frame f = at(7, 7);
        f.dt = static_cast<double>(t) / 30.0 - static_cast<double>(t - 1) / 30.0;
        rc.filter(frame_of(f), true, t);
    }
    rc.mission_ended();
    const Result<app::InputLog> log = app::parse_input_log(disk.files["l"]);
    REQUIRE(log);
    CHECK_EQ(log->entries.size(), size_t{1});

    app::CommandLine replay;
    replay.replay_path = "l";
    app::ReplayControl again(replay, disk.links());
    REQUIRE(again.load());
    again.mission_started(header());
    Frame live = at(1, 1);
    live.dt = 0.05;
    const input::InputFrame f = again.filter(frame_of(live), true, 1);
    CHECK_EQ(f.mouse().x, 7);
    CHECK_EQ(f.dt(), 0.05);
}

TEST("app: Einsatz ohne Takt schreibt keine Aufzeichnung") {
    Disk disk;
    app::CommandLine cl;
    cl.record_path = "lauf.rinp";
    app::ReplayControl rc(cl, disk.links());
    rc.mission_started(header());
    rc.mission_ended();
    CHECK(disk.files.empty());
}

// Wiederholung

TEST("app: --replay ohne lesbare Datei scheitert") {
    Disk disk;
    app::CommandLine cl;
    cl.replay_path = "fehlt.rinp";
    app::ReplayControl missing(cl, disk.links());
    const Status a = missing.load();
    REQUIRE(!a);
    CHECK(a.error().find("fehlt.rinp") != std::string::npos);
    disk.files["fehlt.rinp"] = "restta-input 1\nunsinn\n";
    app::ReplayControl broken(cl, disk.links());
    const Status b = broken.load();
    REQUIRE(!b);
    CHECK(b.error().find("Zeile 2") != std::string::npos);
    CHECK(broken.replay_header() == nullptr);
    CHECK(!broken.replaying());
}

TEST("app: Wiederholung ersetzt bis end_tick und gibt danach durch") {
    app::InputLog log;
    log.header = header("C1M2", 9);
    Frame click = at(300, 200);
    click.mouse.pressed = 1;
    click.mouse.buttons = 1;
    log.entries.push_back({2, click});
    Frame up = app::held_frame(click);
    up.mouse.buttons = 0;
    up.mouse.released = 1;
    log.entries.push_back({4, up});
    log.end_tick = 6;
    Disk disk;
    disk.files["lauf.rinp"] = app::format_input_log(log);
    app::CommandLine cl;
    cl.replay_path = "lauf.rinp";
    app::ReplayControl rc(cl, disk.links());
    REQUIRE(rc.load());
    REQUIRE(rc.replay_header() != nullptr);
    CHECK_EQ(rc.replay_header()->seed, 9u);
    CHECK(rc.replaying());  // schon vor dem Einsatz, damit auch das Laden im Zeitraffer läuft

    const input::InputFrame live = frame_of(at(1, 1));
    CHECK_EQ(rc.filter(live, kOutsideMission, 1).mouse().x, 1);
    rc.mission_started(header("C1M2", 9));
    CHECK_EQ(rc.filter(live, kOutsideMission, 2).mouse().x, 1);  // lädt noch

    const input::InputFrame t1 = rc.filter(live, kInMission, 3);
    CHECK_EQ(t1.mouse().x, 0);  // kein Eintrag vor Takt 2: Vorgaben
    const input::InputFrame t2 = rc.filter(live, kInMission, 4);
    CHECK_EQ(t2.mouse().x, 300);
    CHECK_EQ(static_cast<int>(t2.mouse().pressed), 1);
    const input::InputFrame t3 = rc.filter(live, kInMission, 5);
    CHECK_EQ(static_cast<int>(t3.mouse().pressed), 0);  // Takt ohne Eintrag: gehalten ohne Kante
    CHECK_EQ(static_cast<int>(t3.mouse().buttons), 1);
    CHECK_EQ(static_cast<int>(rc.filter(live, kInMission, 6).mouse().released), 1);
    CHECK_EQ(rc.filter(live, kInMission, 7).mouse().x, 300);
    CHECK(rc.replaying());
    CHECK_EQ(rc.filter(live, kInMission, 8).mouse().x, 300);  // Takt 6 = end_tick
    CHECK(!rc.replaying());
    const input::InputFrame after = rc.filter(live, kInMission, 9);
    CHECK_EQ(after.mouse().x, 1);
    CHECK(!after.focus_lost());  // am Ende war nichts gehalten

    // Ein Neustart wird nicht noch einmal wiederholt.
    rc.mission_ended();
    rc.mission_started(header("C1M2", 9));
    CHECK_EQ(rc.filter(live, kInMission, 20).mouse().x, 1);
}

TEST("app: gehaltene Taste am Ende der Wiederholung gibt focus_lost") {
    app::InputLog log;
    log.header = header();
    Frame f = at(10, 10);
    f.down[static_cast<size_t>(input::Key::LeftShift)] = true;
    log.entries.push_back({1, f});
    log.end_tick = 1;
    Disk disk;
    disk.files["l"] = app::format_input_log(log);
    app::CommandLine cl;
    cl.replay_path = "l";
    app::ReplayControl rc(cl, disk.links());
    REQUIRE(rc.load());
    rc.mission_started(header());
    CHECK(rc.filter(frame_of(at(1, 1)), true, 1).down(input::Key::LeftShift));
    const input::InputFrame first = rc.filter(frame_of(at(1, 1)), true, 2);
    CHECK(first.focus_lost());
    CHECK(!first.down(input::Key::LeftShift));
    CHECK(!rc.filter(frame_of(at(1, 1)), true, 3).focus_lost());
}

TEST("app: Wiederholung endet mit dem Einsatz") {
    app::InputLog log;
    log.header = header();
    log.end_tick = 100;
    Disk disk;
    disk.files["l"] = app::format_input_log(log);
    app::CommandLine cl;
    cl.replay_path = "l";
    app::ReplayControl rc(cl, disk.links());
    REQUIRE(rc.load());
    rc.mission_started(header());
    rc.filter(frame_of(at(1, 1)), true, 1);
    CHECK(rc.replaying());
    rc.mission_ended();
    CHECK(!rc.replaying());
}

TEST("app: Aufzeichnen und Wiederholen ergibt dieselben Takte") {
    // Takte wie aus der Abtastung: Ereignisse über input::InputSampler.
    Disk disk;
    app::CommandLine record;
    record.record_path = "a.rinp";
    app::ReplayControl rc(record, disk.links());
    input::InputSampler sampler;
    std::vector<Frame> delivered;
    rc.mission_started(header());
    MsvcRand r(77);
    for (uint64_t t = 1; t <= 600; ++t) {
        platform::Event e;
        if (chance(r, 20)) {
            e.type = platform::EventType::MouseMove;
            e.x = range(r, 0, 639);
            e.y = range(r, 0, 479);
            sampler.on_event(e);
        }
        if (chance(r, 10)) {
            e.type = chance(r, 50) ? platform::EventType::MouseDown : platform::EventType::MouseUp;
            e.button = chance(r, 50) ? 1 : 2;
            sampler.on_event(e);
        }
        if (chance(r, 10)) {
            e.type = chance(r, 50) ? platform::EventType::KeyDown : platform::EventType::KeyUp;
            e.key = static_cast<input::Key>(range(r, 1, 0x50));
            sampler.on_event(e);
        }
        delivered.push_back(rc.filter(sampler.end_tick(1.0 / 30.0), true, t).data());
    }
    rc.mission_ended();

    app::CommandLine replay;
    replay.replay_path = "a.rinp";
    replay.record_path = "b.rinp";
    app::ReplayControl again(replay, disk.links());
    REQUIRE(again.load());
    again.mission_started(header());
    for (uint64_t t = 1; t <= 600; ++t) {
        const input::InputFrame f = again.filter(frame_of(at(5, 5)), true, 9000 + t);
        if (!app::same_frame(f.data(), delivered[static_cast<size_t>(t - 1)])) {
            test::fail(__FILE__, __LINE__, "Takt " + std::to_string(t) + " weicht ab");
            break;
        }
    }
    CHECK(!again.replaying());
    again.mission_ended();
    // Die Aufzeichnung der Wiederholung ist dieselbe Datei.
    CHECK_EQ(disk.files["b.rinp"], disk.files["a.rinp"]);
}

// Debug-Befehle

TEST("app: Debug replay und snapshot save") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    Disk disk;
    app::CommandLine cl;
    cl.script_path = "C:/skripte/lauf.txt";
    app::ReplayControl rc(cl, disk.links());
    rc.register_debug(reg);

    Command state = run(reg, "replay");
    CHECK(state.ok);
    CHECK(has_line(state, "aufnahme: aus"));
    CHECK(has_line(state, "wiederholung: aus"));
    CHECK(!run(reg, "snapshot save a.rinp").ok);  // noch kein Einsatz

    rc.mission_started(header());
    for (uint64_t t = 1; t <= 5; ++t) rc.filter(frame_of(at(static_cast<int>(t), 0)), true, t);
    state = run(reg, "replay");
    CHECK(has_line(state, "aufnahme: an"));
    CHECK(has_line(state, "tick: 5"));
    CHECK(has_line(state, "end_tick: 0"));
    CHECK(has_line(state, "einträge: 5"));

    const Command save = run(reg, "snapshot save a.rinp");
    CHECK(save.ok);
    CHECK(has_line(save, "snapshot: C:/skripte/a.rinp"));
    CHECK(has_line(save, "end_tick: 5"));
    const Result<app::InputLog> log = app::parse_input_log(disk.files["C:/skripte/a.rinp"]);
    REQUIRE(log);
    CHECK_EQ(log->end_tick, 5u);
    CHECK_EQ(log->entries.size(), size_t{5});

    // Der Stand läuft weiter; nach dem Ende des Einsatzes bleibt er abrufbar. Absolute Pfade gelten wie sie sind.
    rc.filter(frame_of(at(5, 0)), true, 6);
    rc.mission_ended();
    CHECK(run(reg, "snapshot save D:/b.rinp").ok);
    const Result<app::InputLog> later = app::parse_input_log(disk.files["D:/b.rinp"]);
    REQUIRE(later);
    CHECK_EQ(later->end_tick, 6u);
    // Ohne --record schreibt das Ende des Einsatzes nichts.
    CHECK_EQ(disk.files.size(), size_t{2});

    CHECK(!run(reg, "snapshot").ok);
    CHECK(!run(reg, "snapshot load a.rinp").ok);
    disk.read_only = true;
    CHECK(!run(reg, "snapshot save c.rinp").ok);
}

TEST("app: snapshot save nimmt den Pfad der Debug-Konsole, wenn verbunden") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    Disk disk;
    app::ReplayControl::Links links = disk.links();
    links.resolve_path = [](std::string_view p) { return "ziel/" + std::string(p); };
    app::ReplayControl rc(app::CommandLine{}, links);
    rc.register_debug(reg);
    rc.mission_started(header());
    rc.filter(frame_of(at(1, 1)), true, 1);
    CHECK(run(reg, "snapshot save a.rinp").ok);
    CHECK_EQ(disk.files.count("ziel/a.rinp"), size_t{1});
}

TEST("app: load meldet die Befehle am aktiven Register an") {
    Disk disk;
    debug::Registry reg;
    debug::set_active(&reg);
    {
        app::ReplayControl rc(app::CommandLine{}, disk.links());
        CHECK(rc.load());
        CHECK(reg.find("replay") != nullptr);
        CHECK(reg.find("snapshot") != nullptr);
    }
    debug::set_active(nullptr);
    CHECK(reg.find("replay") == nullptr);  // beim Zerstören abgemeldet
}

TEST("app: ohne --record und ohne Debug-Befehle wird nicht aufgezeichnet") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    Disk disk;
    app::ReplayControl rc(app::CommandLine{}, disk.links());
    REQUIRE(rc.load());
    rc.mission_started(header());
    CHECK_EQ(rc.filter(frame_of(at(3, 4)), true, 1).mouse().y, 4);
    rc.register_debug(reg);  // zu spät für diesen Einsatz: der Anfang fehlte
    rc.filter(frame_of(at(3, 5)), true, 2);
    CHECK(!run(reg, "snapshot save a.rinp").ok);
    rc.mission_ended();
    CHECK(disk.files.empty());
}

// Klassentabelle der Skriptsequenzen (mission/sequence_class_table.h, Paket w9-sequenzen): Suchregeln, Gegenprobe gegen
// die Exe (Namen, Paartabellen, Modelle, Einträge, Nummern im Code) und gegen alle .sse der Installation (jede Klasse,
// jeder Befehl, jeder Eintrag, den eine Klasse braucht).
#include "exe_image.h"
#include "test.h"

#include "core/files.h"
#include "game/units/type_catalog.h"
#include "mission/sequence_class_table.h"
#include "world/sse_file.h"

#include <algorithm>
#include <map>
#include <set>
#include <span>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::mission;
namespace units = restta::game::units;

namespace {

std::string lower(std::string_view s) {
    std::string out(s);
    for (char& c : out)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return out;
}

// Alle Skriptsequenzen unter export/sse (Unterordner je Einsatz und die zwei gemeinsamen Dateien oben).
std::vector<std::string> all_sequences(const files::FileSystem& fs) {
    std::vector<std::string> out;
    for (const std::string& name : fs.list("export/sse")) {
        const std::string path = "export/sse/" + name;
        if (lower(name).ends_with(".sse")) {
            out.push_back(path);
            continue;
        }
        for (const std::string& file : fs.list(path))
            if (lower(file).ends_with(".sse")) out.push_back(path + "/" + file);
    }
    return out;
}

std::vector<std::string> split(const std::string& s) {
    std::vector<std::string> out;
    std::string w;
    for (const char c : s + " ") {
        if (c != ' ' && c != '\t') {
            w += c;
        } else if (!w.empty()) {
            out.push_back(w);
            w.clear();
        }
    }
    return out;
}

// Meldet Abweichungen einer Klasse gegen die Exe mit dem Klassennamen vorne.
struct ClassReport {
    std::string where;
    void bad(const std::string& what) const { test::fail(__FILE__, __LINE__, where + what); }
};

// Nachrichten- oder Tonnummer als Direktwert (push imm32 oder mov reg, imm32) im Code.
bool code_has(std::span<const uint8_t> code, int32_t v) {
    for (size_t i = 0; i + 5 <= code.size(); ++i) {
        if (code[i] != 0x68 && (code[i] < 0xb8 || code[i] > 0xbf)) continue;
        if (load_le32(code.data() + i + 1) == static_cast<uint32_t>(v)) return true;
    }
    return false;
}

// Name, Paartabelle, Modell und Objekt aus Nachricht 1 stehen so in der Exe.
void check_class_strings(const test::ExeImage& exe, const SequenceClassEntry& c, const ClassReport& r) {
    if (lower(exe.cstring(c.name_address)) != lower(c.name)) r.bad("Name");
    for (size_t i = 0; i < c.commands.size(); ++i) {
        const uint32_t at = c.table_address + static_cast<uint32_t>(i) * 8;
        if (exe.cstring(exe.u32(at)) != c.commands[i].name || exe.i32(at + 4) != c.commands[i].value)
            r.bad("Paartabelle Eintrag " + std::to_string(i));
    }
    if (!c.model.empty() && exe.cstring(c.model_address) != c.model) r.bad("Modell");
    if (!c.init_object.empty() && exe.cstring(c.init_object_address) != c.init_object) r.bad("Objekt aus Nachricht 1");
}

// Jede Nachrichten- und Tonnummer steht als Direktwert im Code der Klasse, Einträge und Modelle der Schritte als Text.
void check_class_code(const test::ExeImage& exe, const SequenceClassEntry& c, const ClassReport& r) {
    const auto code = exe.bytes(c.code, c.code_size);
    REQUIRE(code.size() == c.code_size);
    for (const SequenceCommandEntry& e : c.commands) {
        if (e.message != 0 && !code_has(code, e.message)) r.bad(std::string(e.name) + " Nachricht");
        if (e.sound >= 0 && !code_has(code, e.sound)) r.bad(std::string(e.name) + " Ton");
    }
    for (const auto steps : {c.init, c.end}) {
        for (const SequenceStep& s : steps) {
            if (s.message != 0 && !code_has(code, s.message))
                r.bad("Nachricht eines Schritts " + std::to_string(s.message));
            if (s.component_address != 0 && exe.cstring(s.component_address) != s.component)
                r.bad("Eintrag " + std::string(s.component));
            if (!s.model.empty() && exe.cstring(s.model_address) != s.model) r.bad("Modell " + std::string(s.model));
            CHECK(s.type < 214);
        }
    }
}

struct BlockSearch {
    int blocks = 0;
    int found = 0;
};

// Sucht den Namen ohne Groß-/Kleinschreibung in jedem Block der Exe (Code und Daten ab 0x401000).
BlockSearch search_blocks(const test::ExeImage& exe, const std::string& needle) {
    BlockSearch r;
    for (uint32_t va = 0x401000; va < 0x600000; va += 0x1000) {
        auto data = exe.bytes(va, 0x1020);
        if (data.empty()) data = exe.bytes(va, 0x1000);  // letzter Block eines Abschnitts
        if (data.empty()) continue;
        ++r.blocks;
        const auto it = std::search(data.begin(), data.end(), needle.begin(), needle.end(), [](uint8_t a, char b) {
            return (a >= 'A' && a <= 'Z' ? a - 'A' + 'a' : a) == static_cast<uint8_t>(b);
        });
        if (it != data.end()) ++r.found;
    }
    return r;
}

// Jeder Befehl jedes Schlüssels jedes Eintrags einer Datei.
template <typename Fn>
void for_each_command(const world::SseFile& f, Fn fn) {
    for (const world::SseComponent& c : f.components)
        for (const world::SseCommandKey& k : c.commands)
            for (const world::SseCommand& cmd : k.commands) fn(cmd);
}

// Was alle .sse zusammen ergeben.
struct SseTally {
    std::set<std::string> missing_classes, unknown_commands;
    std::map<std::string, int> created;
};

// Eine Datei: Einträge, die eine Klasse oder ein Befehl braucht, müssen in ihr stehen.
struct SseFileCheck {
    const std::string& path;
    const world::SseFile& file;
    SseTally& tally;
    std::map<std::string, const SequenceClassEntry*> objects;  // Name der Aufgabe -> Klasse

    void need(std::string_view component, const std::string& why) const {
        if (!file.find(component))
            test::fail(__FILE__, __LINE__, path + ": Eintrag [" + std::string(component) + "] fehlt (" + why + ")");
    }
    // Befehl 7 legt ein Objekt einer Klasse an; die Einträge ihrer Schritte müssen in der Datei stehen.
    void create(const world::SseCommand& cmd) {
        const SequenceClassEntry* cls = find_sequence_class(cmd.args[0]);
        if (!cls) {
            tally.missing_classes.insert(cmd.args[0] + " (" + path + ")");
            return;
        }
        ++tally.created[std::string(cls->name)];
        objects[lower(cmd.args[1])] = cls;
        for (const auto steps : {cls->init, cls->end})
            for (const SequenceStep& s : steps)
                if (!s.component.empty() && s.component != "@") need(s.component, std::string(cls->name));
    }
    // Befehl 8 an ein angelegtes Objekt: Einträge, an die der Befehl bindet oder die er anlegt.
    void command(const world::SseCommand& cmd, const units::TypeCatalog& types) {
        const auto it = objects.find(lower(cmd.args[0]));
        if (it == objects.end()) return;
        const SequenceCommandEntry* e = find_sequence_command(*it->second, cmd.args[1]);
        if (!e) {
            tally.unknown_commands.insert(std::string(it->second->name) + " " + cmd.args[1]);
            return;
        }
        const std::vector<std::string> w = split(cmd.args.size() > 2 ? cmd.args[2] : std::string{});
        const std::string why = std::string(it->second->name) + " " + cmd.args[1];
        if (e->action == SequenceAction::BindFixed || e->action == SequenceAction::ReleaseFixed) need(e->text, why);
        if (e->action == SequenceAction::BindArg && !w.empty()) need(w[0], why);
        if (e->action == SequenceAction::Anim && w.size() >= 3) need(w[2], why);
        if (e->action == SequenceAction::CreateUnit) {
            REQUIRE(w.size() >= 2);
            CHECK(types.index_of(w[0]).has_value());
            need(w[1], why);
        }
        if (e->action == SequenceAction::DestroyExtra && !w.empty()) need(w[0], why);
    }
};

}  // namespace

TEST("mission: Sequenz Klassentabelle Suchregeln") {
    CHECK_EQ(sequence_classes().size(), size_t{61});
    const SequenceClassEntry* c = find_sequence_class("ssc1m4ss1");  // ohne Groß-/Kleinschreibung (0x538280)
    REQUIRE(c != nullptr);
    CHECK_EQ(c->name, std::string_view("SSC1M4SS1"));
    // ORIGINAL: c1m4_ds10in.sse legt eine Klasse an, die die Exe nicht anmeldet; der Eintrag hält das fest.
    const SequenceClassEntry* truck = find_sequence_class("ssc1m4TRUCKDROPIN");
    REQUIRE(truck != nullptr);
    CHECK_EQ(truck->name_address, 0u);
    CHECK(truck->commands.empty());
    CHECK(find_sequence_class("FlareEffect2") != nullptr);
    CHECK(find_sequence_class("NichtDa") == nullptr);
    // ORIGINAL: "SetUnitMode" steht zweimal; pair_table_lookup_51ca20 liefert den ersten (Wert 0, ohne Fall).
    const SequenceCommandEntry* e = find_sequence_command(*c, "setunitmode");
    REQUIRE(e != nullptr);
    CHECK_EQ(e->value, 0);
    CHECK(e->action == SequenceAction::None);
    CHECK_EQ(find_sequence_command(*c, "PickupTrucksGone")->message, 0x93d);
    // ORIGINAL: Das Frachtschiff kennt "Die" nicht, nur "Die2" (Wert -1, ohne Wirkung).
    const SequenceClassEntry* cargo = find_sequence_class("SSCargoShipM");
    REQUIRE(cargo != nullptr);
    CHECK(find_sequence_command(*cargo, "Die") == nullptr);
    CHECK(find_sequence_command(*cargo, "Die2")->action == SequenceAction::Die);
    // 0x915 beim Schließen der Tür, 0x917 bei Land (Rückholboot).
    CHECK_EQ(find_sequence_command(*find_sequence_class("SSDropShip"), "DropShipDoorClose")->message, 0x915);
    CHECK(find_sequence_command(*find_sequence_class("SSDropShip"), "DropShipDoorOpen")->action ==
          SequenceAction::Disembark);
    CHECK_EQ(find_sequence_command(*find_sequence_class("SSRetrievalBoat"), "land")->message, 0x917);
}

TEST("mission: Sequenz Klassentabelle gegen die Exe (Namen, Paartabellen, Modelle, Einträge, Nummern im Code)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    for (const SequenceClassEntry& c : sequence_classes()) {
        if (c.name_address == 0) continue;
        const ClassReport report{std::string(c.name) + ": "};
        check_class_strings(exe, c, report);
        check_class_code(exe, c, report);
    }
    for (const SequenceAttachEntry& a : sequence_attach_entries()) {
        REQUIRE(a.components.size() == a.addresses.size());
        for (size_t i = 0; i < a.components.size(); ++i)
            CHECK_EQ(exe.cstring(a.addresses[i]), std::string(a.components[i]));
    }
    // Nicht angemeldet: Der Name steht in keinem Block der Exe (Code und Daten ab 0x401000).
    const BlockSearch search = search_blocks(exe, "ssc1m4truckdropin");
    CHECK(search.blocks > 300);
    CHECK_EQ(search.found, 0);
    // Klasse 0x1f: Meldung 0xc13 am Ende, Logzeilen.
    const auto h = exe.bytes(0x51bbc0, 676);
    const uint8_t c13[5] = {0x68, 0x13, 0x0c, 0x00, 0x00};
    CHECK(std::search(h.begin(), h.end(), c13, c13 + 5) != h.end());
    CHECK_EQ(exe.cstring(0x58ac58), std::string("SS: [%s] Starting! Fsynch=0x%x\n"));
    CHECK_EQ(exe.cstring(0x58abec), std::string("SS: [%s] Killed!\n"));
}

TEST("mission: Sequenz alle 135 .sse: jede Klasse bekannt, Befehle und Einträge der Klassen vorhanden") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const std::vector<std::string> paths = all_sequences(fs);
    CHECK_EQ(paths.size(), size_t{135});
    const units::TypeCatalog types(units::type_table());
    SseTally tally;
    for (const std::string& path : paths) {
        Diagnostics diag;
        auto f = world::load_sse(fs, path, &diag);
        REQUIRE(f.ok());
        CHECK(diag.empty());
        SseFileCheck check{path, *f, tally, {}};
        for_each_command(*f, [&](const world::SseCommand& cmd) {
            if (cmd.op == 7 && cmd.args.size() >= 2) check.create(cmd);
        });
        for_each_command(*f, [&](const world::SseCommand& cmd) {
            if (cmd.op == 8 && cmd.args.size() >= 2) check.command(cmd, types);
        });
    }
    for (const std::string& m : tally.missing_classes) test::fail(__FILE__, __LINE__, "Klasse fehlt: " + m);
    // Befehle, die die Paartabelle der Klasse nicht kennt (im Original ohne Wirkung, Wert -1).
    // ORIGINAL: Tippfehler und falsche Namen in den Dateien ("StoptBackThrusters", "DropShipGeaUp", "Die" statt
    // "Die2", "CreateDObject" an Klassen ohne diesen Fall) und die nicht angemeldete Klasse.
    std::string all;
    for (const std::string& u : tally.unknown_commands) all += u + "; ";
    CHECK_EQ(all, std::string("CaptureShip CreateDObject; FlareEffect2 SetRate; MedevacBoat CreateDObject; "
                              "SSCargoShipM Die; SSDS10Ship DS10ShipDoorClose; SSDS10Ship DS10ShipFly; "
                              "SSDS10Ship DS10ShipGearUp; SSDS10Ship DestroyUnit; SSDS10Ship ShipFly; "
                              "SSDropShip CreateDObject; SSDropShipM DropShipGeaUp; SSDropShipM DropShipLand; "
                              "SSRetrievalBoat StoptBackThrusters; ssc1m4TRUCKDROPIN SetUnitMode; "));
    CHECK_EQ(tally.created["C2M3Terran"], 6);
    CHECK_EQ(tally.created["FlareEffect2"], 1);
    CHECK_EQ(tally.created["ssc1m4TRUCKDROPIN"], 1);
    CHECK_EQ(tally.created["SSDS10Ship"], 35);
    // Jede Klasse der Tabelle kommt in einer Datei vor, außer SSDS10ShipM (im Original angemeldet, von keiner Datei
    // angelegt).
    std::string unused;
    for (const SequenceClassEntry& c : sequence_classes())
        if (tally.created[std::string(c.name)] == 0) unused += std::string(c.name) + "; ";
    CHECK_EQ(unused, std::string("SSDS10ShipM; "));
    // Einträge, an die die Missionsskripte binden.
    const auto has_all = [&](const char* path, std::initializer_list<std::string_view> names) {
        auto f = world::load_sse(fs, path);
        REQUIRE(f.ok());
        for (const std::string_view n : names) CHECK(f->find(n) != nullptr);
    };
    has_all("export/sse/c1m4/c1m4_transports.sse", {"MITransport12", "MITransport13", "MITransport15"});
    has_all("export/sse/c1m5/ss2.sse", {"Eng01", "Eng02", "Eng03"});
    has_all("export/sse/c1m5/ss4.sse", {"Eng01", "Eng02", "Eng03", "Civilian01", "Civilian02"});
}

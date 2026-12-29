// Zusammenbau der Front-End-Tests (test_frontend_flow*.cpp): Kern, Wurzel-Attrappe, Front End, Eingabe je Takt, und
// die Helfer, die mehrere Testdateien brauchen. Die Definitionen stehen in test_frontend_flow.cpp.
#pragma once

#include "frontend_flow_fakes.h"

#include "core/debug_commands.h"
#include "core/tasks.h"
#include "game/flow.h"
#include "game_data/platoon_file.h"
#include "input/input_frame.h"
#include "mission/mission_result.h"
#include "ui/canvas.h"
#include "ui/editbox.h"
#include "ui/frontend/campaign.h"
#include "ui/frontend/frontend_table.h"
#include "ui/widget.h"

#include <cstdint>
#include <initializer_list>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace frontend_flow {

// Macht das Register für die Dauer eines Tests zum aktiven (Befehle der Bildschirme melden sich dort an).
class ActiveRegistry {
public:
    explicit ActiveRegistry(debug::Registry& registry) { debug::set_active(&registry); }
    ~ActiveRegistry() { debug::set_active(nullptr); }
    ActiveRegistry(const ActiveRegistry&) = delete;
    ActiveRegistry& operator=(const ActiveRegistry&) = delete;
    ActiveRegistry(ActiveRegistry&&) = delete;
    ActiveRegistry& operator=(ActiveRegistry&&) = delete;
};

// Elter des Front Ends, zeichnet ChildEnded auf.
struct Ended {
    int64_t cls = -1;
    int64_t result = -1;
};
class ProbeTask final : public Task {
public:
    explicit ProbeTask(std::vector<Ended>& log) : log_(log) {}
    int64_t on_message(TaskKernel&, Msg msg, const MsgArgs& args) override {
        if (msg == Msg::ChildEnded) log_.push_back({args.a, args.b});
        return 0;
    }

private:
    std::vector<Ended>& log_;
};
inline constexpr TaskClass kProbeClass = 0x7e;

// Zusammenbau: Kern, Wurzel-Attrappe, Front End, Eingabe je Takt.
struct Rig {
    // save_dir: eigene Wurzel vor root, in die write_platoon schreibt (Laden und Speichern, Nachbesprechung).
    Rig(std::string root, bool with_data, const std::string& save_dir);
    explicit Rig(std::string root, bool with_data);

    // Wie die Engine: LocaleData der Sprache, dann die Ergänzung stta-re-locale.txt (Zeilen ab 1002, darunter
    // 0x406, 0x407, 0x433 des Front Ends).
    void load_locale();

    TaskId start(int64_t mode);
    void tick();
    void move(int x, int y);
    void button(bool down);
    // Linksklick an (x, y): ein Takt Drücken, ein Takt Loslassen, ein Takt Ruhe (Schließen am Ende des Takts).
    void click_at(int x, int y);
    void key(platform::Key k);

    ui::Screen* top() const;
    int top_kind() const { return top() ? top()->kind() : -1; }

    static ui::Widget* find(const ui::Widget& w, int id);
    ui::Widget* widget(int id) const {
        ui::Screen* t = top();
        return t ? find(t->ui().widgets(), id) : nullptr;
    }
    // Klick in die Mitte des Widgets mit der Kennung im obersten Bildschirm.
    bool click(int id);
    bool enabled(int id) const {
        ui::Widget* w = widget(id);
        return w && w->enabled;
    }
    // Alle Zeichen-Einhänger auf einen frischen Canvas; die Texte der Attrappe gelten dann für dieses Bild.
    ui::RecordingCanvas draw();

    FakeHost host;
    bool data;
    std::vector<Ended> ended;
    TaskKernel kernel;
    input::InputSampler sampler;
    TaskId probe;
    TaskId front;
    int mx = 0, my = 0;
};

// Spielordner: RESTTA_DATA oder ein Temp-Ordner mit der erfundenen Interface.b2d.
std::string game_root(const char* name, bool* with_data);
// The invented files alone, for tests that need their content even when game data is present.
std::string fake_root(const char* name);
// Main menu, Continue, overview, briefing: the campaign screen (nullptr if a step fails).
restta::ui::frontend::CampaignScreen* continue_to_briefing(Rig& r);

// Nach dem Ende: Task weg, beide Einhänger abgemeldet, genau ein ChildEnded an den Elter.
void check_ended(const Rig& r, int64_t result);

// Eingabefeld füllen: mit Lage anklicken und tippen (Taste je Takt), der Text muss dann genau typed sein; ohne Lage
// (Bild fehlt in der Datei) direkt setzen.
void fill(Rig& r, ui::EditBox* box, std::initializer_list<platform::Key> keys, std::string_view typed);

// Geschriebene Bytes lesen und neu schreiben: dieselben Bytes (fn_4af440 gegen fn_4afa00).
std::optional<game_data::PlatoonFile> check_written(const std::vector<uint8_t>& bytes);

const ui::DrawCall* quad_with(const ui::RecordingCanvas& c, ui::TextureId tex, const ui::RectF& dst);

// Kampagnenzug mit vier Soldaten auf 36 bis 39 und einem auf 0 (ohne RESTTA_DATA).
game_data::PlatoonFile campaign_platoon(std::string_view level);

bool put_platoon(const std::string& root, int slot, const game_data::PlatoonFile& p);

// Ziehen mit der linken Taste von der Mitte des Widgets from zur Mitte des Widgets to (Platoon Setup, 0x824..0x826).
bool drag(Rig& r, int from, int to);

// Ergebnis eines Sieges: alle Soldaten des Strike Teams leben, je zwei Tötungen; dead_slot fällt (-1 keiner).
mission::MissionResult won_result(const game_data::PlatoonFile& p, std::string_view level, int dead_slot);

std::string debug_text(debug::Registry& reg, const char* name);

// Text eines Debug-Befehls enthält needle (ohne Groß-/Kleinschreibung).
bool debug_has(debug::Registry& reg, const char* name, std::string_view needle);

}  // namespace frontend_flow

#include "game/units/platoon_presets.h"

#include <algorithm>
#include <utility>

namespace restta::game::units {

namespace {

constexpr size_t kTextMax = 63;  // Puffer zu 0x40 Byte (strncpy64_4aef50, strncpy_crt(..., 0x40))

void note(Diagnostics* diag, std::string_view code, std::string text) {
    if (diag) diag->push_back(Diagnostic{0, std::string(code), std::move(text)});
}

std::string hex(uint32_t v) {
    static constexpr char kDigits[] = "0123456789abcdef";
    std::string s;
    do {
        s.insert(s.begin(), kDigits[v & 0xf]);
        v >>= 4;
    } while (v);
    return "0x" + s;
}

std::string cap(std::string text, Diagnostics* diag) {
    if (text.size() <= kTextMax) return text;
    note(diag, kPresetDiagNameCut, "Text länger als 63 Zeichen, gekürzt: " + text.substr(0, kTextMax));
    text.resize(kTextMax);
    return text;
}

// Text eines Tabelleneintrags über die Namensquelle, sonst fallback mit Diagnose.
std::string resolve(const PresetContext& ctx, const PresetText& t, std::string_view fallback, Diagnostics* diag) {
    if (ctx.names) {
        std::optional<std::string> s = ctx.names(t);
        if (s && !s->empty()) return cap(std::move(*s), diag);
    }
    note(diag, kPresetDiagNoText,
         "kein Text für " + hex(t.source) + " (Locale-Zeile " + std::to_string(t.locale_line) + "), Vorgabe " +
             std::string(fallback));
    return std::string(fallback);
}

// Leerer Zug wie platoon_new_4aedc0, Kopfzeile l2 aus now.
game_data::PlatoonFile empty_platoon(const std::tm& now) {
    game_data::PlatoonFile p;
    p.created = game_data::ctime_text(now);
    p.save_name = std::string(kNewPlatoonSaveName);
    p.lieutenant = std::string(kNewPlatoonLieutenant);
    p.platoon_name = std::string(kNewPlatoonName);
    p.current_level = std::string(kNewPlatoonLevel);
    return p;
}

// Plätze wie fn_4afa00 nach out.units; FaceIsFemale aus der Gesichtertabelle.
void store_soldiers(PlatoonSoldiers& soldiers, game_data::PlatoonFile& out, const PresetContext& ctx,
                    Diagnostics* diag) {
    soldiers_to_platoon(soldiers, out, {ctx.types, [](int face) { return face_is_female(face); }, diag});
}

}  // namespace

PresetNameSource locale_name_source(const game_data::LocaleTable& locale) {
    return [&locale](const PresetText& t) -> std::optional<std::string> {
        if (t.locale_line < 0) return std::nullopt;
        const std::string_view s = locale.line(t.locale_line);
        if (s.empty()) return std::nullopt;
        return std::string(s);
    };
}

NameFile NameFile::parse(std::string_view text) {
    NameFile n;
    n.ini_ = data::Ini::parse(text);
    return n;
}

NameFile NameFile::load(const files::FileSystem& fs) {
    const auto text = fs.read_text(kNameFile);
    return text ? parse(*text) : NameFile();
}

bool NameFile::empty() const {
    return ini_.sections().empty();
}

std::optional<std::string> NameFile::entry(std::string_view section, std::string_view key) const {
    const auto v = ini_.get(section, key);
    if (!v || v->empty()) return std::nullopt;
    return std::string(*v);
}

std::optional<std::string> NameFile::preset(uint32_t address) const {
    return entry(kNameSectionPreset, hex(address));
}

std::optional<std::string> NameFile::recruit(bool female, int first, int last) const {
    const auto a = entry(female ? kNameSectionFirstFemale : kNameSectionFirstMale, "line" + std::to_string(first));
    const auto b = entry(female ? kNameSectionLastFemale : kNameSectionLastMale, "line" + std::to_string(last));
    if (!a || !b) return std::nullopt;
    return *a + " " + *b;  // 0x56dcb4
}

PresetNameSource installation_name_source(const NameFile& names, const game_data::LocaleTable& locale) {
    return [&names, fallback = locale_name_source(locale)](const PresetText& t) -> std::optional<std::string> {
        if (auto s = names.preset(t.source)) return s;
        return fallback(t);
    };
}

LoadoutCatalog loadout_catalog(std::span<const TypeEntry> types) {
    LoadoutCatalog c;
    const size_t n = std::min(types.size(), static_cast<size_t>(kTypeCount));
    for (size_t i = 0; i < n; ++i) {
        const TypeEntry& e = types[i];
        LoadoutType& t = c.types[i];
        t.hardpoints = e.mount_bits;
        t.default_weapons = {e.default_weapon, e.default_weapon2};
        t.default_tech = {e.default_tech, e.default_tech2};
    }
    return c;
}

PlatoonSoldiers preset_soldiers(const PresetUnits& units, const PresetRun& run, const PresetLeader& leader) {
    const PresetContext& ctx = run.ctx;
    MsvcRand& rng = run.rng;
    Diagnostics* const diag = run.diag;
    const PlatoonTemplate* const template_block = leader.block;
    const SoldierTables tables{ctx.attr, ctx.catalog, ctx.promote, ctx.career};
    const LoadoutContext lctx{ctx.attr, ctx.catalog, {}};
    const PlatoonUpgrades upgrades{};  // platoon_new_4aedc0: UP 0, keine Aufrüstung freigeschaltet
    PlatoonSoldiers out;
    for (int i = 0; i < kPresetSlots; ++i) {
        const PresetUnit& e = units[static_cast<size_t>(i)];
        if (!e.used()) continue;
        const bool from_block = template_block && i == leader.slot;
        Soldier s = new_soldier(tables, rng);  // unit_new_4aef70, erstes rand()
        s.slot = i;
        s.name = from_block ? cap(template_block->lieutenant, diag) : resolve(ctx, e.name, kDefaultSoldierName, diag);
        s.face = from_block ? template_block->profile : e.face;
        s.rank = e.rank;
        // unit_slot_assign_4aeec0(Zug, Einheit, 0x7b oder 0x7a): Vorgaben der Ausrüstung noch auf Stufe 1.
        const Sex sex = sex_of_face(s.face);
        assign_type(s, {sex == Sex::Female ? kDefaultSoldierTypeFem : kDefaultSoldierType, sex, &upgrades}, lctx);
        copy_scaled_stats(s, ctx.attr, stat_scale(rng));  // block_5c_copy_scaled_4b04e0(u, 1), zweites rand()
        reset_level(s, ctx.promote, ctx.career);          // table_level_reset_4ae7b0
        out[static_cast<size_t>(i)] = std::move(s);
    }
    return out;
}

int preset_leader_slot(const PlatoonSoldiers& soldiers) {
    int best = -1;
    for (int i = 0; i < static_cast<int>(soldiers.size()); ++i) {
        const auto& s = soldiers[static_cast<size_t>(i)];
        if (!s) continue;
        // ORIGINAL: der erste belegte Platz ohne Prüfung auf Rang 6 (0x4affd0: "!best ||").
        const auto& leader = best < 0 ? s : soldiers[static_cast<size_t>(best)];
        if (best < 0 || (leader && s->rank > leader->rank && s->rank <= 6)) best = i;
    }
    return best;
}

Result<game_data::PlatoonFile> new_platoon_from_preset(int preset, const PresetRun& run, const std::tm& now) {
    const PresetContext& ctx = run.ctx;
    Diagnostics* const diag = run.diag;
    if (preset < 0 || preset >= kPresetCount)
        return Error{"Vorlage " + std::to_string(preset) + " unbekannt (0x4af160 kennt 0 bis 3)"};
    const PlatoonPreset& v = platoon_presets()[static_cast<size_t>(preset)];
    game_data::PlatoonFile p = empty_platoon(now);
    p.current_level = std::string(v.level);  // strncpy(+0xd8, Levelname, 0x40)
    PlatoonSoldiers soldiers = preset_soldiers(v.units, run);

    const int lead = preset_leader_slot(soldiers);
    if (lead >= 0) {
        const Soldier& l = *soldiers[static_cast<size_t>(lead)];
        p.lieutenant = l.name;  // strncpy(+0x50, Führer, 0x40)
        p.profile = l.face;     // +0xd4 = Führer +0x84
    } else {
        note(diag, kPresetDiagNoLeader, "Vorlage " + std::to_string(preset) + " ohne Soldaten, LtName bleibt Vorgabe");
    }
    p.platoon_name = resolve(ctx, kPresetPlatoonName, kNewPlatoonName, diag);  // +0x90 "OCS Team"
    p.insignia = kPresetInsignia;                                              // +0xd0 = 9

    if (v.extra_weapons) {
        const LoadoutContext lctx{ctx.attr, ctx.catalog, {}};
        for (const PresetWeapon& w : preset_extra_weapons()) {
            auto& s = soldiers[static_cast<size_t>(w.slot)];
            if (!s) continue;                                // ABWEICHUNG siehe platoon_presets.h
            equip_item(*s, {w.item, kWeapon0}, lctx, diag);  // row_slot_set_4b1180(Platz, Zeile, 0)
        }
    }
    store_soldiers(soldiers, p, ctx, diag);
    return p;
}

game_data::PlatoonFile new_platoon_from_template(const PlatoonTemplate& block, const PresetRun& run,
                                                 const std::tm& now) {
    const PresetContext& ctx = run.ctx;
    Diagnostics* const diag = run.diag;
    game_data::PlatoonFile p = empty_platoon(now);
    // memcpy(+0x50, block, 0x88); Level bleibt "c1m2" (strncpy aus 0x56d458).
    p.lieutenant = cap(block.lieutenant, diag);
    p.platoon_name = cap(block.platoon_name, diag);
    p.insignia = block.insignia;
    p.profile = block.profile;
    PlatoonSoldiers soldiers = preset_soldiers(template_units(), run, {&block, kTemplateLeaderSlot});
    store_soldiers(soldiers, p, ctx, diag);
    return p;
}

}  // namespace restta::game::units

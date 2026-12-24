// Modellbibliothek: PDO-Modelle (Einheiten, Bugs, Fahrzeuge, Gegenstände) nach Namen laden, einmal je Name halten,
// Materialtexturen anmelden, Schlüsselpools und Materialliste einmal laden, alle Modelle eines Einsatzes freigeben.
// Ohne OpenGL: Texturen meldet eine übergebene Textursuche an (in der Engine gfx::TextureRegistry::get_id).
//
// Belege (Nvidia-Stand, Nachbau src/re/game/text_53.cpp und text_54.cpp; docs/engine/grafik-assets.md 2.7 bis 2.9,
// 3.4, 3.6):
// - spw_object_file_load_5344a0 (0x5344a0, SPW_PACKDOBJ_LoadObjectFile): _splitpath zerlegt den Pfad, der Dateiname
//   ohne Ordner und Endung wird in der Artentabelle gesucht (spw_find_type_by_name_5456e0 0x5456e0: _strnicmp
//   0x55ba20 über höchstens 0x14 Zeichen gegen den Namen der Art, also den Namen im PDO-Kopf +0x04). Gefunden: nichts
//   laden. Sonst _makepath(Laufwerk, Ordner, Name, "pdo" 0x5aca0c) öffnen; fehlt die Datei: Meldung
//   "SPW_PACKDOBJ_LoadObjectFile(): Fail to open file %s" (0x5ac9d4). Mit g_5bca60 (Modelle in geringer Auflösung,
//   gfx::detail_flags) ruft der Lader SPPD_SetLowResTextureState(1) davor und den alten Wert danach.
// - spw_type_build_5340e0 (0x5340e0): Maßstab auf Eckpunkte, Radius und Kopf +0x38 (assets::apply_scale), je Dreieck
//   SPPD_TextureGetID mit "materials + Index * 0x104" (in Datei-Reihenfolge Abschnitt, Knoten, Dreieck).
// - Maßstab: Argument des Aufrufers, durchgereicht von file_load_dispatch_wrapper_545d20 (0x545d20; alle Aufrufer
//   geben die Anzeige als Wahl ungleich 0 mit, darum geht jeder Aufruf direkt nach 0x5344a0). Belegte Werte: 1.0 für
//   die meisten Modelle (z.B. fn_4594d0, fn_4628f0, fn_491080), 0.5 für Export/Pows/DrumExplode.pow (fn_491300),
//   0.65 für Export/Pows/volcrock.pow (C2M6, fn_4ba1f0), der Wert +0xa4 des Einheitenobjekts für Waffen- und
//   Verwundetenmodelle (unit_weapon_model_load_42d7d0, wounded_pow_load_42bef0).
// - Schlüsselpools und Materialliste lädt WinMain einmal beim Start (0x534020, 0x534060, 0x5340a0); hier beim ersten
//   load() oder über load_shared().
// - Freigabe: spw_type_release_546f10 (eine Art), spw_types_release_all_546fc0 (alle außer den Plätzen 697 und 698,
//   Bedeutung offen; Plätze werden von 699 abwärts vergeben, es sind also vermutet das zweite und dritte Modell des
//   Spiels). Hier gibt release_all() alle frei.
//
// Besitz (architektur.md 6): Der Einsatz-Task hält die Einträge eines Einsatzes und gibt sie am Ende mit release_all()
// frei. Zeiger aus get() gelten bis release() bzw. release_all() des Eintrags.
//
// Umsetzung: Paket w5-modellbib.
#pragma once

#include "assets/anim_keys.h"
#include "assets/materials.h"
#include "assets/pdo.h"
#include "core/result.h"
#include "gfx/texture_id.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::files {
class FileSystem;
}

namespace restta::gfx {

using ModelId = int32_t;
inline constexpr ModelId kNoModel = -1;

// Längster verglichener Name (0x14 Zeichen in spw_find_type_by_name_5456e0).
inline constexpr size_t kModelNameCompareChars = 0x14;

// Textursuche für einen Materialpfad aus materials.dat (Engine: TextureRegistry::get_id). kNoTexture = keine Textur.
using MaterialTextureLookup = std::function<TextureId(std::string_view path)>;
// Schalter "alle Texturen in geringer Auflösung" (Engine: TextureRegistry::set_low_res_all), gibt den alten Wert.
using LowResSwitch = std::function<bool(bool on)>;

struct LoadedModel {
    std::string name;        // Suchname: Dateiname ohne Ordner und Endung (data::model_name_for)
    std::string file;        // gelesener Spielpfad (data::pdo_path_for)
    float scale = 1.0f;      // Maßstab des ersten Ladens
    assets::PdoModel model;  // nach assets::apply_scale; Materialindizes wie in der Datei
    // Index = Materialindex aus materials.dat. Belegt nur für benutzte Materialien (Rückgabe der Textursuche), sonst
    // kNoTexture. Gegenstück zum Überschreiben von Dreieck +0x00 mit der Textur-ID in 0x5340e0.
    std::vector<TextureId> material_textures;

    TextureId texture(uint32_t material) const {
        return material < material_textures.size() ? material_textures[material] : kNoTexture;
    }
};

class ModelLibrary {
public:
    // fs lebt länger als die Bibliothek. low_res darf leer sein: dann bekommt die Suche bei eingeschalteter geringer
    // Auflösung den Namen mit "_l" (gfx::low_res_name), wie ihn der Treiber mit gesetztem Schalter bildet.
    ModelLibrary(const files::FileSystem& fs, MaterialTextureLookup lookup, LowResSwitch low_res = {});
    ~ModelLibrary();
    ModelLibrary(const ModelLibrary&) = delete;
    ModelLibrary& operator=(const ModelLibrary&) = delete;
    ModelLibrary(ModelLibrary&&) = delete;
    ModelLibrary& operator=(ModelLibrary&&) = delete;

    // Schlüsselpools (assets::kPosKeysPath, kRotKeysPath) und Materialliste (assets::kMaterialsPath) einmal laden.
    // Weitere Aufrufe tun nichts. Fehler, wenn eine der drei Dateien fehlt oder kaputt ist.
    Status load_shared(Diagnostics* diag = nullptr);
    // Gemeinsame Daten direkt setzen (Tests, Werkzeuge); ersetzt geladene.
    void set_shared(assets::KeyPools pools, assets::MaterialNames materials);
    bool has_shared() const { return shared_; }
    const assets::KeyPools& key_pools() const { return pools_; }
    const assets::MaterialNames& materials() const { return materials_; }

    // Wie 0x5344a0: Name aus path, schon geladen: dieselbe Kennung (scale wird dann nicht angewandt). Sonst
    // "<Ordner><Name>.pdo" lesen, assets::parse_pdo, assets::apply_scale(scale), assets::check_references gegen
    // Pools und Materialliste, Materialtexturen über die Textursuche anmelden. Lädt beim ersten Aufruf die
    // gemeinsamen Daten. Fehler: Datei fehlt oder ist kaputt, Verweis außerhalb, gemeinsame Daten fehlen.
    Result<ModelId> load(std::string_view path, float scale = 1.0f, Diagnostics* diag = nullptr);
    // Kennung zu Name oder Pfad (Ordner und Endung zählen nicht, ohne Groß-/Kleinschreibung), kNoModel ohne Treffer.
    ModelId find(std::string_view name_or_path) const;
    const LoadedModel* get(ModelId id) const;  // nullptr bei ungültiger oder freigegebener Kennung

    // g_5bca60 (gfx::DetailFlags::models_low_res): Materialtexturen später geladener Modelle in geringer Auflösung.
    // Gibt den alten Wert zurück.
    bool set_models_low_res(bool on);
    bool models_low_res() const { return low_res_models_; }

    // Wie spw_type_release_546f10: Eintrag frei, Kennung ungültig. false, wenn es ihn nicht (mehr) gibt.
    bool release(ModelId id);
    // Alle Modelle frei (Ende eines Einsatzes); gemeinsame Daten bleiben. Gibt die Zahl der freigegebenen zurück.
    size_t release_all();
    size_t size() const;  // geladene Modelle

private:
    TextureId lookup_texture(const std::string& path) const;
    // Materialtexturen in der Reihenfolge von 0x5340e0 (Abschnitt, Knoten, Dreieck) anmelden.
    void register_textures(LoadedModel& lm, Diagnostics* diag) const;

    const files::FileSystem& fs_;
    MaterialTextureLookup lookup_;
    LowResSwitch low_res_;
    bool low_res_models_ = false;
    bool shared_ = false;
    assets::KeyPools pools_;
    assets::MaterialNames materials_;
    // Index = Kennung; freigegebene Plätze bleiben leer, Kennungen werden nicht wieder vergeben.
    std::vector<std::unique_ptr<LoadedModel>> models_;
};

// Namensvergleich wie spw_find_type_by_name_5456e0: _strnicmp über höchstens kModelNameCompareChars Zeichen (ASCII,
// A bis Z wie 0x55ba20 ohne Gebietsschema).
bool model_name_equal(std::string_view a, std::string_view b);

}  // namespace restta::gfx

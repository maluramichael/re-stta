// Texturregister: Name zu Textur-Kennung mit den Namensregeln des Treibers (Low-Res "_l", Vergleichs- und
// Ersatzzeichenkette, Entdoppeln ohne Groß-/Kleinschreibung), Alpha-Flag aus dem Dateikopf, Zustände, verzögertes
// Laden, Schalter mit altem Wert, Entladen und Verwerfen. Ohne OpenGL: die GPU-Seite steckt hinter TextureBackend
// (OpenGL-Umsetzung render/gl_texture_backend.h, in Tests eine Attrappe).
//
// Belege (D3D.dll, Basis 0x10000000, Nachbau src/d3d/game/d3d_0e.cpp, d3d_00.cpp, d3d_10.cpp; Spezifikationen
// docs/engine/grafik-assets.md 2.3, 3.1 bis 3.4, 3.7 und docs/engine/renderer.md 3.9):
//   SPPD_TextureGetID           texture_get_id_10011450    Low-Res, Ersetzen, Suchen/Anlegen, Vorladen
//   Suchen/Anlegen              tex_paths_find_10011b70    _fullpath, klein, '/' zu '\', Ordner und Datei getrennt
//   Anmelden                    texture_slot_register_10011060  Zustand 3, Kopf "P7" setzt Flag 0x10 (Alpha)
//   Laden / Entladen            texture_slot_load_10010f40, texture_slot_unload_10010e80 (Zustände 3, 2, 1, 0)
//   Tabelle anlegen             texture_table_create_10011240   Zähler +0x8014 = 1: Kennungen ab 1
//   SPPD_EnableTexturePreLoad   texture_set_preload_100116c0    Schalter 0x100284a8, Vorgabe 1, gibt alten Wert
//   SPPD_Set...Extension        0x10011660 (Vergleich, 0x100bb868), 0x10011690 (Ersatz, 0x100bb96c)
//   SPPD_ForceTextureL2         force_texture_l2_10003080
//   SPPD_PurgeTextures          purge_textures_100032d0    Tabelle verwerfen, neue leere Tabelle
//   SPPD_Create                 display_create_10003110    "alle" = 0, "Effekte" = 1
//   Detailstufe (Exe)           fn_4edb00 (Nachricht 1, Optionsfeld +0x10)
//
// Umsetzung: Paket w3-tex.
#pragma once

#include "assets/image.h"
#include "gfx/texture_id.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace restta::files {
class FileSystem;
}

namespace restta::gfx {

// Griff des Backends auf ein GPU-Objekt; 0 = keins.
using BackendHandle = uintptr_t;

// Streaming-Textur für den Filmspieler (renderer.md 3.12, genutzt erst in Meilenstein 7, architektur.md 13.3).
// Das Backend darf die Fläche größer anlegen (z.B. auf Zweierpotenzen); nutzbar ist dann nur u 0..u_max, v 0..v_max.
struct StreamingTexture {
    BackendHandle handle = 0;  // 0: Anlegen fehlgeschlagen
    int width = 0;             // Bildgröße wie angefordert
    int height = 0;
    float u_max = 1.0f;  // rechter bzw. unterer Rand des Bildes in Texturkoordinaten
    float v_max = 1.0f;
};

// GPU-Seite der Texturen. Umsetzung: render::GlTextureBackend (OpenGL 2.1), in Tests eine Attrappe.
class TextureBackend {
public:
    virtual ~TextureBackend() = default;

    // Bild hochladen. base: Stufe 0, Rgb8 oder Rgba8 (P6 bekommt Alpha 255), Zeilen oben zuerst (v = 0 ist die erste
    // Dateizeile, grafik-assets.md 2.2). mips: Stufen 1..n aus assets::build_mips, jede halb so groß wie die vorige;
    // leer = ohne Mipmaps. Gibt 0 bei Fehler.
    virtual BackendHandle create(const assets::Image& base, std::span<const assets::Image> mips) = 0;
    // GPU-Objekt freigeben (Bild oder Streaming-Textur). 0 wird ignoriert.
    virtual void destroy(BackendHandle handle) = 0;

    // Streaming-Textur width x height, RGBA8, ohne Mipmaps, Inhalt zunächst undefiniert.
    virtual StreamingTexture create_streaming(int width, int height) = 0;
    // Neuer Inhalt: rgba mit genau width * height * 4 Byte, Zeilen oben zuerst, ohne Zeilenabstand. false bei
    // falscher Größe oder einem Griff, der keine Streaming-Textur ist.
    virtual bool update_rgba(BackendHandle handle, std::span<const uint8_t> rgba) = 0;

protected:
    TextureBackend() = default;
    TextureBackend(const TextureBackend&) = default;
    TextureBackend& operator=(const TextureBackend&) = default;
    TextureBackend(TextureBackend&&) = default;
    TextureBackend& operator=(TextureBackend&&) = default;
};

// Zustand eines Eintrags. Das Original zählt 3 (angemeldet), 2 (Pixel im Speicher), 1 (Oberfläche angelegt),
// 0 (bereit); 2 und 1 sind Zwischenschritte seines Caches und seiner DirectDraw-Oberflächen und entfallen hier.
enum class TextureState : uint8_t {
    Registered,  // Zustand 3: angemeldet, nicht geladen
    Ready,       // Zustand 0: im Backend
    Failed,      // eigener Zustand: Laden schlug fehl (Datei fehlt oder kaputt), kein neuer Versuch bis unload/purge
};

struct TextureSettings {
    bool low_res_all = false;  // SPPD_SetLowResTextureState (owner+0x1b8), Vorgabe aus display_create_10003110
    bool low_res_effects =
        true;             // SPPD_SetLowResEffectTextureState (owner+0x1bc), Vorgabe 1 aus display_create_10003110
    bool preload = true;  // SPPD_EnableTexturePreLoad, Vorgabe 1 (0x100284a8)
    bool mipmaps = true;  // Treibereinstellung AutoMipMap (owner+0x1a4); Vorgabe des Originals offen, Annahme an
    // ABWEICHUNG: Fehlt die "_l"-Datei (z.B. sprites/effects/terrain_c3m4_l.ppm), wird die volle Datei gelesen.
    // Was das Original dann zeichnet, ist offen (grafik-assets.md 7, Frage 3).
    bool fallback_to_full = true;
};

struct TextureInfo {
    std::string name;    // Name nach den Regeln (mit "_l" und Ersatz), Schreibweise des ersten Aufrufs
    std::string source;  // gelesene Datei: name, oder bei Fallback der Name ohne "_l"; leer, wenn keine Datei da ist
    TextureState state = TextureState::Registered;
    bool alpha = false;  // Kopf "P7" (Flag 0x10)
    bool file_found = false;
    int width = 0;  // aus dem Kopf, 0 ohne Datei
    int height = 0;
    int mip_levels = 0;  // hochgeladene Stufen über 0 (nur im Zustand Ready aussagekräftig)
    BackendHandle handle = 0;
    // Seit der Vorbereitung von Welle 7: Eintrag einer Streaming-Textur (create_streaming), ohne Datei. u_max/v_max wie
    // StreamingTexture; nach unload nicht wieder ladbar (Zustand Failed).
    bool streaming = false;
    float u_max = 1.0f;
    float v_max = 1.0f;
};

class TextureRegistry {
public:
    // fs muss länger leben als das Register. backend darf nullptr sein: dann werden nur Namen, Kennungen und
    // Alpha-Flags geführt und nichts geladen.
    TextureRegistry(const files::FileSystem& fs, TextureBackend* backend, TextureSettings settings = {});
    // Ruft das Backend nicht (es kann schon ohne GL-Kontext sein): vorher unload_all() oder purge().
    ~TextureRegistry() = default;
    TextureRegistry(const TextureRegistry&) = delete;
    TextureRegistry& operator=(const TextureRegistry&) = delete;
    TextureRegistry(TextureRegistry&&) = delete;
    TextureRegistry& operator=(TextureRegistry&&) = delete;

    // Gegenstück zu SPPD_TextureGetID mit create = 1 (alle Aufrufer der Exe, grafik-assets.md 3.1): Namensregeln,
    // Eintrag suchen oder mit der nächsten Kennung anlegen (Alpha-Flag aus dem Kopf, Datei nicht laden), bei
    // eingeschaltetem Vorladen sofort laden. Eine fehlende Datei bekommt trotzdem eine Kennung (wie das Original).
    // kNoTexture nur bei leerem Namen.
    TextureId get_id(std::string_view name);
    // Wie get_id mit create = 0: nur suchen (mit denselben Regeln), nichts anlegen, nichts laden.
    TextureId find(std::string_view name) const;
    // Name nach Low-Res- und Ersatzregel, wie get_id ihn sucht (Schritte 2 und 3 aus grafik-assets.md 3.1).
    std::string resolve_name(std::string_view name) const;

    bool valid(TextureId id) const { return id != kNoTexture && id <= entries_.size(); }
    size_t size() const { return entries_.size(); }        // vergebene Kennungen; die nächste ist size() + 1
    const TextureInfo* info(TextureId id) const;           // nullptr bei ungültiger Kennung
    bool is_alpha(TextureId id) const;                     // Flag 0x10 (Kopf P7), ohne die Datei zu laden
    TextureState state(TextureId id) const;                // ungültige Kennung: Failed
    const std::string& resolved_path(TextureId id) const;  // info()->name, leer bei ungültiger Kennung

    // Für den Renderer beim ersten Zeichnen (texture_slot_load_10010f40 aus bucket_draw_fans_10009c80): lädt, wenn
    // nötig, und liefert true im Zustand Ready.
    bool ensure_loaded(TextureId id);
    // Gegenstück zu SPPD_ForceTextureL2 (force_texture_l2_10003080): nur für nicht geladene Einträge (sonst false
    // wie dort -1); lädt sofort, unabhängig vom Vorladen, auch nach einem Fehlschlag erneut.
    bool force_load(TextureId id);
    BackendHandle backend_handle(TextureId id) const;  // 0 = nicht geladen oder fehlgeschlagen
    bool has_mipmaps(TextureId id) const;              // geladen mit Mip-Stufen (für GlBackend::bind_texture)

    // Schalter; geben den alten Wert zurück wie die SPPD-Exporte. Wirken auf spätere get_id-Aufrufe.
    bool set_low_res_all(bool on);
    bool set_low_res_effects(bool on);
    bool set_preload(bool on);
    bool set_mipmaps(bool on);           // wirkt beim nächsten Laden
    bool set_fallback_to_full(bool on);  // wirkt beim nächsten Anlegen
    // SPPD_SetTextureComparisonExtension / SPPD_SetTextureReplaceExtension (0x10011660, 0x10011690). Ersetzt wird
    // nur, wenn die Ersatzzeichenkette nicht leer ist (texture_get_id_10011450).
    void set_comparison_extension(std::string_view text) { compare_ = text; }
    void set_replace_extension(std::string_view text) { replace_ = text; }
    const TextureSettings& settings() const { return settings_; }

    // GPU-Objekt eines Eintrags freigeben, Kennung bleibt (texture_slot_unload_10010e80 bis Zustand 3).
    void unload(TextureId id);
    // Alle GPU-Objekte frei, alle Kennungen bleiben, fehlgeschlagene werden wieder Registered (neuer Versuch).
    void unload_all();
    // Gegenstück zu SPPD_PurgeTextures (purge_textures_100032d0): alle GPU-Objekte frei, Tabelle verworfen, alle
    // Kennungen ungültig; die nächste Kennung ist wieder 1 (texture_table_create_10011240).
    void purge();
    // Statt SPPD_PreCacheTextures (precache_textures_10008e80, baut im Original nur den .txf-Cache): lädt alle schon
    // angemeldeten Einträge, deren Name im Ordner dir oder darunter liegt. Legt keine Kennungen an, damit die
    // Reihenfolge der Kennungen wie im Original bleibt. Gibt die Zahl der danach geladenen Einträge zurück.
    int preload_registered(std::string_view dir);

    // Streaming-Textur als Eintrag (Filmspieler, seit der Vorbereitung von Welle 7): neue Kennung ohne Datei, sofort
    // im Zustand Ready über TextureBackend::create_streaming, damit Canvas und Renderer sie wie jede Textur zeichnen.
    // name dient nur dem Log und find (Schlüssel wie get_id, ohne Namensregeln). kNoTexture ohne Backend, bei leerem
    // oder schon vergebenem Namen oder wenn das Backend ablehnt. Freigeben über unload (danach Failed) oder purge.
    TextureId create_streaming(std::string_view name, int width, int height);
    // Neuer Inhalt (width * height * 4 Byte RGBA, Zeilen oben zuerst). false bei ungültiger Kennung, einem Eintrag
    // ohne Streaming, nach unload oder bei falscher Größe.
    bool update_streaming(TextureId id, std::span<const uint8_t> rgba);

private:
    struct Names {
        std::string name;       // mit Low-Res und Ersatz
        std::string full_name;  // nur Ersatz (für den Fallback), gleich name ohne Low-Res
    };
    Names apply_rules(std::string_view name) const;
    TextureId lookup(const std::string& name) const;
    bool load(TextureInfo& e);

    const files::FileSystem& fs_;
    TextureBackend* backend_;
    TextureSettings settings_;
    std::string compare_;
    std::string replace_;
    std::vector<TextureInfo> entries_;                 // Index = Kennung - 1
    std::unordered_map<std::string, TextureId> keys_;  // Schlüssel: normalisiert, klein
};

// Name mit "_l" vor der Endung (texture_get_id_10011450: _splitpath, Name + "_l" (0x100286c0), _makepath). Endung
// ist der Teil ab dem letzten '.' im letzten Pfadteil; ohne Endung kommt "_l" ans Ende.
std::string low_res_name(std::string_view name);
// Schlüssel zum Entdoppeln: files::normalize, dann klein (ASCII). "A/B.ppm" und "a\b.PPM" ergeben denselben.
std::string texture_key(std::string_view name);

// Detailstufe (Optionsfeld +0x10, Vorgabe 2 aus options_defaults 0x402f10) auf die Schalter wie fn_4edb00:
//   +0x10   SPPD_SetLowResEffectTextureState (+0x98)   g_5bca60 (Modelle mit _l, 0x5344a0)   g_5b86bc
//     0                     1                                    1                                1
//     1                     0                                    1                                1
//     2                     0                                    0                                0
// ORIGINAL: andere Werte setzen nichts (0x4edb00 springt direkt zu 0x4edbb6); dann applies = false.
struct DetailFlags {
    bool applies = false;          // false: Schalter unverändert lassen
    bool effects_low_res = false;  // TextureRegistry::set_low_res_effects
    bool models_low_res = false;   // g_5bca60, für die Modellbibliothek
    bool flag_5b86bc = false;      // g_5b86bc, Bedeutung offen (grafik-assets.md 7, Frage 7)
};
DetailFlags detail_flags(int option_detail);

}  // namespace restta::gfx

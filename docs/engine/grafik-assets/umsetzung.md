# Subsystem Grafik-Assets: Bilder, Texturen, B2D, Schriften, Materialien, Modelle (Spezifikation für den Neubau): Umsetzung (4)

Teil von [docs/engine/grafik-assets.md](../grafik-assets.md).

## 4. Vorschlag für die saubere Umsetzung

### 4.1 Module

```
engine/assets/            reine Logik, ohne OpenGL, ohne Plattformcode, alles testbar
  image.h/.cpp            PPM P6/P7 dekodieren, Mip-Kette auf der CPU
  profile_ini.h/.cpp      INI-Leser mit der Semantik von GetPrivateProfileString (B2D)
  b2d.h/.cpp              B2D-Dokument (T, F/D, B, PB)
  font.h/.cpp             Schrifttabelle aus einem B2D-Rahmen
  pow.h/.cpp              POW-Container (Blöcke, Einträge), MATS-Satz
  materials.h/.cpp        materials.dat
  anim_keys.h/.cpp        tset.dat, qtset.dat, gepackte Schlüssel
  pdo.h/.cpp              PDO-Modell (Indizes statt Zeiger)
engine/gfx/
  texture_registry.h/.cpp Name -> TextureId, Namensregeln, Zustände, Alpha-Flag; GPU über TextureBackend
  model_library.h/.cpp    Name -> geladenes Modell (einmal je Name), Material -> TextureId, Maßstab
engine/render/            (Renderer-Agent) gl_texture_backend.cpp implementiert gfx::TextureBackend
engine/tools/b2d_compose  Werkzeug: Rahmen eines B2D als Bild ausgeben (Vergleich ohne Spiel)
```

`profile_ini` kann auch nach `engine/core/` wandern, wenn andere Subsysteme (Optionen, Spielstand `.plt`) dieselbe Semantik brauchen; das klärt die Integration.

Weiter in [Kernschnittstellen (4.2)](schnittstellen.md).

### 4.3 Datenfluss

```
Start:   FileSystem ─► load_materials ─► MaterialNames
                    └► load_key_pools ─► KeyPools ─────────────► Objekte/Animation (Abtasten)
Menü:    "Fonts/Fonts_eng.b2d" ─► ProfileIni ─► parse_b2d ─► B2dDocument ─► build_font ─► Font ─► Oberfläche
                                                          └► T-Pfade ─► TextureRegistry::get_id ─► TextureId
Zeichnen: Renderer ─► ensure_loaded(id) ─► decode_ppm ─► build_mips ─► TextureBackend::create (GL)
Einsatz: ModelLibrary::load("export/pows/x.pow") ─► .pdo ─► parse_pdo ─► apply_scale ─► Material ─► get_id
         Terrain ─► PowFile ─► MATS ─► get_id
```

### 4.4 Hinweise für OpenGL 2.1 und XP

- Texturen als `GL_RGBA8` hochladen, `P6` vorher auf RGBA erweitern (`to_rgba`), `glPixelStorei(GL_UNPACK_ALIGNMENT, 1)` für Breiten 4 und 8.
- Mipmaps auf der CPU (`build_mips`) und `GL_TEXTURE_MAX_LEVEL` auf die Stufenzahl setzen (GL 1.2), sonst ist die Textur unvollständig, wenn weniger Stufen als bis 1 x 1 da sind. Alternative `GL_GENERATE_MIPMAP` (GL 1.4) erzeugt alle Stufen bis 1 x 1, das weicht in der Ferne leicht ab.
- Größte Textur ist 256 x 256, alle Zweierpotenzen: keine Erweiterung nötig, auch nicht für die GeForce 7800 unter XP.
- Speicher: alle 5558 Bilder voll entpackt sind 88,96 Mio. Pixel, als RGBA rund 340 MiB, mit Mipmaps rund 450 MiB (aus der Größenverteilung in 2.1). Darum verzögert laden wie das Original und Karten-Texturen beim Kartenwechsel freigeben (`purge`).
- Keine Datei wird direkt mit `fopen` geöffnet, nur über `files::FileSystem` (Groß-/Kleinschreibung unter Linux und macOS).

### 4.5 Abhängigkeiten

- braucht: `core/files.h`, `core/binary.h` (`BinaryReader`), `core/text.h` (`LineReader`, `parse_int`, `parse_float`), `core/math.h` (`vec3`, `vec4`), `core/log.h`.
- wird gebraucht von: Renderer (Backend, Alpha-Flag), Oberfläche (B2D, Schriften), Objekte (Modelle, Schlüssel), Terrain (POW, Texturen), Effekte (Texturen), Optionen (Detailstufe).

# Subsystem Ton, Musik, Sprache und Videos (Spezifikation für den Neubau): Umsetzung, Tests, Pakete (4 bis 7)

Teil von [docs/engine/ton-video.md](../ton-video.md).

## 4. Umsetzung im Neubau

### 4.1 Module und Header

| Header | Inhalt | Plattformfrei | Tests ohne Spiel |
|---|---|---|---|
| `engine/audio/wav.h` | RIFF/WAVE lesen (nur bis `data`), PCM 8/16 Bit und MS ADPCM dekodieren | ja | ja |
| `engine/audio/adpcm.h` | MS-ADPCM-Blockdekoder (auch für AVI-Ton) | ja | ja |
| `engine/audio/sound_def.h` | Parser `sounddef.txt` | ja | ja |
| `engine/audio/sound_tables.h` | Effekt-, Musik-, Sprach-, Videotabelle (Herkunft: offene Frage 1) | ja | ja |
| `engine/audio/spatial.h` | Hörer, Dämpfung, Panorama, Doppler, Ausschluss: reine Mathematik | ja | ja |
| `engine/audio/mixer.h` | Software-Mischer: Stimmen, Resampling, Gruppen, Priorität, Schleife, Ströme; rendert int16 | ja | ja (deterministisch) |
| `engine/audio/music_stream.h` | Strom aus einer im Speicher liegenden ADPCM-Datei, blockweise dekodiert, Schleife | ja | ja |
| `engine/audio/sound_system.h` | Fassade mit den Regeln des Originals (Laden nach Maske, Höchstzahl, Ende-Meldung, Dialog, Absenken, Blende, Musikindex) | ja | großteils |
| `engine/video/avi.h` | AVI-Demuxer (`hdrl`, `strh`, `strf`, `movi`, `idx1`) | ja | ja |
| `engine/video/indeo5.h` | Dekoder Indeo Video 5 → YUV 4:1:0 | ja | mit `RESTTA_DATA` |
| `engine/video/movie.h` | Film abspielen: Demux, Bild dekodieren, YUV → RGBA, Ton an den Mischer, Taktung am Tonzeitgeber, Überspringen | ja | teilweise |
| `engine/platform/win32_audio.cpp` | Backend für `platform::AudioDevice` über WinMM `waveOut` (XP bis 11) | nein | nein |

Ausgabegerät: Die Plattformschicht hat `AudioDevice` mit int16-Rückruf schon vorgesehen (`engine/platform/platform.h`, Backend `win32_audio.cpp` geplant). Empfehlung für Windows: `waveOut` mit 4 Puffern, weil es auf XP und Windows 11 gleich funktioniert und keine COM-Abhängigkeit hat; DirectSound wäre die Alternative mit geringerer Latenz. Linux und macOS über das geplante SDL2-Backend.

### 4.2 Kernschnittstellen (Skizze, keine Implementierung)

```cpp
// engine/audio/wav.h
namespace restta::audio {
struct PcmBuffer {                 // dekodiert, unveränderlich nach dem Laden
    int rate = 0;
    int channels = 0;              // 1 oder 2
    std::vector<int16_t> samples;  // verschränkt, frames() = samples.size() / channels
    size_t frames() const;
};
struct WavInfo {
    uint16_t format = 0;           // 1 PCM, 2 MS ADPCM
    int channels = 0, rate = 0, bits = 0, block_align = 0, samples_per_block = 0;
    uint32_t fact_frames = 0;      // 0, wenn kein fact-Block
    size_t data_offset = 0, data_size = 0;
};
bool parse_wav(const uint8_t* data, size_t size, WavInfo& info, std::string* error);
bool decode_wav(const uint8_t* data, size_t size, PcmBuffer& out, std::string* error);
}

// engine/audio/adpcm.h
namespace restta::audio::adpcm {
// Ein Block MS ADPCM; schreibt höchstens max_frames Frames verschränkt nach out, liefert die Zahl der Frames.
int decode_block(const uint8_t* block, size_t block_size, int channels, int samples_per_block,
                 const int16_t (*coefs)[2], int num_coefs, int16_t* out, int max_frames);
}

// engine/audio/sound_def.h
namespace restta::audio {
struct EffectParams {
    int priority = 128;
    int volume = 255;          // 0..255
    float min_distance = 1.0f;
    float max_distance = 0.0f; // 0: kein Ausschluss, keine 3D-Pflege
    int max_instances = 10000;
    std::string name;          // Kommentar nach ';', z.B. "BUTTON_CLICK1"
};
// Liest [SoundEffectRunTimeBindingData] File0..FileN. Fehlende oder kaputte Zeilen: Vorgabewerte und Eintrag in warnings.
bool parse_sounddef(std::string_view text, int expected, std::vector<EffectParams>& out,
                    std::vector<std::string>& warnings);
}

// engine/audio/sound_tables.h
namespace restta::audio {
enum ModeFlags : uint32_t { kLoop = 0x2, kPositional = 0x1000, kFlat = 0x2000 };  // Werte wie im Original
struct EffectDef { const char* path; uint32_t mode; uint32_t load_mask; };
struct MusicDef  { const char* path; uint32_t mode; };
constexpr int kEffectCount = 812, kMusicCount = 30, kVoiceGroups = 10, kVoiceEntries = 68, kMovieCount = 3;
const EffectDef& effect_def(int id);
const MusicDef& music_def(int track);
const char* voice_path(int group, int entry);   // nullptr, wenn leer
const char* movie_path(int index);
}

// engine/audio/spatial.h
namespace restta::audio {
struct Vec3 { float x = 0, y = 0, z = 0; };
struct Listener { Vec3 pos, forward{0, 0, -1}, up{0, 1, 0}; };
struct Spatial { float gain = 1.0f; float pan = 0.0f; float pitch = 1.0f; };  // pan -1 links .. +1 rechts
constexpr float kRolloff = 4.0f;    // 0x55c2c8-Aufruf in sound_init_4f3ab0
Spatial compute_spatial(const Listener& l, const Vec3& src, const Vec3& src_velocity, float min_distance);
bool culled(const Listener& l, const Vec3& src, float max_distance);  // Regel aus 0x4f4910
}

// engine/audio/mixer.h  (läuft im Ton-Thread; Spielcode spricht nur über SoundSystem)
namespace restta::audio {
enum class Bus : uint8_t { Sfx, Dialogue, Music, Video };
struct VoiceStart {
    std::shared_ptr<const PcmBuffer> pcm;   // oder stream != nullptr
    std::shared_ptr<class StreamSource> stream;
    Bus bus = Bus::Sfx;
    float volume = 1.0f;          // 0..1, Grundlautstärke des Eintrags (Spalte 2 / 255)
    int priority = 128;
    bool loop = false;
    bool positional = false;
    Vec3 pos;
    float min_distance = 1.0f;
};
using VoiceId = int32_t;          // Index (untere 12 Bit, < kVoices) + Generation, wie das FMOD-Handle
constexpr int kVoices = 56;       // wie die Kanaltabelle 0x5cdd60
class Mixer {
public:
    void configure(int device_rate, int device_channels);
    VoiceId start(const VoiceStart&);           // -1, wenn kein Platz (Raub nach Priorität)
    void stop(VoiceId);
    bool playing(VoiceId) const;
    void set_voice_volume(VoiceId, float);
    void set_voice_spatial(VoiceId, const Vec3& pos, const Vec3& vel);
    void set_listener(const Listener&);
    void set_bus_volume(Bus, float);
    void set_master(float);
    void render(int16_t* out, int frames);      // Rückruf von platform::AudioDevice
};
}

// engine/audio/sound_system.h  (Spielthread; Regeln des Originals)
namespace restta::audio {
using Channel = int;  // Kanalindex 0..55 wie im Original, -1 = keiner
struct EndListener { virtual void sound_ended(Channel ch, int source) = 0; };  // ersetzt Nachricht 0x1413
struct SoundConfig {
    bool enabled = true;          // Startschalter "sound"
    int quality = 1;              // Option +0x20: 0 → 22050, 1 → 44100, 2 → 48000
    std::string language;         // "eng", "ger", ...; nur ≠ "eng" versucht <name>_<sprache>
    float master = 1.0f, sfx = 1.0f, music = 0.3f, dialogue = 0.8f;
};
class SoundSystem {
public:
    bool init(const SoundConfig&, class core::Files&, platform::AudioDevice*);  // liest sound/sounddef.txt
    void shutdown();
    // Laden (0x4f42d0, 0x4f4550, 0x4f4590, 0x4f45d0, 0x4f47f0)
    bool load_effect(int id);
    void load_effects(uint32_t mask);
    void free_effects(uint32_t mask);
    bool load_voice_group(int group);
    void free_voice_groups();
    // Abspielen (0x4f4870, 0x4f4c10, 0x4f4b70, 0x4f4c30, 0x4f5350)
    Channel play(int id, const Vec3* pos);                       // SFX, mit Ausschluss und Höchstzahl
    Channel play_unculled(int id, const Vec3* pos, float factor);
    Channel play_dialogue(int id);
    Channel say(int group, int entry, const Vec3& pos);
    void stop(Channel);                                         // 0x4f4c70
    void stop_all();                                            // 0x4f4d60
    void set_position(Channel, const Vec3&);                    // 0x4f55d0
    void set_end_listener(Channel, EndListener*);               // 0x4f5410
    int channel_volume(Channel) const;  int set_channel_volume(Channel, int v);  // 0x4f4dd0, 0x4f4d90
    // Musik (0x4f5260, 0x4f51e0, 0x4f5230)
    bool music_play(int track);         // schließt vorher nur diesen Platz, wie das Original
    void music_stop(int track);
    void music_stop_all();
    // Lautstärken (0x4f5620, 0x4f56a0, 0x4f5770, 0x4f5720, 0x4f5810, 0x4f5860)
    float set_sfx(float), set_music(float), set_dialogue(float);
    void set_master_fade(float v);
    void duck();  void unduck();
    // Je gezeichnetem Weltbild (0x4f4f60 mit 0x4f4df0): Ende erkennen, Zähler, Positionen, Hörer
    void update_listener(const float camera_matrix[16], float frame_seconds, bool apply);
    void debug_lines(std::vector<std::string>& out) const;     // wie 0x4f5440
};
}

// engine/video/avi.h
namespace restta::video {
struct AviStreamInfo { char type[4]; char handler[4]; uint32_t scale, rate, length; std::vector<uint8_t> format; };
struct AviChunk { int stream; bool keyframe; uint64_t offset; uint32_t size; };
class AviReader {
public:
    bool open(std::vector<uint8_t> file, std::string* error);   // ganze Datei im Speicher (größte 25 MB)
    const std::vector<AviStreamInfo>& streams() const;
    const std::vector<AviChunk>& index() const;                 // aus idx1, sonst aus movi
    const uint8_t* chunk_data(const AviChunk&) const;
};
}

// engine/video/indeo5.h
namespace restta::video {
struct YuvFrame { int width = 0, height = 0; std::vector<uint8_t> y, u, v; };  // 4:1:0
class Indeo5Decoder {
public:
    bool init(int width, int height);
    bool decode(const uint8_t* data, size_t size, YuvFrame& out);   // false: Bild kaputt, letztes zeigen
};
}

// engine/video/movie.h
namespace restta::video {
class MoviePlayer {
public:
    bool open(class core::Files&, const std::string& path, audio::SoundSystem*);
    void update(double seconds);         // Bildwahl am Tonzeitgeber, sonst an der Uhr
    bool finished() const;
    void skip();                         // Escape oder Leertaste, wie 0x52d1a0
    const uint8_t* rgba() const;         // aktuelles Bild, width() x height()
    int width() const; int height() const;
    bool frame_changed() const;          // nur dann Textur neu hochladen
};
}
```

### 4.3 Datenfluss

1. Start: `SoundSystem::init` öffnet `AudioDevice` (Rate aus Qualität, stereo), liest `sounddef.txt` über die Dateischicht, verbindet Tabellen und Parameter. Kein Gerät: Spiel läuft stumm, alle Aufrufe liefern -1 bzw. nichts (wie `sound 0`).
2. Laden: Spielthread liest Datei über `core::Files` (ohne Groß-/Kleinschreibung, Sprachfassung zuerst), dekodiert ADPCM komplett nach `PcmBuffer` (geteilt per `shared_ptr<const>`, damit Freigeben während des Mischens sicher ist). Musikdateien bleiben komprimiert im Speicher (bis 10 MB) und werden im Ton-Thread blockweise dekodiert; keine Datei-Ein-/Ausgabe im Ton-Thread.
3. Abspielen: `SoundSystem` prüft die Regeln (Höchstzahl, Ausschluss, Gruppenlautstärke), schreibt einen Befehl in eine Warteschlange zum Mischer und führt die Kanaltabelle (56 Plätze, Quelle, Position, Ende-Empfänger) selbst im Spielthread.
4. Je Weltbild: `update_listener` fragt beim Mischer ab, welche Stimmen fertig sind, meldet Enden an die `EndListener` (im Spielthread, wie `0x1413` im Original), aktualisiert Positionen und Geschwindigkeiten, setzt den Hörer.
5. Ton-Thread: `AudioDevice`-Rückruf → `Mixer::render`: Befehle übernehmen, je Stimme linear resamplen (11 025/22 050/44 100 → Geräterate), Lautstärke = Grundlautstärke * Bus * Master * Dämpfung, Panorama, in int32 summieren, auf int16 begrenzen.
6. Video: `MoviePlayer` liest die AVI ganz, dekodiert Ton (PCM oder ADPCM) in einen Strom auf Bus `Video`, dekodiert Bilder nach Bedarf (Bildnummer = Tonposition * Bildrate), wandelt YUV 4:1:0 nach RGBA. Der Oberflächen-Bildschirm "movieplayer" lädt das Bild per `glTexSubImage2D` in eine Textur 1024x512 (Zweierpotenz, sicher auf GeForce 7800 und GL 2.1) und zeichnet nur den genutzten Ausschnitt.

### 4.4 Abhängigkeiten

- braucht: `engine/platform` (`AudioDevice`, Zeit, ein Mutex oder Spinlock), `core/files.h` (Dateien, Groß-/Kleinschreibung), `core/log.h`, Optionen (Lautstärken, Qualität), Lokalisierung (Sprachendung), Kameramatrix aus der Welt.
- wird gebraucht von: Oberfläche (Klicks, Bildschirmmusik, Filmbildschirm, Blende, Lautstärkeregler), Welt und Einheiten (Effekte, Rufe, Ende-Meldungen), Missionen (Laden nach Maske, Dialoge, Musikindex), Renderer (Videotextur).
- XP: Ton-Thread und Sperren nur über die Plattformschicht. Ob `std::mutex`/`std::thread` der aktuellen MSVC-STL mit den `xp_thunks` auf XP laufen, ist nicht verifiziert (offene Frage 6); im Zweifel `CRITICAL_SECTION` im Win32-Backend. `waveOut` gibt es ab Windows 95. Keine SIMD-Pflicht im Mischer (ein SSE2-Pfad nur mit Prüfung).

## 5. Tests

### 5.1 Ohne Spiel (`engine/tests/`, reine Logik)

- WAV: kleine selbst erzeugte Dateien (PCM 16, MS ADPCM mono/stereo, ungerade `data`-Länge ohne Füllbyte, Blöcke nach `data`, fehlender `fact`). Erwartung: Kopfwerte, Samplezahl, keine Leseüberläufe.
- ADPCM: Testvektoren aus eigenem Kodierer im Test (Sinus kodieren, dekodieren, Fehler unter Schwelle) und feste Blöcke mit vorab berechneter Ausgabe (aus der Spezifikation von Hand nachgerechnet).
- `sounddef`: Text mit Kommentarkopf, Leerzeichen und `;NAME`, fehlende Zeile, kaputte Zeile, CRLF und LF.
- Spatial: Gewinn 1 unter `min`, Halbierungsabstand für Rolloff 4, Panorama links/rechts bei Quelle links/rechts der Kamera (mit der Händigkeit der Spielwelt; das Original negiert x für FMOD), Ausschluss genau an der Reichweite (Gleichheit spielt noch, Vergleich `>` in `0x4f4910`).
- Mischer deterministisch: Stimme mit Konstante rendern und Summe prüfen; Schleife; Priorität (57. Stimme raubt die niedrigste); Bus-Lautstärken; Begrenzung bei Übersteuerung; Resampling 11 025 → 44 100 erhält die Länge.
- SoundSystem-Regeln mit Attrappen-Mischer: Höchstzahl je Effekt, Zähler sinkt erst nach `update_listener` oder `stop`, Ende-Meldung mit Quelle, Dialog-Bit und Lautstärke, `duck`/`unduck` (10 %, Wiederherstellung), Musik schließt nur denselben Platz.
- AVI: synthetische Mini-AVI (ein Videostrom, ein Tonstrom, `idx1`).

### 5.2 Mit Dateien der Installation (`RESTTA_DATA`, sonst übersprungen)

- Alle 1050 WAV dekodieren fehlerfrei, Frames = `fact`.
- `sounddef.txt`: 812 Einträge, `File52` = 200,150,1,0,10000 `BUTTON_CLICK1`, `File811` = 200,160,100,500,1.
- Alle Pfade aus den Tabellen über die Dateischicht auffindbar (940 Ton, 3 Video).
- Drei AVIs: Bildzahl 223, 379, 1973; Formate wie in 2.7; Indeo 5 dekodiert alle Bilder ohne Fehler.
- Abgleich gegen eine unabhängige Dekodierung (z.B. `ffmpeg` auf dem Entwicklerrechner, Ausgabe außerhalb des Repos): ADPCM bitgleich, Indeo-5-Bilder mit PSNR über einer Schwelle (Vorschlag 40 dB). Das Werkzeug dafür (`tools/`) schreibt nur Prüfsummen und Kennzahlen, keine Spieldaten.

### 5.3 Nur im Spiel und gegen das Original

- Hauptmenü: Musik spielt, Klicks hörbar, Lautstärkeregler wirken (Meilenstein 4).
- Briefing: Sprache, Musik und Effekte auf 10 % abgesenkt, danach zurück.
- Einsatz: Effekte links/rechts richtig, leiser mit Abstand, Rufe der Soldaten, Musikwechsel bei Ereignissen (TroopersChase, Victory).
- Videos: Start mit Logos und Intro, Escape/Leertaste überspringen, `nomovies` überspringt alles.
- Vergleich mit dem Original: Original mit `debuglog` starten (`btlog.log` hat die SOUND-Zeilen der Init, "Allocated DIALOGUE/SAY Channel", Fehler beim Laden), Neubau loggt dieselben Ereignisse mit Effekt-ID; Ereignisfolgen vergleichen. Ton aufnehmen (WASAPI-Loopback auf dem Build-Rechner) bei festen Szenen (Klick im Menü, Explosion in bekanntem Abstand) und Pegel/Panorama vergleichen, daraus Dämpfungskurve und Panorama des Originals ableiten (Abschnitt 3.6 Annahme prüfen). Die Kanalanzeige `sound_debug_draw_4f5440` des Originals zeigt Lautstärke und Priorität je Kanal; wie man sie einschaltet, ist offen.

### 5.4 Filmton im echten Spielablauf (RST-5610)

Grüne Tests belegen nicht, dass das Spiel selbst Ton abspielt. Prüfung: echte Exe außerhalb aller Bildschirme starten, `restta.exe --background --data <Spielordner> --settings <ini mit [Game] skip_intro=0> --ticks 6000`, in `restta.log` steht je Film `Filmton: x s übergeben, y s gemischt, Spitze n` (`app/movie_output.cpp`, Zähler im Mischer). Gemessen am 23.12.2026: 7,43 / 12,60 / 78,90 s, übergeben gleich gemischt, Spitze 32552 bis 32768. Der Hintergrundmodus mischt und nullt erst die Ausgabe, `--headless` öffnet kein Tongerät und taugt dafür nicht. Weitere Filme hat das Spiel nicht (`FMV/`, drei Dateien); die Kamerafahrten im Einsatz sind Skript mit Sprache aus dem Tonsystem, in C1M1A kurz belegt (12,4 s von 12,6 s Dialog SS1 gemischt, Spitze 17405). Das Bild der Filme bleibt schwarz (kein Indeo-5-Dekoder).

## 6. Arbeitspakete

| Nr | Titel | Umfang | Größe | Abnahme |
|---|---|---|---|---|
| T1 | WAV und MS ADPCM | `engine/audio/wav.h`, `adpcm.h` + Tests | M | Tests 5.1 grün; mit `RESTTA_DATA` alle 1050 Dateien, Frames = `fact`; Stichproben bitgleich zu einer unabhängigen Dekodierung |
| T2 | sounddef-Parser | `engine/audio/sound_def.h` + Tests | S | 812 Einträge, Werte wie 5.2, Warnungen bei kaputten Zeilen statt Abbruch |
| T3 | Tabellen | `engine/audio/sound_tables.h` mit Effekt-, Musik-, Sprach-, Videotabelle, nach Entscheidung zu offener Frage 1; Generator in `tools/` falls Laufzeit-Extraktion | M | alle Pfade über die Dateischicht auffindbar; Modi und Masken stimmen mit der Exe überein (Prüfskript) |
| T4 | Spatial | `engine/audio/spatial.h` + Tests | S | Tests 5.1; Formeln dokumentiert und als Annahme markiert, bis 5.3 gemessen ist |
| T5 | Mischer | `engine/audio/mixer.h`: 56 Stimmen, Busse, Priorität, Schleife, Resampling, Stromquellen, Befehlswarteschlange | L | deterministische Tests 5.1; 56 Stimmen bei 44,1 kHz unter 5 % CPU auf dem XP-Testrechner (Messung) |
| T6 | Musikstrom | `engine/audio/music_stream.h`: ADPCM aus Speicher, Schleife, Ende | S | Strom = vollständige Dekodierung (Test); nahtlose Schleife; 18 Musikstücke laufen |
| T7 | Plattform-Ton Win32 | `engine/platform/win32_audio.cpp` (`waveOut`), falls die Grundlage es nicht liefert | M | Sinus 1 kHz auf dem Build-Rechner und XP-Testrechner hörbar, kein Knacken bei 4 x 1024 Frames; `check_xp.py` passt |
| T8 | SoundSystem | `engine/audio/sound_system.h`: Regeln aus Abschnitt 3 (Laden nach Maske, Höchstzahl, Ende, Dialog, SAY, Absenken, Blende, Musik, Debugzeilen) | L | Regel-Tests mit Attrappen-Mischer; Menümusik im Spiel (Meilenstein 4) |
| T9 | AVI-Demuxer | `engine/video/avi.h` | M | drei Dateien: Ströme, Formate, Bildzahl wie 2.7 |
| T10 | Indeo-5-Dekoder | `engine/video/indeo5.h`, eigene Umsetzung nach öffentlicher Beschreibung, nichts kopiert | XL | alle 2575 Bilder dekodiert; PSNR gegen Referenz über Schwelle; 640x480 bei 30 Bildern/s auf dem XP-Testrechner in Echtzeit |
| T11 | Filmspieler | `engine/video/movie.h`: Taktung am Tonzeitgeber, YUV → RGBA, Überspringen, Sprachfassung, `nomovies` | M | Logos und Intro laufen synchron (Lippen/Schnitt mit Original verglichen), Escape und Leertaste überspringen |
| T12 | Vergleichswerkzeug | `tools/`: Loopback-Aufnahme und Pegel-/Panoramaauswertung, Log-Vergleich Original/Neubau | M | Dämpfungskurve und Panorama des Originals gemessen und in dieser Datei als belegt eingetragen |

Unabhängig baubar: T1, T2, T4, T9, T10, T12 sofort; T5 und T6 brauchen nur die Schnittstelle aus T1; T3 nach Entscheidung; T7 nur Plattform; T8 nach T1, T2, T3, T5 (gegen Attrappen früher); T11 nach T1, T9, T10 und T5.

## 7. Offene Fragen

1. **Herkunft der Tabellen (Pfade, Modi, Masken):** Sie stehen nur in der Exe (`0x597c78`, `0x59e218`, `0x5a3398`, `0x58cf04`, `0x592488`). Entweder als eigene Datentabelle im Repo (812 + 30 + 10 x 68 + 3 Dateinamen mit Flags, keine Spieltexte, aber aus der Exe abgeleitet) oder zur Laufzeit aus der installierten `StarshipTroopers.exe` lesen (dann je Stand eigene Adressen für 1.0, 1.1, Nvidia, und die Engine hängt an der Original-Exe). Entscheidung.
2. **Bedeutung der Ladegruppen-Bits** (`+0x08`, Bits 2 bis 29): vermutet Front End, gemeinsames Spiel und je Einsatz; die 27 Aufrufer von `0x4f4550` müssten zugeordnet werden (Aufgabe des Oberflächen- und Missions-Subsystems).
3. **Videos:** Eigener Indeo-5-Dekoder (XL, Risiko), Videos weglassen (wie das Original ohne Codec, vermutet) oder auf XP den System-Codec über Video for Windows nutzen (nur XP, nicht plattformunabhängig)? Vorher prüfen, ob das Original auf dem Build-Rechner die Videos zeigt.
4. **FMOD-3-Verhalten im Detail:** Dämpfungskurve bei Rolloff 4, Panoramagesetz, Doppler, Lautstärkekurve (linear 0..255 angenommen), Kanalraub bei gleicher Priorität. Nur durch Messung am Original klärbar (T12).
5. **Sprachgruppe 2** (`0x5bb818`, BSS): Wer füllt sie und mit welchen Dateien? Möglicherweise erklärt das einen Teil der 110 nicht statisch verwiesenen WAV-Dateien.
6. **XP und C++-Thread-Primitive:** Laufen `std::mutex`, `std::thread`, `std::atomic` der eingesetzten MSVC-STL mit `xp_thunks` auf XP? Sonst stellt die Plattformschicht eigene Primitive.
7. **Welcher Bildschirm startet die Hauptmenümusik** und woher kommen `+0x70`/`+0x74` der Missionsdaten (`global_5b7f28`)?
8. **`smpl`-Schleifenpunkte** in 14 Dateien: von FMOD 3 ausgewertet oder nicht? Die Werte passen nicht zu den Samplezahlen; vermutlich ignoriert.
9. **Bit 3 (`0x8`, SAY)** im Kanaleintrag: Wer setzt es? `sound_say_channel_4f5350` setzt es nicht, nur die Quelle.
10. **Videoton:** Folgt er im Neubau einer Spiel-Lautstärke (Musik? Master?) oder bleibt er wie im Original unabhängig? Vorschlag: eigener Bus mit 1,0, Master wirkt.

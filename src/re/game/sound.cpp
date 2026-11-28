// Ton über FMOD (Importe der Exe). Beleg: ghidra/dump.py 0x4f4010 0x4f5620 0x4f56a0 0x4f5770, Beschreibung in
// docs/start-und-schleife.md (Abschnitt Ton).
#include "re.h"

#include <cstdint>

namespace {
int& g_sound_enabled = re::global<int>(0x5baf34);
void*& g_sound_buffer = re::global<void*>(0x5ba06c);   // beim Schließen freigegeben, Inhalt unbekannt
float& g_volume_plain = re::global<float>(0x5b86d8);
float& g_volume_flag4 = re::global<float>(0x5b86dc);
float& g_volume_channels = re::global<float>(0x5b9f64);
const float& g_volume_min = re::global<const float>(0x55c324);    // 0.0
const float& g_volume_max = re::global<const float>(0x55c30c);    // 1.0
const float& g_volume_scale = re::global<const float>(0x55c314);  // 255.0, FMOD-Lautstärke 0..255

// 30 FMOD-Kanäle (0x5bae2c bis 0x5baea4), -1 = frei
int (&g_channels)[30] = re::global<int[30]>(0x5bae2c);

// 56 Einträge zu 0x4c Byte ab 0x5cdd60 (Ausschnitt)
struct Sample {
    int channel;    // +0x00 FMOD-Kanal
    uint8_t flags;  // +0x04 Bit 0: belegt, Bit 2: unterscheidet die beiden Lautstärkegruppen
    uint8_t pad[0x33];
    int volume;     // +0x38 Grundlautstärke, wird mit der Gruppenlautstärke multipliziert
    uint8_t pad2[0x10];
};
static_assert(sizeof(Sample) == 0x4c);
Sample (&g_samples)[56] = re::global<Sample[56]>(0x5cdd60);

auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);

// FMOD 3 über die Importtabelle der Exe
void fsound_close() {
    (*re::orig<void(__stdcall*)()>(0x55c290))();
}
void fsound_set_volume(int channel, int volume) {
    (*re::orig<signed char(__stdcall*)(int, int)>(0x55c288))(channel, volume);
}

// Auf min..max begrenzen wie das Original (FCOM): unter min oder NaN ergibt min.
float clamp_volume(float v) {
    if (!(v >= g_volume_min)) return g_volume_min;
    return v > g_volume_max ? g_volume_max : v;
}

// FILD + FMUL bei 24-Bit-FPU: Ganzzahl exakt mal float, einmal gerundet.
int scaled(int base, float factor) {
    return static_cast<int>(static_cast<float>(static_cast<double>(base) * factor));
}

float set_sample_volume(float& group, float v, bool flag4) {
    const float old = group;
    group = clamp_volume(v);
    for (Sample& s : g_samples) {
        if ((s.flags & 1) && ((s.flags & 4) != 0) == flag4) fsound_set_volume(s.channel, scaled(s.volume, group));
    }
    return old;
}
}  // namespace

// Bei eingeschaltetem Ton: Puffer 0x5ba06c freigeben, FSOUND_Close.
// FUNCTION: STTA 0x4f4010
void __cdecl sound_close() {
    if (!g_sound_enabled) return;
    if (g_sound_buffer) {
        heap_free(g_sound_buffer);
        g_sound_buffer = nullptr;
    }
    fsound_close();
}
RE_HOOK(0x4f4010, sound_close, "a1 34 af 5b 00 85 c0 74 22");

// Die drei Lautstärken der Optionen (+0x2c, +0x30, +0x34): begrenzen, setzen, an alle betroffenen FMOD-Kanäle
// geben, alten Wert zurück. Welche Gruppe Effekte, Musik oder Sprache ist, ist nicht verifiziert.
// FUNCTION: STTA 0x4f5620
float __cdecl sound_set_volume_plain(float v) {
    return set_sample_volume(g_volume_plain, v, false);
}
RE_HOOK(0x4f5620, sound_set_volume_plain, "d9 44 24 04 d8 15 24 c3 55 00");

// FUNCTION: STTA 0x4f5770
float __cdecl sound_set_volume_flag4(float v) {
    return set_sample_volume(g_volume_flag4, v, true);
}
RE_HOOK(0x4f5770, sound_set_volume_flag4, "d9 44 24 04 d8 15 24 c3 55 00");

// FUNCTION: STTA 0x4f56a0
float __cdecl sound_set_volume_channels(float v) {
    const float old = g_volume_channels;
    g_volume_channels = clamp_volume(v);
    for (int ch : g_channels) {
        if (ch >= 0) fsound_set_volume(ch, static_cast<int>(g_volume_channels * g_volume_scale));
    }
    return old;
}
RE_HOOK(0x4f56a0, sound_set_volume_channels, "d9 44 24 04 d8 15 24 c3 55 00");

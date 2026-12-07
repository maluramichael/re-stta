// Nachbauten aus dem Adressbereich 0x4f0000 bis 0x4fffff (Welle 17, Paket 6; die übrigen stehen in text_4f.cpp und
// text_4f_w151.cpp), Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
auto* const options_get = re::orig<uint8_t* __cdecl()>(0x402fd0);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);
auto* const sound_error_text_current_4f4040 = re::orig<const char* __cdecl()>(0x4f4040);
auto* const sound_init_block_4f4f40 = re::orig<int* __cdecl(int*)>(0x4f4f40);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const working_dir_copy_533c60 = re::orig<char* __cdecl(char*, const char*, const char*)>(0x533c60);
auto* const heap_alloc_zero = re::orig<void* __cdecl(void*, int)>(0x5323e0);
void*& g_main_heap = re::global<void*>(0x869d3c);
int& g_sound_enabled = re::global<int>(0x5baf34);
int& g_sound_device = re::global<int>(0x5baf2c);
int& g_sound_software_only = re::global<int>(0x5baf30);
int& g_sound_latency = re::global<int>(0x5baf38);
int& g_sound_buffer = re::global<int>(0x5ba06c);
int& g_5cee00 = re::global<int>(0x5cee00);  // 1, wenn der Treiber EAX meldet
int& g_5cee04 = re::global<int>(0x5cee04);  // 1, wenn genug Hardwarekanäle da sind
int& g_5b92ac = re::global<int>(0x5b92ac);
int& g_volume_plain = re::global<int>(0x5b86d8);
int& g_volume_channels = re::global<int>(0x5b9f64);
int& g_volume_flag4 = re::global<int>(0x5b86dc);
int& g_5b92b0 = re::global<int>(0x5b92b0);  // Zähler je Soundeffekt, 0x32c Stück
int& g_5ba074 = re::global<int>(0x5ba074);  // Samples der Soundeffekte, 0x32c Stück
int (&g_channels)[30] = re::global<int[30]>(0x5bae2c);
int (&g_channel_flags)[30] = re::global<int[30]>(0x5baeb0);
int& g_5b87e4 = re::global<int>(0x5b87e4);                       // Sprach-Samples, Abstand 0x28 Byte je Eintrag
uint8_t* (&g_5a3398)[10] = re::global<uint8_t* [10]>(0x5a3398);  // Zeiger auf die Sprachtabellen
const float& g_fmod_version_55c924 = re::global<const float>(0x55c924);

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
const char* str(uint32_t addr) {
    return reinterpret_cast<const char*>(addr);
}
int& mem(uint32_t addr) {
    return *reinterpret_cast<int*>(static_cast<uintptr_t>(addr));
}
// Funktion aus dem Importverzeichnis (IAT-Eintrag), so wie der Originalcode sie über CALL [adr] ruft.
template <class F>
F* iat(uint32_t addr) {
    return *reinterpret_cast<F**>(static_cast<uintptr_t>(addr));
}
}  // namespace

// Ton starten (aus game_init): Mischrate und Mixer aus den Optionen (+0x20: 0 = 22000/4, 2 = 48000/8, sonst 44100/8),
// Betriebssystem über GetVersionExA, FMOD-Version (muss 0x55c924 sein), Ausgabe, Treiber, Mixer, Treiberfähigkeiten
// loggen, Hardwarekanäle (1000 nur bei g_sound_software_only == 1), Puffergröße, FSOUND_Init. Danach die Tabellen der
// Samples, Kanäle und Sprachgruppen leeren, die Effekt-Parameter aus sound/sounddef.txt (Abschnitt
// SoundEffectRunTimeBindingData, File0..File811, "%d,%d,%f,%f,%d" nach 0x597c84 + i * 0x20) lesen, den Puffer
// 0x5ba06c anlegen und die Lautstärken aus den Optionen übernehmen. 1 bei Erfolg oder ausgeschaltetem Ton, sonst 0.
// FUNCTION: STTA 0x4f3ab0
int __cdecl sound_init_4f3ab0() {
    if (g_sound_enabled == 0) return 1;
    int rate, mixer;
    const int quality = at<int>(options_get(), 0x20);
    if (quality == 0) {
        rate = 22000;
        mixer = 4;
    } else if (quality == 2) {
        rate = 48000;
        mixer = 8;
    } else {
        rate = 44100;
        mixer = 8;
    }
    OSVERSIONINFOA ver;
    ver.dwOSVersionInfoSize = sizeof(ver);
    iat<BOOL __stdcall(OSVERSIONINFOA*)>(0x55c0ac)(&ver);
    bt_log(str(0x586708));
    bt_log(str(0x5866ec));
    int output;
    const char* os_msg;
    if (ver.dwPlatformId == 1) {
        output = 2;
        os_msg = ver.dwMinorVersion == 0 ? str(0x5865b4) : str(0x586550);
    } else if (ver.dwPlatformId == 2) {
        if (ver.dwMajorVersion < 5) {
            output = 1;
            os_msg = str(0x58660c);
        } else {
            output = 2;
            os_msg = str(0x586670);
        }
    } else {
        bt_log(str(0x5866d8));
        return 0;
    }
    bt_log(os_msg);
    // FCOMP + TEST AH,0x40: gleich (oder ungeordnet) geht weiter
    const float version = iat<float __stdcall()>(0x55c258)();
    if (version < g_fmod_version_55c924 || version > g_fmod_version_55c924) {
        bt_fatal(str(0x5864fc), 0xa0000000u, 0x40099999u);  // die beiden Hälften des double wie im Original
        return 0;
    }
    // ABWEICHUNG nur im Testmodus: stumme Ausgabe (FSOUND_OUTPUT_NOSOUND). Der Ton läuft dabei normal, damit die
    // Tonwege mitgetestet werden: abgeschaltet verdeckte er den Absturz beim Einsatzstart (0x4fcb10).
    if (re::background_mode()) output = 0;
    const char* fail_fmt;
    const char* fail_arg;
    if (!iat<int8_t __stdcall(int)>(0x55c264)(output)) {
        fail_arg = sound_error_text_current_4f4040();
        fail_fmt = str(0x5864d0);
    } else if (!iat<int8_t __stdcall(int)>(0x55c268)(g_sound_device)) {
        fail_arg = sound_error_text_current_4f4040();
        fail_fmt = str(0x5864a0);
    } else if (!iat<int8_t __stdcall(int)>(0x55c26c)(mixer)) {
        fail_arg = sound_error_text_current_4f4040();
        fail_fmt = str(0x58647c);
    } else {
        auto* const get_driver = iat<int __stdcall()>(0x55c2bc);
        uint32_t caps = 0;
        iat<int8_t __stdcall(int, uint32_t*)>(0x55c2c0)(get_driver(), &caps);
        bt_log(str(0x586708));
        bt_log(str(0x586460));
        bt_log(str(0x586708));
        switch (iat<int __stdcall()>(0x55c2ac)()) {
            case 0:
                bt_log(str(0x58643c));
                break;
            case 1:
                bt_log(str(0x586404));
                break;
            case 2:
                bt_log(str(0x5863dc));
                break;
            case 3:
                bt_log(str(0x5863bc));
                break;
            default:
                break;
        }
        bt_log(str(0x5863a0), iat<const char* __stdcall(int)>(0x55c2b0)(get_driver()));
        if (caps == 0) bt_log(str(0x586334));
        if (caps & 1) bt_log(str(0x586304));
        if (caps & 2) {
            bt_log(str(0x5862dc));
            g_5cee00 = 1;
        } else {
            g_5cee00 = 0;
        }
        if (caps & 4) bt_log(str(0x586290));
        if (caps & 8) bt_log(str(0x586244));
        const int min_hw = g_sound_software_only == 1 ? 1000 : 0;
        iat<int8_t __stdcall(int)>(0x55c2cc)(min_hw);
        iat<int8_t __stdcall(int)>(0x55c2c4)(0x18);
        bt_log(str(0x5861f0), min_hw);
        if (g_sound_latency != 0) iat<int8_t __stdcall(int)>(0x55c2d0)(g_sound_latency);
        if (!iat<int8_t __stdcall(int, int, uint32_t)>(0x55c2b8)(rate, 0x20, 0)) {
            char msg[1024];
            crt_sprintf(msg, str(0x586188), sound_error_text_current_4f4040());
            iat<int __stdcall(HWND, const char*, const char*, UINT)>(0x55c20c)(nullptr, msg, str(0x58617c), 0x30);
            fail_arg = sound_error_text_current_4f4040();
            fail_fmt = str(0x58615c);
        } else {
            g_5cee04 = 0;
            if (caps & 1) {
                auto* const num_hw = iat<int __stdcall()>(0x55c2b4);
                if (num_hw() < 0x18) {
                    bt_log(str(0x5860b0), min_hw);
                } else {
                    bt_log(str(0x58604c), num_hw());
                    g_5cee04 = 1;
                }
            }
            iat<int8_t __stdcall(float)>(0x55c2c8)(4.0f);
            std::memset(&g_5b92b0, 0, 0x32c * 4);
            std::memset(&g_5ba074, 0, 0x32c * 4);
            for (int& c : g_channels) c = -1;
            for (int& f : g_channel_flags) f = 0;
            for (uint32_t a = 0x59e228; a < 0x59e5e8; a += 0x20) {
                mem(a - 4) = 0xff;
                mem(a) = 0xff;
            }
            for (int k = 0; k < 10; ++k) {
                int* slot = &g_5b87e4 + k;
                for (int off = 0; off < 0x880; off += 0x20) {
                    uint8_t* const tbl = g_5a3398[k];
                    *slot = 0;
                    slot += 10;
                    at(tbl, off + 0xc) = 0xf0;
                    at(tbl, off + 0x10) = 0xdc;
                    at(tbl, off + 0x14) = 0;
                    at(tbl, off + 0x18) = 0;
                    at(tbl, off + 0x1c) = 3;
                }
            }
            char path[260];
            working_dir_copy_533c60(path, nullptr, str(0x586038));
            bt_log(str(0x585ff8), str(0x586038), path);
            auto* const get_profile_string =
                iat<DWORD __stdcall(const char*, const char*, const char*, char*, DWORD, const char*)>(0x55c08c);
            char key[32];
            char line[1024];
            int i = 0;
            for (uint32_t e = 0x597c78;; e += 0x20, ++i) {
                crt_sprintf(key, str(0x585ff0), i);
                if (get_profile_string(str(0x585fd0), key, str(0x5b188c), line, 0x400, path) == 0) {
                    fail_arg = key;
                    fail_fmt = str(0x585ea8);
                    break;
                }
                if (crt_sscanf_54d6d9(line, str(0x585fc0), &mem(e + 0xc), &mem(e + 0x10), &mem(e + 0x14),
                                      &mem(e + 0x18), &mem(e + 0x1c)) != 5) {
                    fail_arg = reinterpret_cast<const char*>(mem(e));
                    fail_fmt = str(0x585ef8);
                    break;
                }
                if (e + 0x20 + 0x18 >= 0x59e210) {
                    bt_log(str(0x585f9c));
                    g_sound_buffer = reinterpret_cast<int>(heap_alloc_zero(g_main_heap, 0x10));
                    sound_init_block_4f4f40(reinterpret_cast<int*>(g_sound_buffer));
                    g_5b92ac = at<int>(options_get(), 0x28);
                    g_volume_plain = at<int>(options_get(), 0x2c);
                    g_volume_channels = at<int>(options_get(), 0x30);
                    g_volume_flag4 = at<int>(options_get(), 0x34);
                    bt_log(str(0x585f80));
                    bt_log(str(0x585f44));
                    return 1;
                }
            }
        }
    }
    bt_fatal(fail_fmt, fail_arg);
    bt_log(str(0x585f44));
    return 0;
}
RE_HOOK(0x4f3ab0, sound_init_4f3ab0, "a1 34 af 5b 00 81 ec bc 05 00 00");

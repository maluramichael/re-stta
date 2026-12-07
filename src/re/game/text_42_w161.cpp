// Nachbauten aus dem Adressbereich 0x420000 bis 0x42ffff (Welle 16, Paket w16_1), Beleg ghidra/dump.py <adresse>.
// Sprungtabellen (0x42a19c, 0x42b718/0x42b724, 0x42b750/0x42b75c, 0x42b788/0x42b798) aus der Exe gelesen.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
void* ptr_of(int v) {
    return reinterpret_cast<void*>(static_cast<intptr_t>(v));
}

auto* const input_dispatch = re::orig<int __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const list_last_or_dispatch_12a_49ae40 = re::orig<int __cdecl(int)>(0x49ae40);
auto* const kind_class_423db0 = re::orig<int __cdecl(void*)>(0x423db0);
auto* const first_entry_type_in_set_42cfa0 = re::orig<int __cdecl(void*)>(0x42cfa0);
auto* const target_find_nearest_423260 = re::orig<void* __cdecl(void*, float*, int*)>(0x423260);
auto* const cmd_target_step_4241d0 = re::orig<int __cdecl(int, void*, void*, void*, int)>(0x4241d0);
auto* const object_near_and_aligned_423740 = re::orig<int __cdecl(void*, void*)>(0x423740);
auto* const move_dir_set_424bf0 = re::orig<int __cdecl(void*, const float*)>(0x424bf0);
auto* const near_check_42a1b0 = re::orig<int __cdecl(void*, void*)>(0x42a1b0);
auto* const cmd_allowed_for_type_429d40 = re::orig<int __cdecl(uint32_t, int, void*)>(0x429d40);
auto* const list_select_entry_423930 = re::orig<void* __cdecl(void*, int, int)>(0x423930);
auto* const select_entry_c8_42b3a0 = re::orig<int __cdecl(void*)>(0x42b3a0);
const float& g_float_55c468 = re::global<const float>(0x55c468);
}  // namespace

// Je nach Modus (+0x64 & 3, Tabelle 0x42a19c) Ziel über target_find_nearest_423260 holen, über cmd_target_step_4241d0
// prüfen und Nachricht 0x15 bzw. 0x17 an den Besitzer (+0xc8) schicken; Modus 0/1 richten danach über
// move_dir_set_424bf0 aus. Der Rückgabewert von 0x49ae40 liegt im Argumentplatz und dient im Modus 2 zugleich als
// Startwert der float-Ausgabe von target_find_nearest_423260. Rückgabe immer 1.
// FUNCTION: STTA 0x429e90
int __cdecl dispatch_by_mode64_429e90(void* p) {
    int local = 0;
    uint8_t* owner = at<uint8_t*>(p, 0);
    const int ref = list_last_or_dispatch_12a_49ae40(at<int>(p, 0));
    if (kind_class_423db0(p) != 0) return 1;
    at<int>(p, 0x38) = 5;
    at<int>(p, 0x3c) = 5;
    if (first_entry_type_in_set_42cfa0(at<void*>(p, 0)) != 0) return 1;
    void* q = static_cast<uint8_t*>(p) + 0xc;
    switch (at<uint32_t>(p, 0x64) & 3) {
        case 0: {
            uint8_t* e = static_cast<uint8_t*>(target_find_nearest_423260(p, nullptr, &local));
            if (!e) break;
            if (near_check_42a1b0(at<uint8_t*>(p, 0) + 0x20, e + 0x20) == 0) break;
            cmd_target_step_4241d0(at<int>(owner, 0xcc), p, e, q, local);
            if (at<int>(p, 0x6c) == 0 || local == 0) break;
            at<int>(p, 0x3c) = 1;
            input_dispatch(at<int>(owner, 0xc8), 0x15, at<uint8_t*>(p, 0) + 0x20, nullptr);
            if (object_near_and_aligned_423740(p, e) != 1) break;
            if (at<int>(ptr_of(ref), 8) == 1 || local == 0) break;
            move_dir_set_424bf0(p, reinterpret_cast<const float*>(e + 0x20));
            break;
        }
        case 1: {
            uint8_t* e = static_cast<uint8_t*>(target_find_nearest_423260(p, nullptr, &local));
            if (!e) break;
            cmd_target_step_4241d0(at<int>(owner, 0xcc), p, e, q, local);
            if (at<int>(p, 0x6c) == 0 || local == 0) break;
            at<int>(p, 0x3c) = 1;
            input_dispatch(at<int>(owner, 0xc8), 0x15, at<uint8_t*>(p, 0) + 0x20, nullptr);
            if (object_near_and_aligned_423740(p, e) != 1) break;
            if (at<int>(ptr_of(ref), 8) == 1 || local == 0) break;
            move_dir_set_424bf0(p, reinterpret_cast<const float*>(e + 0x20));
            break;
        }
        case 2: {
            float slot;
            std::memcpy(&slot, &ref, sizeof slot);
            uint8_t* e = static_cast<uint8_t*>(target_find_nearest_423260(p, &slot, &local));
            if (!e) break;
            if (slot >= g_float_55c468) break;  // FCOMP/TEST AH,1: NaN geht weiter
            const int r = cmd_target_step_4241d0(at<int>(owner, 0xcc), p, e, q, local);
            if (r == 1 || (local != 0 && r != 4 && r != 3)) {
                at<int>(p, 0x3c) = 1;
                input_dispatch(at<int>(owner, 0xc8), 0x17, nullptr, nullptr);
            }
            break;
        }
        case 3: {
            uint8_t* e = static_cast<uint8_t*>(target_find_nearest_423260(p, nullptr, &local));
            if (!e) break;
            at<int>(p, 4) = at<int>(e, 0x10);
            const int r = cmd_target_step_4241d0(at<int>(owner, 0xcc), p, e, q, local);
            if (r == 1 || local == 1) input_dispatch(at<int>(owner, 0xc8), 0x15, e + 0x20, nullptr);
            break;
        }
    }
    return 1;
}
RE_HOOK(0x429e90, dispatch_by_mode64_429e90, "51 55 56 8b 74 24 10");

namespace {
// Treffer: bei gesetztem Bit 0x100 und passendem Schlüssel (+0x24 gleich Eintrag+0x10) list_select_entry_423930,
// danach Bit 0x1000 setzen.
void entry_hit_42b3f0(void* p, void* e) {
    if ((at<uint32_t>(p, 0x2c) & 0x100) && at<int>(p, 0x24) == at<int>(e, 0x10)) {
        list_select_entry_423930(p, at<int>(e, 0x10), 0);
        at<uint32_t>(p, 0x2c) &= ~0x100u;
    }
    at<uint32_t>(p, 0x2c) |= 0x1000;
}
}  // namespace

// Einträge der Liste (*p)+0xd0 durchgehen (Typ +0x1c, bei 0xc2 Typ per Nachricht 0x426), passenden Typen Nachricht
// 0x248 schicken. flags & 4 / & 8 / sonst wählen die Typmenge; Rückgabe 1 bei Treffer, sonst 0.
// FUNCTION: STTA 0x42b3f0
int __cdecl dispatch_248_entries_42b3f0(void* p, int flags, int key) {
    at<uint32_t>(p, 0x2c) &= ~0x1000u;
    if (flags & 4) {
        for (uint8_t* e = static_cast<uint8_t*>(list_first(at<uint8_t*>(p, 0) + 0xd0)); e;
             e = static_cast<uint8_t*>(list_next(at<uint8_t*>(p, 0) + 0xd0, e))) {
            int type = at<int>(e, 0x1c);
            if (type == 0xc2) type = input_dispatch(at<int>(e, 0xcc), 0x426, nullptr, nullptr);
            switch (type) {
                case 0xa0:
                case 0xa1:
                case 0xaa:
                case 0xab:
                case 0xac:
                case 0xad: {
                    uint8_t* t = static_cast<uint8_t*>(send_11a_49ad60(key));
                    if (t && cmd_allowed_for_type_429d40(static_cast<uint32_t>(type), at<int>(p, 0), t) == 0) return 0;
                    if (input_dispatch(at<int>(e, 0xcc), 0x248, nullptr, nullptr) != 0) {
                        entry_hit_42b3f0(p, e);
                        if (t && at<int>(t, 0x1c) == 0x22 && type != 0xac && type != 0xad) {
                            input_dispatch(at<int>(t, 0xcc), 0x13b, ptr_of(at<int>(at<void*>(p, 0), 0x10)), nullptr);
                        }
                        return 1;
                    }
                    break;
                }
                case 0xa9:
                case 0xb9:
                case 0xc8:
                    break;
                default:
                    if (!(at<uint32_t>(p, 0x2c) & 0x100)) return 0;
                    break;
            }
        }
        return 0;
    }
    if (flags & 8) {
        for (uint8_t* e = static_cast<uint8_t*>(list_first(at<uint8_t*>(p, 0) + 0xd0)); e;
             e = static_cast<uint8_t*>(list_next(at<uint8_t*>(p, 0) + 0xd0, e))) {
            int type = at<int>(e, 0x1c);
            if (type == 0xc2) type = input_dispatch(at<int>(e, 0xcc), 0x426, nullptr, nullptr);
            switch (type) {
                case 0x9e:
                case 0x9f:
                case 0xa0:
                case 0xa1:
                case 0xaa:
                case 0xab:
                case 0xac:
                case 0xad:
                    if (input_dispatch(at<int>(e, 0xcc), 0x248, nullptr, nullptr) != 0) {
                        entry_hit_42b3f0(p, e);
                        return 1;
                    }
                    break;
                case 0xa9:
                case 0xb9:
                case 0xc8:
                    break;
                default:
                    if (!(at<uint32_t>(p, 0x2c) & 0x100)) return 0;
                    break;
            }
        }
        return 0;
    }
    if (void* t = send_11a_49ad60(key)) {
        const uint32_t ty = at<uint32_t>(t, 0x1c);
        if (ty >= 0x33 && (ty <= 0x36 || ty == 0x3b)) return 0;
    }
    select_entry_c8_42b3a0(p);
    for (uint8_t* e = static_cast<uint8_t*>(list_first(at<uint8_t*>(p, 0) + 0xd0)); e;
         e = static_cast<uint8_t*>(list_next(at<uint8_t*>(p, 0) + 0xd0, e))) {
        int type = at<int>(e, 0x1c);
        if (type == 0xc2) type = input_dispatch(at<int>(e, 0xcc), 0x426, nullptr, nullptr);
        switch (type) {
            case 0xa0:
            case 0xa1:
            case 0xaa:
            case 0xab:
            case 0xac:
            case 0xad:
            case 0xc0:
                return 0;
            case 0xa9:
                break;
            case 0xba:
            case 0xbb:
                if (flags & 2) return 0;
                [[fallthrough]];
            default:
                if (input_dispatch(at<int>(e, 0xcc), 0x248, nullptr, nullptr) != 0) return 1;
                break;
        }
    }
    return 0;
}
RE_HOOK(0x42b3f0, dispatch_248_entries_42b3f0, "53 8a 5c 24 0c 55 56 57");

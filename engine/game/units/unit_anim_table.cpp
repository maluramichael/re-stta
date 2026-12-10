// Animationswahl der Laufzeiteinheiten (Belege im Kopf von unit_anim_table.h).
//
// Exe-Tabellen (architektur.md 15), Stand StarshipTroopers.exe Nvidia (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000:
// - Soldaten: 0x561884, 210 Zeiger zu 4 Byte auf Namen (bis 0x561bcb; direkt dahinter beginnt die Namensliste
//   ST_TERUNIT_LOWER_* 0x561bcc). Leser: unit_ai_init_4299a0 (Meldung 0x13c mit 0xd2 Einträgen).
// - Bugs: je Klasse eine Zeigerliste; Zahl der Einträge aus der Schleifengrenze im Klassencode (cmp edi, Ende), Leser
//   spw_find_trace_by_name_5401a0 je Eintrag. Daneben der feste Modellpfad, den der Klassencode an
//   file_load_dispatch_wrapper_545d20 gibt (push-Adresse im Kommentar).
// Nur interne Bezeichner und Pfade; Datentest jeder Zeile gegen die Exe in tests/game/test_unit_draw.cpp.
#include "game/units/unit_anim_table.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>

namespace restta::game::units {

namespace {

// 0x561884, Index = Gruppe · 70 + Versatz.
// clang-format off
constexpr std::array<std::string_view, kSoldierAnimCount> kSoldierNames = {
    "H1_idle_lkaround",  // 0
    "H1_idle_breath",  // 1
    "H1_idle_lkright",  // 2
    "H1_idle_lkleft",  // 3
    "H1_fire1",  // 4
    "H1_fire2",  // 5
    "H1_bodyhitF",  // 6
    "H1_bodyhitB",  // 7
    "H1_knockedoverB",  // 8
    "H1_knockedoverF",  // 9
    "H1_death1",  // 10
    "H1_death1twitch",  // 11
    "H1_carriedbyhopper",  // 12
    "H1_death2",  // 13
    "H1_death2twitch",  // 14
    "H1_death3",  // 15
    "H1_death3twitch",  // 16
    "H1_run",  // 17
    "H1_changweapon",  // 18
    "H1_stealthwalk",  // 19
    "H1_walkback",  // 20
    "H1_stealthlkright",  // 21
    "H1_stealthlkleft",  // 22
    "H1_stealthlkaround",  // 23
    "H1_gotorelaxed",  // 24
    "H1_relaxedbreath",  // 25
    "H1_relaxedlkarnd",  // 26
    "H1_relaxedscratch",  // 27
    "H1_relaxedreload",  // 28
    "H1_relaxedarse",  // 29
    "H1_relaxedlkleft",  // 30
    "H1_relaxedlkright",  // 31
    "H1_gotoidle",  // 32
    "H1_celebrate",  // 33
    "H1_airshoot",  // 34
    "H1_pointatbugs",  // 35
    "H1_communicate",  // 36
    "H1_medicheal",  // 37
    "H1_gotopossessed",  // 38
    "H1_possessed",  // 39
    "H1_outofpossessed",  // 40
    "H1_execution",  // 41
    "H1_firerevolver",  // 42
    "H1_knifethrust",  // 43
    "H1_halt",  // 44
    "H1_advance",  // 45
    "H1_slowdown",  // 46
    "H1_liedown",  // 47
    "H1_stealth",  // 48
    "H1_doubletime",  // 49
    "H1_attack",  // 50
    "H1_extendedline",  // 51
    "H1_singlefile",  // 52
    "H1_arrow",  // 53
    "H1_encircle",  // 54
    "H1_circle",  // 55
    "H1_relaxedfixtsuit",  // 56
    "H1_relaxedflexsuit",  // 57
    "H1_bounce_takeoff",  // 58
    "H1_bounce_fly",  // 59
    "H1_bounce_flyhit",  // 60
    "H1_bounce_flybighit",  // 61
    "H1_bounce_falling",  // 62
    "H1_bounce_hitground",  // 63
    "H1_bounce_land",  // 64
    "H1_shuffle",  // 65
    "H1_shuffleL",  // 66
    "H1_shuffleR",  // 67
    "H1_salute",  // 68
    "H1_turrethold",  // 69
    "H2_idle_lkaround",  // 70
    "H2_idle_breath",  // 71
    "H2_idle_lkright",  // 72
    "H2_idle_lkleft",  // 73
    "H2_fire1",  // 74
    "H2_fire2",  // 75
    "H2_bodyhitF",  // 76
    "H2_bodyhitB",  // 77
    "H2_knockedoverB",  // 78
    "H2_knockedoverF",  // 79
    "H2_death1",  // 80
    "H2_death1twitch",  // 81
    "H2_carriedbyhopper",  // 82
    "H2_death2",  // 83
    "H2_death2twitch",  // 84
    "H2_death3",  // 85
    "H2_death3twitch",  // 86
    "H2_run",  // 87
    "H2_changweapon",  // 88
    "H2_stealthwalk",  // 89
    "H2_walkback",  // 90
    "H2_stealthlkright",  // 91
    "H2_stealthlkleft",  // 92
    "H2_stealthlkaround",  // 93
    "H2_gotorelaxed",  // 94
    "H2_relaxedbreath",  // 95
    "H2_relaxedlkarnd",  // 96
    "H2_relaxedscratch",  // 97
    "H2_relaxedreload",  // 98
    "H2_relaxedarse",  // 99
    "H2_relaxedlkleft",  // 100
    "H2_relaxedlkright",  // 101
    "H2_gotoidle",  // 102
    "H2_celebrate",  // 103
    "H2_airshoot",  // 104
    "H2_pointatbugs",  // 105
    "H2_communicate",  // 106
    "H2_medicheal",  // 107
    "H2_gotopossessed",  // 108
    "H2_possessed",  // 109
    "H2_outofpossessed",  // 110
    "H2_execution",  // 111
    "H2_firerevolver",  // 112
    "H2_knifethrust",  // 113
    "H2_halt",  // 114
    "H2_advance",  // 115
    "H2_slowdown",  // 116
    "H2_liedown",  // 117
    "H2_stealth",  // 118
    "H2_doubletime",  // 119
    "H2_attack",  // 120
    "H2_extendedline",  // 121
    "H2_singlefile",  // 122
    "H2_arrow",  // 123
    "H2_encircle",  // 124
    "H2_circle",  // 125
    "H2_relaxedfixtsuit",  // 126
    "H2_relaxedflexsuit",  // 127
    "H2_bounce_takeoff",  // 128
    "H2_bounce_fly",  // 129
    "H2_bounce_flyhit",  // 130
    "H2_bounce_flybighit",  // 131
    "H2_bounce_falling",  // 132
    "H2_bounce_hitground",  // 133
    "H2_bounce_land",  // 134
    "H2_shuffle",  // 135
    "H2_shuffleL",  // 136
    "H2_shuffleR",  // 137
    "H2_salute",  // 138
    "H2_turrethold",  // 139
    "H3_idle_lkaround",  // 140
    "H3_idle_breath",  // 141
    "H3_idle_lkright",  // 142
    "H3_idle_lkleft",  // 143
    "H3_fire1",  // 144
    "H3_fire2",  // 145
    "H3_bodyhitF",  // 146
    "H3_bodyhitB",  // 147
    "H3_knockedoverB",  // 148
    "H3_knockedoverF",  // 149
    "H3_death1",  // 150
    "H3_death1twitch",  // 151
    "H3_carriedbyhopper",  // 152
    "H3_death2",  // 153
    "H3_death2twitch",  // 154
    "H3_death3",  // 155
    "H3_death3twitch",  // 156
    "H3_run",  // 157
    "H3_changweapon",  // 158
    "H3_stealthwalk",  // 159
    "H3_walkback",  // 160
    "H3_stealthlkright",  // 161
    "H3_stealthlkleft",  // 162
    "H3_stealthlkaround",  // 163
    "H3_gotorelaxed",  // 164
    "H3_relaxedbreath",  // 165
    "H3_relaxedlkarnd",  // 166
    "H3_relaxedscratch",  // 167
    "H3_relaxedreload",  // 168
    "H3_relaxedarse",  // 169
    "H3_relaxedlkleft",  // 170
    "H3_relaxedlkright",  // 171
    "H3_gotoidle",  // 172
    "H3_celebrate",  // 173
    "H3_airshoot",  // 174
    "H3_pointatbugs",  // 175
    "H3_communicate",  // 176
    "H3_medicheal",  // 177
    "H3_gotopossessed",  // 178
    "H3_possessed",  // 179
    "H3_outofpossessed",  // 180
    "H3_execution",  // 181
    "H3_firerevolver",  // 182
    "H3_knifethrust",  // 183
    "H3_halt",  // 184
    "H3_advance",  // 185
    "H3_slowdown",  // 186
    "H3_liedown",  // 187
    "H3_stealth",  // 188
    "H3_doubletime",  // 189
    "H3_attack",  // 190
    "H3_extendedline",  // 191
    "H3_singlefile",  // 192
    "H3_arrow",  // 193
    "H3_encircle",  // 194
    "H3_circle",  // 195
    "H3_relaxedfixtsuit",  // 196
    "H3_relaxedflexsuit",  // 197
    "H3_bounce_takeoff",  // 198
    "H3_bounce_fly",  // 199
    "H3_bounce_flyhit",  // 200
    "H3_bounce_flybighit",  // 201
    "H3_bounce_falling",  // 202
    "H3_bounce_hitground",  // 203
    "H3_bounce_land",  // 204
    "H3_shuffle",  // 205
    "H3_shuffleL",  // 206
    "H3_shuffleR",  // 207
    "H3_salute",  // 208
    "H3_turrethold",  // 209
};
// clang-format on

// Namenslisten der Bug-Klassen (Adresse, Schleifengrenze im Klassencode).
constexpr std::string_view kBrain[] = {  // 0x564998 bis 0x5649c4 (mov esi 0x4403b6)
    "walk",       "wounded",     "death1",         "pickedup", "carried",  "putdown",
    "stationary", "communicate", "aggressivewalk", "death2",   "psyattack"};
constexpr std::string_view kChameleon[] = {  // 0x564b28 bis 0x564b60 (0x4428b0)
    "walk",        "aggressivewalk", "stationary",           "communicate",    "knockedback",
    "death1",      "attackwindup",   "attackloop",           "attackwinddown", "stealthstationary",
    "stealthwalk", "attack2",        "stealththreatdisplay", "stealthtowalk"};
constexpr std::string_view kChariot[] = {  // 0x564bf4 bis 0x564c10 (0x443d91)
    "walk", "aggressivewalk", "knockedback", "wounded", "death1", "communicate", "stationary"};
constexpr std::string_view kCherry[] = {  // 0x564c28 bis 0x564c5c (0x445402)
    "walk",        "aggressivewalk", "stationary", "attack1",     "deathexplosive", "death1", "death2",
    "knockedback", "attack2",        "wounded",    "communicate", "turn",           "spray"};
constexpr std::string_view kConsort[] = {  // 0x564c9c bis 0x564cbc (0x4465da)
    "aggressivewalk", "walk", "attack1", "stationary", "death1", "communicate", "knockedback", "wounded"};
constexpr std::string_view kHopper[] = {  // 0x564cd4 bis 0x564d0c (0x4478ad)
    "walk",      "stationary",    "launch",     "glide",   "flap",        "threatdisplay", "attackdive",
    "airattack", "attacktoglide", "airwounded", "recover", "injuredwalk", "injuredattack", "injureddeath"};
constexpr std::string_view kLarval[] = {  // 0x564db4 bis 0x564dd8 (0x44832d)
    "squirm", "stationary", "attack", "death1", "death2", "death3", "wounded", "knockedback", "communicate"};
constexpr std::string_view kPlasma[] = {  // 0x564e08 bis 0x564e14 (0x448f5b); "die", "explode" dahinter liegen
    "attack", "stationary", "turnleft"};  // außerhalb der Schleife
constexpr std::string_view kRhino[] = {   // 0x564e90 bis 0x564eb4 (0x44a801)
    "walk",        "aggressivewalk", "stationaryalert", "stationary", "communicate",
    "knockedback", "death1",         "wounded",         "attack1"};
constexpr std::string_view kRoyalWarrior[] = {  // 0x564edc bis 0x564f20 (0x44c1d6)
    "walk",        "aggressivewalk", "communicate", "attack1",    "attackpause", "death1",
    "stationary",  "wounded",        "knockedback", "erupt",      "death2",      "attack2",
    "woundedwalk", "death3",         "pounceleap",  "pounceloop", "pounceland"};
constexpr std::string_view kSpitbug[] = {  // 0x564f7c bis 0x564fa4 (0x44cec4)
    "walk",    "aggressivewalk", "attack1",     "death1",     "death2",
    "wounded", "knockedback",    "communicate", "stationary", "jump"};
constexpr std::string_view kTanker[] = {  // 0x564fc4 bis 0x564ff4 (0x44e5fc); "die", "explode" außerhalb
    "erupt",   "attack1",   "wounded",  "death",    "stationary", "headup",
    "attack2", "turnRight", "turnLeft", "headDown", "newwalk",    "walkstart"};
constexpr std::string_view kWarrior[] = {  // 0x565090 bis 0x5650c8 (0x44fd78)
    "walk",    "aggressivewalk", "communicate", "attack1", "attackpause", "death1",      "stationary",
    "wounded", "knockedback",    "erupt",       "death2",  "attack2",     "woundedwalk", "death3"};
constexpr std::string_view kWorker[] = {  // 0x5650e0 bis 0x565114 (0x450ef8)
    "walk", "aggressivewalk", "stationary",  "pickupheavy", "pickuplight", "carrywalk", "carrystationary",
    "drop", "death1",         "knockedback", "communicate", "erupt",       "burrow"};

// Klassen 140 bis 153 (Typkatalog 13 bis 28). Modellpfad: push-Adresse in Klammern. Maßstab beim Laden ist SIZE
// (Einheit +0xa4, Attribut +0x64; belegt am Warrior 0x44fcc0 und Arbeiter, für die übrigen vermutet), bei 0x8c mal 0.4.
// clang-format off
constexpr BugAnimTable kBugTables[] = {
    {140, 0x440190, 0x564998, kBrain, "Export/Pows/brain.pow", 0x564a60,  // Typ 13 (0x440361)
     "Export/Pows/mutantholland.pow", 0x564a40, 14, 0.4f},                 // Typ 14 (0x440388), 0.4 = 0x55c34c
    {141, 0x4427b0, 0x564b28, kChameleon, "Export/Pows/ccham.pow", 0x564bdc, {}, 0, kNoType, 1.0f},  // 0x44281e
    {142, 0x443c90, 0x564bf4, kChariot, "Export/Pows/chariot.pow", 0x564c10, {}, 0, kNoType, 1.0f},  // 0x443cfe
    {143, 0x444bf0, 0x564c28, kCherry, "Export/Pows/cchem.pow", 0x564c84, {}, 0, kNoType, 1.0f},     // 0x44536c
    {144, 0x445dc0, 0x564c9c, kConsort, "Export/Pows/cconm.pow", 0x564cbc, {}, 0, kNoType, 1.0f},    // 0x446547
    {145, 0x446f20, 0x564cd4, kHopper, "Export/Pows/hopper.pow", 0x564d9c, {}, 0, kNoType, 1.0f},    // 0x447828
    {146, 0x44fc80, 0x565090, kWarrior, "Export/Pows/cwarm.pow", 0x5650c8, {}, 0, kNoType, 1.0f},    // 0x44fce5
    {147, 0x450da0, 0x5650e0, kWorker, "Export/Pows/cworkm.pow", 0x565158, {}, 0, kNoType, 1.0f},    // 0x450e62
    {148, 0x44a700, 0x564e90, kRhino, "Export/Pows/crhim.pow", 0x564ec4, {}, 0, kNoType, 1.0f},      // 0x44a76e
    {149, 0x44b840, 0x564edc, kRoyalWarrior, "Export/Pows/crwarm.pow", 0x564f64, {}, 0, kNoType, 1.0f},  // 0x44c143
    {150, 0x44cdc0, 0x564f7c, kSpitbug, "Export/Pows/CspitM.pow", 0x564fac, {}, 0, kNoType, 1.0f},   // 0x44ce31
    {151, 0x44dd00, 0x564fc4, kTanker, "Export/Pows/tanker.pow", 0x56503c, {}, 0, kNoType, 1.0f},    // 0x44e566
    {152, 0x448e60, 0x564e08, kPlasma, "Export/Pows/plasma.pow", 0x564e34, {}, 0, kNoType, 1.0f},    // 0x448ec5
    {153, 0x448230, 0x564db4, kLarval, "Export/Pows/clarvm.pow", 0x564df0, {}, 0, kNoType, 1.0f},    // 0x44829a
};
// clang-format on

// Typen, deren Gruppe immer 0 ist (0x422f10).
constexpr TypeId kGroupZeroTypes[] = {0x5c, 0x5d, 0x62, 0x63, 0x68, 0x69, 0x74, 0x75};

// Tempo der Bewegungsanimation je m/s.
constexpr float kRunSpeedScale = 0.167f;      // 0x55c414
constexpr float kRunSpeedMax = 1.75f;         // 0x55c410
constexpr float kStealthSpeedScale = 0.333f;  // 0x55c40c
constexpr float kStealthSpeedMax = 1.0f;      // 0x55c30c
constexpr float kWarriorWalkScale = 0.1f;     // 0x55c33c (0x4500b7)
constexpr float kWorkerWalkScale = 0.3f;      // 0x55c320 (0x451366)

int index_in(std::span<const std::string_view> names, std::string_view n) {
    for (size_t i = 0; i < names.size(); ++i)
        if (names[i] == n) return static_cast<int>(i);
    return -1;
}

// Erster Name aus candidates, den die Liste hat; -1 ohne.
int first_of(std::span<const std::string_view> names, std::initializer_list<std::string_view> candidates) {
    for (std::string_view c : candidates) {
        const int i = index_in(names, c);
        if (i >= 0) return i;
    }
    return -1;
}

// Tempo der Bewegung: ohne Geschwindigkeit 1.
// ABWEICHUNG: Das Original rechnet das Tempo nur aus der gemessenen Bewegung; steht eine Einheit mit Animation Walk
// still, wäre das Tempo 0. Die Engine spielt sie dann mit Tempo 1 (Werkzeuge und Tests zeigen Gehen ohne Bewegung).
float move_speed(float speed_mps, float scale, float max) {
    if (!(speed_mps > 0.0f)) return 1.0f;
    const float s = speed_mps * scale;
    return s > max ? max : s;
}

}  // namespace

std::span<const std::string_view> soldier_anim_names() {
    return kSoldierNames;
}

std::string_view soldier_anim_name(int group, int slot) {
    if (group < 0 || group >= kSoldierAnimGroups || slot < 0 || slot >= kSoldierAnimsPerGroup) return {};
    return kSoldierNames[static_cast<size_t>(group * kSoldierAnimsPerGroup + slot)];
}

int soldier_anim_group(TypeId holder, const TypeEntry* weapon) {
    for (TypeId t : kGroupZeroTypes)
        if (holder == t) return 0;
    if (!weapon || weapon->mount_bits == 0) return 0;
    int bit = 0;
    while (((weapon->mount_bits >> bit) & 1u) == 0) ++bit;
    return bit < kSoldierAnimGroups ? bit : kSoldierAnimGroups - 1;
}

std::span<const BugAnimTable> bug_anim_tables() {
    return kBugTables;
}

const BugAnimTable* bug_anim_table(int32_t class_id) {
    for (const BugAnimTable& t : kBugTables)
        if (t.class_id == class_id) return &t;
    return nullptr;
}

std::string_view bug_model_path(const BugAnimTable& table, TypeId type) {
    if (!table.model_alt.empty() && type == table.alt_type) return table.model_alt;
    return table.model;
}

AnimChoice soldier_anim(UnitAnim anim, Behaviour behaviour, int group, float speed_mps, const HasAnimationFn& has) {
    group = std::clamp(group, 0, kSoldierAnimGroups - 1);
    // vermutet: Steuerblock +0x64 & 3 == 0 ist der Verhaltensmodus Stealth (unit_ai_init_4299a0 setzt +0x64 = 1).
    const bool stealth = behaviour == Behaviour::Stealth;
    AnimChoice c;
    int slot = kSlotIdleLookAround;
    switch (anim) {
        case UnitAnim::Idle:
            slot = stealth ? kSlotStealthLookAround : kSlotIdleLookAround;  // 0x42164f
            break;
        case UnitAnim::Walk:
        case UnitAnim::Run:
            // RUNNING (0x4216cc): Soldaten haben kein eigenes Gehen; Walk und Run zeigen dieselbe Animation.
            if (stealth) {
                slot = kSlotStealthWalk;
                c.speed = move_speed(speed_mps, kStealthSpeedScale, kStealthSpeedMax);
            } else {
                slot = kSlotRun;
                c.speed = move_speed(speed_mps, kRunSpeedScale, kRunSpeedMax);
            }
            break;
        case UnitAnim::Fire:
            // UPPER_FIRING (0x421ce1): fire1 mit Tempo 0 (0x421d69).
            // ABWEICHUNG: Das Original spielt Ober- und Unterkörper als zwei Kanäle (+0xa4 auf Knotenliste +0xac, +0xa8
            // auf +0xb0); die Engine hat einen Kanal und zeigt den des Oberkörpers für das ganze Modell.
            slot = kSlotFire1;
            c.speed = 0.0f;
            break;
        case UnitAnim::Hit:
            slot = kSlotBodyHitF;  // TAKINGDAMAGE mit +0x54 == 1 (Richtung kennt UnitAnim nicht)
            c.mode = anim::EndMode::Hold;
            break;
        case UnitAnim::Die:
        case UnitAnim::Dead:
            slot = kSlotDeath1;  // DEATH (0x421981)
            c.mode = anim::EndMode::Hold;
            c.start_at_end = anim == UnitAnim::Dead;
            break;
        case UnitAnim::Special:
            slot = kSlotCommunicate;  // COMMUNICATE (0x421a3f), vermutet als Sonderanimation
            break;
        case UnitAnim::Treat:
            slot = kSlotMedicHeal;  // Zustände 0x12 (Reparatur) und 0x13 (Heilen) in 0x4213a0
            break;
    }
    int index = group * kSoldierAnimsPerGroup + slot;
    if (has && !has(kSoldierNames[static_cast<size_t>(index)])) {
        // Ersatz wie table_entry_423010: Platz der Gruppe, dann Gruppe + 26.
        const int first = group * kSoldierAnimsPerGroup + kSlotIdleLookAround;
        const int second = group * kSoldierAnimsPerGroup + kSlotRelaxedLookAround;
        if (has(kSoldierNames[static_cast<size_t>(first)]))
            index = first;
        else if (has(kSoldierNames[static_cast<size_t>(second)]))
            index = second;
    }
    c.index = index;
    c.name = std::string(kSoldierNames[static_cast<size_t>(index)]);
    return c;
}

AnimChoice bug_anim(const BugAnimTable& table, UnitAnim anim, float speed_mps) {
    const std::span<const std::string_view> names = table.names;
    const float walk_scale = table.class_id == 146   ? kWarriorWalkScale
                             : table.class_id == 147 ? kWorkerWalkScale
                                                     : 0.0f;
    AnimChoice c;
    int slot = -1;
    auto idle = [&] { return first_of(names, {"stationary"}); };
    auto walk = [&] { return first_of(names, {"walk", "squirm", "newwalk", "injuredwalk"}); };
    switch (anim) {
        case UnitAnim::Idle:
            slot = idle();  // Warrior 0x4500e3, Arbeiter 0x451392
            break;
        case UnitAnim::Walk:
            slot = walk();  // Warrior 0x450153, Arbeiter 0x4512f5
            // Tempo: Geschwindigkeit · Faktor der Klasse; für die übrigen Klassen nicht gelesen, dort Tempo 1.
            c.speed = walk_scale > 0.0f ? move_speed(speed_mps, walk_scale, 1e30f) : 1.0f;
            break;
        case UnitAnim::Run:
            slot = first_of(names, {"aggressivewalk"});  // Warrior Platz 1 (0x450212)
            if (slot < 0) slot = walk();
            c.speed = walk_scale > 0.0f ? move_speed(speed_mps, walk_scale, 1e30f) : 1.0f;
            break;
        case UnitAnim::Fire:
            // ABWEICHUNG: Der Warrior wählt attack1 oder attack2 per Zufall (0x45030b); die Wahl gehört zur Logik, die
            // Engine zeigt die erste Angriffsanimation.
            slot = first_of(names, {"attack1", "attack", "airattack", "attackloop", "injuredattack", "spray"});
            c.mode = anim::EndMode::Hold;  // Kanalflags 9
            if (slot < 0) {
                // Ersatz: Klassen ohne Angriffsanimation (Arbeiter 0x5650e0) stehen beim Feuern (vermutet; ihr
                // Klassencode greift nicht an).
                slot = idle();
                c.mode = anim::EndMode::Loop;
            }
            break;
        case UnitAnim::Hit:
            slot = first_of(names, {"knockedback", "wounded", "airwounded"});  // Warrior Platz 8 (0x174)
            c.mode = anim::EndMode::Hold;
            break;
        case UnitAnim::Die:
        case UnitAnim::Dead:
            // ABWEICHUNG: Der Warrior wählt death1, death2 oder death3 per Zufall (0x45062f); die Engine zeigt death1.
            slot = first_of(names, {"death1", "death", "injureddeath", "deathexplosive"});
            c.mode = anim::EndMode::Hold;  // Kanalflags 9 (Warrior 0x45062f, Arbeiter 0x45177d)
            c.start_at_end = anim == UnitAnim::Dead;
            break;
        case UnitAnim::Treat:  // nur Soldaten
        case UnitAnim::Special:
            slot = first_of(names, {"communicate", "erupt"});
            c.mode = anim::EndMode::Hold;
            break;
    }
    if (slot < 0) slot = idle();
    if (slot >= 0) {
        c.index = slot;
        c.name = std::string(names[static_cast<size_t>(slot)]);
    }
    return c;
}

AnimChoice object_anim(UnitAnim anim) {
    // Neues Objekt: Animation 0 zur Zeit 0 (0x5400b0). Vermutet: Sonderanimation spielt Animation 0 einmal (Käfig
    // "open", Wanzenloch "bugholeopen", Klappziel "up"), Tod Animation 1 einmal (Klappziel "down", Käfig "close"; der
    // Zeichner nimmt 0, wenn das Modell nur eine hat). Im Original startet sie der Klassen- bzw. Skriptcode.
    AnimChoice c;
    c.model_index = 0;
    c.index = 0;
    switch (anim) {
        case UnitAnim::Special:
            c.mode = anim::EndMode::Hold;
            break;
        case UnitAnim::Die:
        case UnitAnim::Dead:
            c.model_index = 1;
            c.index = 1;
            c.mode = anim::EndMode::Hold;
            c.start_at_end = anim == UnitAnim::Dead;
            break;
        default:
            c.speed = 0.0f;
            break;
    }
    return c;
}

AnimClass anim_class(UnitKind kind) {
    switch (kind) {
        case UnitKind::Soldier:
            return AnimClass::Soldier;
        case UnitKind::Bug:
            return AnimClass::Bug;
        default:
            return AnimClass::Object;
    }
}

std::string_view unit_anim_name(UnitAnim anim) {
    switch (anim) {
        case UnitAnim::Idle:
            return "Idle";
        case UnitAnim::Walk:
            return "Walk";
        case UnitAnim::Run:
            return "Run";
        case UnitAnim::Fire:
            return "Fire";
        case UnitAnim::Hit:
            return "Hit";
        case UnitAnim::Die:
            return "Die";
        case UnitAnim::Dead:
            return "Dead";
        case UnitAnim::Special:
            return "Special";
        case UnitAnim::Treat:
            return "Treat";
    }
    return "?";
}

// ---------------------------------------------------------------- Strukturen (Paket w7-strukturen)
//
// Exe-Tabellen (architektur.md 15), Nvidia-Stand, Basis 0x400000. Je Modell: Zeichenkette (Adresse) und der Befehl im
// Klassencode, der sie an file_load_dispatch_wrapper_545d20 gibt (push imm32 0x68 bzw. mov esi, imm32 0xbe; Datentest
// prüft beide Bytes). Klassenfunktionen aus der Klassentabelle (fn_499db0 bzw. die Registrierfunktionen danach).

namespace {

// Munitionslager, Klasse 0xbe, entry_be_message_46d730: Maßstab 1.0 (push 0x3f800000 vor dem Aufruf bei 0x46d7de).
constexpr ModelRef kAmmoDump[] = {{"Export/Pows/ammo_drop.pow", 0x5655e4, 0x46d7de}};
// Klappziele, Klasse 0xf7, fn_473b10 Nachricht 1: Typ - 0x2a: 0 blau, 1 grün, sonst rot (rep movsd aus 0x565a94,
// 0x565ab0, 0x565acc), Maßstab 1.0 (push 0x3f800000); zerstört mitarg_damaged_effect_create_474480 ebenso nach Typ.
constexpr ModelRef kPopBlue[] = {{"Export/Pows/mitargblue.pow", 0x565a94, 0x473ca3}};
constexpr ModelRef kPopGreen[] = {{"Export/Pows/mitarggreen.pow", 0x565ab0, 0x473c91}};
constexpr ModelRef kPopRed[] = {{"Export/Pows/mitargred.pow", 0x565acc, 0x473c78}};
// Klasse 0xbc, entry_bc_message_472440, Fall Typ - 0x33 (Sprungtabelle 0x473708). Maßstab: Steuerdaten +0x20 =
// Beschreibung +0x38 (0 wird 100) · 0.01 (0x55c370), also 1.0 ohne Angabe; Felsen mal 1.4 (0x55c5f0), Trümmer mal 2;
// Fahrzeuge SIZE (Einheit +0xa4). Varianten per rand(): Felsen rand() % 3, Trümmer und Pilze rand() % 2, abgestellte
// Fahrzeuge rand() % 5 (genvehicle5 zusätzlich mal +0x20).
constexpr ModelRef kRocks[] = {{"Export/Pows/rock01.pow", 0x565a1c, 0x4725ae},
                               {"Export/Pows/rock02.pow", 0x565a34, 0x472598},
                               {"Export/Pows/rock03.pow", 0x565a4c, 0x472582}};
constexpr ModelRef kPlasmaGibs[] = {{"Export/Pows/plasmachunk.pow", 0x5659e4, 0x4728da},
                                    {"Export/Pows/plasmashell.pow", 0x565a00, 0x472603}};
constexpr ModelRef kTankerGib[] = {{"Export/Pows/tankerchunk.pow", 0x5659c8, 0x472900}};
constexpr ModelRef kVehicles[] = {{"Export/Pows/genvehicle1.pow", 0x5659ac, 0x472937},
                                  {"Export/Pows/genvehicle2.pow", 0x565990, 0x4729a5},
                                  {"Export/Pows/genvehicle3.pow", 0x565974, 0x4729c0},
                                  {"Export/Pows/genvehicle4.pow", 0x565958, 0x4729de},
                                  {"Export/Pows/genvehicle5.pow", 0x56593c, 0x472a02}};
constexpr ModelRef kConstruct[] = {{"Export/Pows/constructveh.pdo", 0x56591c, 0x472a1e}};
constexpr ModelRef kFarm[] = {{"Export/Pows/farmachine.pdo", 0x565900, 0x472a94}};
constexpr ModelRef kDrum[] = {{"Export/Pows/drumsingle.pow", 0x5658e4, 0x472b08}};
constexpr ModelRef kDrumGroup[] = {{"Export/Pows/drumcluster.pow", 0x5658c8, 0x472b32}};
constexpr ModelRef kFung[] = {{"Export/Pows/mushroom1.pow", 0x565890, 0x472ba2},
                              {"Export/Pows/mushroom2.pow", 0x5658ac, 0x472b8c}};
// Geschütze, Klasse 0xf0, fn_4759f0: Twin50 Maßstab 1.0 (push 0x3f800000), Twin80 Kanzel und Rohre je 4.0 (push
// 0x40800000) an derselben Lage. Mit Kartenobjekt z + 0.84 (Twin50, 0x55c748) bzw. + 1.2 (0x55c398), sonst
// z + 2.0 (0x55c358) mit Drehung (0, 0, -1, 0); die Einheiten der Engine stehen an Kartenobjekten (Merkmal).
constexpr ModelRef kTwin50[] = {{"Export/Pows/Twin50.pow", 0x565e48, 0x475c13}};
constexpr ModelRef kTwin80[] = {{"Export/Pows/twin80canopy.pow", 0x565e18, 0x475dd1}};
constexpr ModelRef kTwin80Parts[] = {{"Export/Pows/twin80leftgun.pow", 0x565df8, 0x475e64},
                                     {"Export/Pows/twin80rightgun.pow", 0x565dd8, 0x475ef0}};
// Transporter, Klasse 0xd7, entry_d7_message_478510: Maßstab 1.2 (push 0x3f99999a vor 0x47860f).
constexpr ModelRef kTransport[] = {{"Export/Pows/MiTransport.pow", 0x565e78, 0x47860f}};

constexpr ModelRef kNoRef{};

// Typ, Klasse, Klassenfunktion, Modelle, Teile, zerstört, Maßstab, SIZE, z-Versatz, Drehung, Animation.
// clang-format off
constexpr StructureModel kStructures[] = {
    {29, 0xbe, 0x46d730, kAmmoDump, {}, kNoRef, 1.0f, false, 0.0f, StructureRotation::UnitYaw,
     StructureAnims::OpenClose},
    {42, 0xf7, 0x473b10, kPopBlue, {}, {"Export/Pows/mitargbluedamaged.pow", 0x565ae8, 0x4744cc}, 1.0f, false, 0.0f,
     StructureRotation::UnitYaw, StructureAnims::PopTarget},
    {43, 0xf7, 0x473b10, kPopGreen, {}, {"Export/Pows/mitarggreendamaged.pow", 0x565b0c, 0x4744b7}, 1.0f, false, 0.0f,
     StructureRotation::UnitYaw, StructureAnims::PopTarget},
    {44, 0xf7, 0x473b10, kPopRed, {}, {"Export/Pows/mitargreddamaged.pow", 0x565b30, 0x4744a3}, 1.0f, false, 0.0f,
     StructureRotation::UnitYaw, StructureAnims::PopTarget},
    {51, 0xbc, 0x472440, kRocks, {}, kNoRef, 1.4f, false, 0.0f, StructureRotation::None, StructureAnims::Still},
    {52, 0xbc, 0x472440, kPlasmaGibs, {}, kNoRef, 2.0f, false, 0.0f, StructureRotation::None, StructureAnims::Still},
    {53, 0xbc, 0x472440, kTankerGib, {}, kNoRef, 2.0f, false, 0.0f, StructureRotation::None, StructureAnims::Still},
    {54, 0xbc, 0x472440, kVehicles, {}, kNoRef, 1.0f, true, 0.0f, StructureRotation::UnitYaw, StructureAnims::Still},
    {55, 0xbc, 0x472440, kConstruct, {}, kNoRef, 1.0f, true, 0.0f, StructureRotation::UnitYaw, StructureAnims::Still},
    {56, 0xbc, 0x472440, kFarm, {}, kNoRef, 1.0f, true, 0.0f, StructureRotation::UnitYaw, StructureAnims::Still},
    {57, 0xbc, 0x472440, kDrum, {}, kNoRef, 1.0f, false, 0.0f, StructureRotation::None, StructureAnims::Still},
    {58, 0xbc, 0x472440, kDrumGroup, {}, kNoRef, 1.0f, false, 0.0f, StructureRotation::UnitYaw,
     StructureAnims::Still},
    {59, 0xbc, 0x472440, kFung, {}, kNoRef, 1.0f, false, 0.0f, StructureRotation::UnitYaw, StructureAnims::Still},
    {198, 0xf0, 0x4759f0, kTwin50, {}, kNoRef, 1.0f, false, 0.84000003f, StructureRotation::UnitYaw, StructureAnims::Still},
    {199, 0xf0, 0x4759f0, kTwin80, kTwin80Parts, kNoRef, 4.0f, false, 1.2f, StructureRotation::UnitYaw,
     StructureAnims::Still},
    {201, 0xd7, 0x478510, kTransport, {}, kNoRef, 1.2f, false, 0.0f, StructureRotation::UnitYaw,
     StructureAnims::Still},
};
// clang-format on

// Typen ohne eigenes Modell. Klasse 0xeb (entry_eb_message_494d30, Nachricht 1 bei 0x494e46): sucht die nächste
// Karteninstanz mit dem Klassennamen aus 0x58d190 bzw. 0x58d4e8 (obj_nearest_by_name1c_c8_54ab50) und löscht deren
// Bit 0x4 (sichtbar); ein eigenes Objekt legt sie nicht an. Teleporter (Klasse 0xc2): teleporter_init_475370 setzt
// am Effekt +0xc |= 0x200 und 0x40; das Tor ist ein Kartenobjekt ("TelePort Gate"). fn_540eb0 kehrt bei Bit
// 0x40 sofort zurück (verborgen).
constexpr StructureWithoutModel kWithoutModel[] = {
    {30, 0xeb, 0x494d30, NoModelReason::MapObject, 0x494e46, "Snow Mound", ""},
    {31, 0xeb, 0x494d30, NoModelReason::MapObject, 0x494e46, "Barrel", "Barrel_Destroyed"},
    {33, 0xeb, 0x494d30, NoModelReason::MapObject, 0x494e46, "Egg Fall", "Egg Fall Destroyed"},
    {34, 0xb5, 0x439d20, NoModelReason::BugholeState, 0x43c3a0, "", ""},
    {63, 0xc2, 0x4748f0, NoModelReason::HiddenEffect, 0x475370, "", ""},
    {65, 0xbf, 0x471d50, NoModelReason::HiddenPlaceholder, 0x471f67, "", ""},
    {66, 0xeb, 0x494d30, NoModelReason::MapObject, 0x494e46, "Bridge", "Bridge Damaged"},
    {67, 0xeb, 0x494d30, NoModelReason::MapObject, 0x494e46, "Bridge", "Bridge Damaged"},
    {68, 0xeb, 0x494d30, NoModelReason::MapObject, 0x494e46, "Bridge", "Bridge Damaged"},
    {69, 0xeb, 0x494d30, NoModelReason::MapObject, 0x494e46, "FORT WALL", "FORT WALL DESTROYED"},
    {70, 0xeb, 0x494d30, NoModelReason::MapObject, 0x494e46, "Hand", "Hand Damaged"},
    {71, 0xeb, 0x494d30, NoModelReason::MapObject, 0x494e46, "GeoThermalGenerator", ""},
};

// Wanzenloch-Modelle, fn_43c3a0: Bits 0x2000000 Käfig, 0x4000000 Hopper-Käfig, 0x8000000 Trainingskäfig, 0x10000000
// Königin (Maßstab mal 2.5, 0x55c514), sonst dynamisches Loch.
constexpr BugholeModel kBugholes[] = {
    {BugholeShape::Dynamic, {"Export/Pows/dynamicbughole.pow", 0x56445c, 0x43c731}, 1.0f},
    {BugholeShape::Cage, {"Export/Pows/c2m7bugcage.pdo", 0x5644e0, 0x43c658}, 1.0f},
    {BugholeShape::HopperCage, {"Export/Pows/c2m7hoppercage.pdo", 0x5644c0, 0x43c681}, 1.0f},
    {BugholeShape::TrainingCage, {"Export/Pows/c1m1_simbughole.pdo", 0x5644a0, 0x43c6aa}, 1.0f},
    {BugholeShape::Queen, {"Export/Pows/c3m5queenbughole.pdo", 0x56447c, 0x43c6dc}, 2.5f},
};

constexpr std::string_view kPopTraceNames[] = {"up", "Down", "up", "down"};
constexpr std::string_view kBugholeTraceNames[] = {"bugholeopen", "close"};
constexpr std::string_view kOpenCloseTraceNames[] = {"open", "close"};
constexpr std::string_view kWoundTraceNames[] = {"wounded", "helpMe", "getup", "pullrope"};

// Figuren, Klassen 0xe7 (entry_e7_message_50a5c0), 0xe6 und 0xe8 (fn_5065e0, fn_506ad0; als Klassenfunktion vermutet).
constexpr ModelRef kPeatree{"Export/Pows/Sgt_Peatree.POW", 0x589460, 0x50a63d};
constexpr ModelRef kSchmidt{"Export/Pows/Col_schimdt.pow", 0x588a48, 0x50665d};
constexpr ModelRef kVolunteer{"Export/Pows/CondemnedTrooper.pow", 0x588b38, 0x506b4d};

// wounded_pow_load_42bef0 (0x42bf1c..0x42bf4e).
constexpr ModelRef kWoundedCap{"Export/Pows/TCapMaMWounded.pow", 0x56334c, 0x42bf4e};
constexpr ModelRef kWoundedMedic{"Export/Pows/TMedicMaMWounded.pow", 0x56336c, 0x42bf35};
constexpr ModelRef kWoundedCapFem{"Export/Pows/TCapFeMWounded.pow", 0x563390, 0x42bf1c};

// Leveltabelle 0x596478, Felder +0x04 (Name) und +0x28..+0x30.
constexpr LevelLight kLevelLights[] = {
    {"C1M1A", {0.0f, 0.0f, 0.0f}},          // 0
    {"C1M1D", {0.0f, 0.0f, 0.0f}},          // 1
    {"C1M1B", {0.0f, 0.0f, 0.0f}},          // 2
    {"C1M1C", {0.0f, 0.0f, 0.0f}},          // 3
    {"C1M2", {-28.0f, -34.0f, -129.0f}},    // 4
    {"C1M3", {-28.0f, -34.0f, -129.0f}},    // 5
    {"C1M4", {-133.0f, -99.0f, -111.0f}},   // 6
    {"C1M5", {-94.0f, -95.0f, -99.0f}},     // 7
    {"C1M6", {-63.0f, -59.0f, -64.0f}},     // 8
    {"C1M7", {36.0f, 7.0f, -5.0f}},         // 9
    {"C2M1", {-44.0f, -52.0f, -36.0f}},     // 10
    {"C2M2", {-54.0f, -37.0f, -21.0f}},     // 11
    {"C2M3", {-46.0f, -66.0f, -142.0f}},    // 12
    {"C2M4", {-66.0f, -77.0f, -89.0f}},     // 13
    {"C2M5", {-20.0f, -19.0f, -24.0f}},     // 14
    {"C2M6", {-10.0f, -31.0f, -42.0f}},     // 15
    {"C2M7", {-90.0f, -78.0f, -78.0f}},     // 16
    {"C3M1", {-11.0f, -25.0f, -20.0f}},     // 17
    {"C3M2", {-13.0f, -9.0f, -10.0f}},      // 18
    {"C3M3", {-33.0f, -46.0f, -72.0f}},     // 19
    {"C3M4", {-68.0f, -87.0f, -117.0f}},    // 20
    {"C3M5", {-55.0f, -70.0f, -53.0f}},     // 21
    {"C3M6", {-65.0f, -72.0f, -82.0f}},     // 22
    {"C3M7", {-24.0f, -54.0f, -26.0f}},     // 23
    {"ENDGAME", {-65.0f, -72.0f, -82.0f}},  // 24
};

constexpr float kTargetCentre = 120.0f;       // 0x55c51c
constexpr float kTargetContrast = 0.627451f;  // 0x55ca18 (160 / 255)

bool iequal(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        char x = a[i], y = b[i];
        if (x >= 'A' && x <= 'Z') x = static_cast<char>(x - 'A' + 'a');
        if (y >= 'A' && y <= 'Z') y = static_cast<char>(y - 'A' + 'a');
        if (x != y) return false;
    }
    return true;
}

// Dateiname ohne Ordner und Endung.
std::string_view key_of(std::string_view path) {
    const size_t slash = path.find_last_of("/\\");
    std::string_view n = slash == std::string_view::npos ? path : path.substr(slash + 1);
    const size_t dot = n.rfind('.');
    return dot == std::string_view::npos ? n : n.substr(0, dot);
}

// Kanal wie object_sample_rgb_4970c0: unter 0 oder NaN 0 (FCOMP/TEST AH,0x41), ab 255 255.0.
float clamp_channel(float v) {
    if (!(v > 0.0f)) return 0.0f;
    return v >= 255.0f ? 255.0f : v;
}

AnimChoice named(std::string_view name, float speed, anim::EndMode mode) {
    AnimChoice c;
    c.name = std::string(name);
    c.speed = speed;
    c.mode = mode;
    c.index = 0;
    return c;
}

}  // namespace

std::span<const StructureModel> structure_models() {
    return kStructures;
}

const StructureModel* structure_model(TypeId type) {
    for (const StructureModel& s : kStructures)
        if (s.type == type) return &s;
    return nullptr;
}

std::string_view no_model_reason_name(NoModelReason reason) {
    switch (reason) {
        case NoModelReason::MapObject:
            return "kartenobjekt";
        case NoModelReason::HiddenPlaceholder:
            return "verborgener_platzhalter";
        case NoModelReason::HiddenEffect:
            return "verborgener_effekt";
        case NoModelReason::BugholeState:
            return "wanzenloch_zustand";
    }
    return "?";
}

std::span<const StructureWithoutModel> structures_without_model() {
    return kWithoutModel;
}

const StructureWithoutModel* structure_without_model(TypeId type) {
    for (const StructureWithoutModel& s : kWithoutModel)
        if (s.type == type) return &s;
    return nullptr;
}

std::span<const BugholeModel> bughole_models() {
    return kBugholes;
}

const BugholeModel& bughole_model(BugholeShape shape) {
    for (const BugholeModel& b : kBugholes)
        if (b.shape == shape) return b;
    return kBugholes[0];
}

std::string_view bughole_shape_name(BugholeShape shape) {
    switch (shape) {
        case BugholeShape::Dynamic:
            return "dynamisch";
        case BugholeShape::Cage:
            return "käfig";
        case BugholeShape::HopperCage:
            return "hopper_käfig";
        case BugholeShape::TrainingCage:
            return "trainingskäfig";
        case BugholeShape::Queen:
            return "königin";
    }
    return "?";
}

std::string_view bughole_phase_name(BugholePhase phase) {
    switch (phase) {
        case BugholePhase::None:
            return "ohne";
        case BugholePhase::Closed:
            return "zu";
        case BugholePhase::Erupting:
            return "bricht_aus";
        case BugholePhase::Open:
            return "offen";
    }
    return "?";
}

TraceNames pop_target_traces() {
    return {0x565a64, kPopTraceNames};
}
TraceNames bughole_traces() {
    return {0x563b38, kBugholeTraceNames};
}
TraceNames open_close_traces() {
    return {0x565590, kOpenCloseTraceNames};
}
TraceNames cage_traces() {
    return {0x57a9b0, kOpenCloseTraceNames};
}
TraceNames wound_traces() {
    return {0x5613a8, kWoundTraceNames};
}

StructureAnims model_anim_rule(std::string_view model_path) {
    const std::string_view key = key_of(model_path);
    if (key.empty()) return StructureAnims::None;
    if (iequal(key, key_of(kBugCageModel.path))) return StructureAnims::Cage;
    for (const BugholeModel& b : kBugholes)
        if (iequal(key, key_of(b.model.path))) return StructureAnims::Bughole;
    for (const StructureModel& s : kStructures) {
        for (const ModelRef& m : s.models)
            if (iequal(key, key_of(m.path))) return s.anims;
        if (!s.damaged.path.empty() && iequal(key, key_of(s.damaged.path))) return s.anims;
    }
    return StructureAnims::None;
}

AnimChoice structure_anim(StructureAnims rule, UnitAnim anim, bool scripted, bool damaged) {
    using anim::EndMode;
    const bool dying = anim == UnitAnim::Die || anim == UnitAnim::Dead;
    switch (rule) {
        case StructureAnims::None:
            return object_anim(anim);
        case StructureAnims::Still: {
            // 0x5400b0: Animation 0 auf Bild 0; kein Klassencode startet eine Spur.
            AnimChoice c;
            c.model_index = 0;
            c.index = 0;
            c.speed = 0.0f;
            return c;
        }
        case StructureAnims::OpenClose:
            // entry_be_message_46d730: Spur 0 der Liste ("open") auf Bild 0, Kanalflags 1, Tempo 0. Weitere Zustände
            // sind nicht gelesen.
            return named(kOpenCloseTraceNames[0], 0.0f, EndMode::Hold);
        case StructureAnims::PopTarget:
            if (damaged || dying) {
                // 0x47415a: zerstörte Fassung, Spur +0x58 ("Down", 0x565a68) auf Bild 0, Kanalflags 9, Tempo 0.
                return named(kPopTraceNames[1], 0.0f, EndMode::Hold);
            }
            // WeaponSystem::set_raised (game/weapons.cpp): Idle = aufgeklappt, Special = abgeklappt.
            // flag_toggle_4739f0: auf Spur +0x0c ("up"), ab Spur +0x10 ("down"), je Kanalflags 9, Tempo 1.0, ab Bild 0.
            // Beim Anlegen (fn_473b10 Nachricht 1) läuft "down" ab Bild 0; das setzt in der Engine WeaponSystem in
            // seinem ersten Tick (Special). Idle heißt darum immer "up", auch ohne vorigen Wunsch (ein Aufklappen
            // gleich nach Create, Brücke mit Tick 0, ließe anim_since_tick sonst auf 0).
            if (anim == UnitAnim::Idle) return named(kPopTraceNames[2], 1.0f, EndMode::Hold);
            return named(kPopTraceNames[3], 1.0f, EndMode::Hold);
        case StructureAnims::Cage:
            // c1m1a_create_bugcage_4e84e0: "open" auf Bild 0, Tempo 0 (zu). c1m1a_open_bug_cage_4e8610: "open" ab Bild
            // 0 mit Kanalflags 9 und Tempo 1 (spw_reset_entries). c1m1a_close_bug_cage_4e8a90: ebenso "close". Brücke
            // der Integration (app/mission_systems.cpp): cage_open setzt Special, cage_close Idle.
            if (anim == UnitAnim::Special) return named(kOpenCloseTraceNames[0], 1.0f, EndMode::Hold);
            if (anim == UnitAnim::Idle && scripted) return named(kOpenCloseTraceNames[1], 1.0f, EndMode::Hold);
            return named(kOpenCloseTraceNames[0], 0.0f, EndMode::Hold);
        case StructureAnims::Bughole:
            return bughole_anim(anim == UnitAnim::Special ? BugholePhase::Erupting : BugholePhase::Closed);
    }
    return object_anim(anim);
}

std::string_view structure_anims_name(StructureAnims rule) {
    switch (rule) {
        case StructureAnims::None:
            return "-";
        case StructureAnims::Still:
            return "still";
        case StructureAnims::OpenClose:
            return "lager";
        case StructureAnims::PopTarget:
            return "klappziel";
        case StructureAnims::Cage:
            return "käfig";
        case StructureAnims::Bughole:
            return "wanzenloch";
    }
    return "?";
}

AnimChoice bughole_anim(BugholePhase phase) {
    using anim::EndMode;
    switch (phase) {
        case BugholePhase::Erupting:
            return named(kBugholeTraceNames[0], kBugholeEruptSpeed, EndMode::Hold);  // erupt_start_43afc0 Zustand 1
        case BugholePhase::Open:
            return named(kBugholeTraceNames[1], 0.0f, EndMode::Hold);  // erupt_start_43afc0 mit a3 != 0
        case BugholePhase::None:
        case BugholePhase::Closed:
            break;
    }
    return named(kBugholeTraceNames[0], 0.0f, EndMode::Hold);  // entries_reset_if_flags_43cfe0
}

ModelRef figure_model(TypeId type) {
    switch (type) {
        case 129:
            return kPeatree;
        case 130:
            return kSchmidt;
        case 131:
            return kVolunteer;
        default:
            return {};
    }
}

ModelRef wounded_model(TypeId type) {
    // wounded_pow_load_42bef0: Typ (+0x1c) vorzeichenlos verglichen: < 0x78 Hauptmann, <= 0x79 Sanitäter, == 0x7b
    // Hauptmann weiblich.
    const uint32_t k = static_cast<uint32_t>(type);
    if (k < 0x78) return kWoundedCap;
    if (k <= 0x79) return kWoundedMedic;
    if (k == 0x7b) return kWoundedCapFem;
    return kWoundedCap;
}

std::span<const LevelLight> level_lights() {
    return kLevelLights;
}

const LevelLight* level_light(std::string_view level) {
    for (const LevelLight& l : kLevelLights)
        if (iequal(l.level, level)) return &l;
    return nullptr;
}

vec3 map_light_sample(uint32_t ground_argb, vec3 offset) {
    const float r = static_cast<float>((ground_argb >> 16) & 0xff);
    const float g = static_cast<float>((ground_argb >> 8) & 0xff);
    const float b = static_cast<float>(ground_argb & 0xff);
    return {clamp_channel(r + offset.x), clamp_channel(g + offset.y), clamp_channel(b + offset.z)};
}

vec3 map_light_target(uint32_t ground_argb, vec3 offset) {
    const vec3 c = map_light_sample(ground_argb, offset);
    return {(c.x - kTargetCentre) * kTargetContrast + kTargetCentre,
            (c.y - kTargetCentre) * kTargetContrast + kTargetCentre,
            (c.z - kTargetCentre) * kTargetContrast + kTargetCentre};
}

vec3 map_light_approach(vec3 current, vec3 target, float step) {
    const vec3 d = target - current;
    const float m = std::max(std::fabs(d.x), std::max(std::fabs(d.y), std::fabs(d.z)));
    if (!(m > step)) return target;
    const float k = step / m;
    return {clamp_channel(current.x + d.x * k), clamp_channel(current.y + d.y * k), clamp_channel(current.z + d.z * k)};
}

}  // namespace restta::game::units

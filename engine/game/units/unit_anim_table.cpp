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
constexpr std::string_view kChameleon[] = {
    // 0x564b28 bis 0x564b60 (0x4428b0)
    "walk",        "aggressivewalk", "stationary",           "communicate",    "knockedback",
    "death1",      "attackwindup",   "attackloop",           "attackwinddown", "stealthstationary",
    "stealthwalk", "attack2",        "stealththreatdisplay", "stealthtowalk"};
constexpr std::string_view kChariot[] = {
    // 0x564bf4 bis 0x564c10 (0x443d91)
    "walk", "aggressivewalk", "knockedback", "wounded", "death1", "communicate", "stationary"};
constexpr std::string_view kCherry[] = {  // 0x564c28 bis 0x564c5c (0x445402)
    "walk",        "aggressivewalk", "stationary", "attack1",     "deathexplosive", "death1", "death2",
    "knockedback", "attack2",        "wounded",    "communicate", "turn",           "spray"};
constexpr std::string_view kConsort[] = {
    // 0x564c9c bis 0x564cbc (0x4465da)
    "aggressivewalk", "walk", "attack1", "stationary", "death1", "communicate", "knockedback", "wounded"};
constexpr std::string_view kHopper[] = {  // 0x564cd4 bis 0x564d0c (0x4478ad)
    "walk",      "stationary",    "launch",     "glide",   "flap",        "threatdisplay", "attackdive",
    "airattack", "attacktoglide", "airwounded", "recover", "injuredwalk", "injuredattack", "injureddeath"};
constexpr std::string_view kLarval[] = {
    // 0x564db4 bis 0x564dd8 (0x44832d)
    "squirm", "stationary", "attack", "death1", "death2", "death3", "wounded", "knockedback", "communicate"};
constexpr std::string_view kPlasma[] = {  // 0x564e08 bis 0x564e14 (0x448f5b); "die", "explode" dahinter liegen
    "attack", "stationary", "turnleft"};  // außerhalb der Schleife
constexpr std::string_view kRhino[] = {   // 0x564e90 bis 0x564eb4 (0x44a801)
    "walk",        "aggressivewalk", "stationaryalert", "stationary", "communicate",
    "knockedback", "death1",         "wounded",         "attack1"};
constexpr std::string_view kRoyalWarrior[] = {
    // 0x564edc bis 0x564f20 (0x44c1d6)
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
    // Drawn in the size of the original, but it still stops shots with the body of the full SIZE the recorded routes
    // were made with.
    {151, 0x44dd00, 0x564fc4, kTanker, "Export/Pows/tanker.pow", 0x56503c, {}, 0, kNoType, 0.2f,     // 0x44e566, 0.2 = 0x55c32c
     "Export/Pows/tankerexplode.pow", 5.0f},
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
    for (const std::string_view c : candidates) {
        const int i = index_in(names, c);
        if (i >= 0) return i;
    }
    return -1;
}

// Index der Namensliste für Gruppe und Versatz; fehlt die Animation im Modell, Ersatz wie table_entry_423010: Platz
// der Gruppe, dann Gruppe + 26.
int soldier_index(int group, int slot, const HasAnimationFn& has) {
    const int index = group * kSoldierAnimsPerGroup + slot;
    if (!has || has(kSoldierNames[static_cast<size_t>(index)])) return index;
    const int first = group * kSoldierAnimsPerGroup + kSlotIdleLookAround;
    const int second = group * kSoldierAnimsPerGroup + kSlotRelaxedLookAround;
    if (has(kSoldierNames[static_cast<size_t>(first)])) return first;
    if (has(kSoldierNames[static_cast<size_t>(second)])) return second;
    return index;
}

// Tempo der Bewegung: ohne Geschwindigkeit 1.
// ABWEICHUNG: Das Original rechnet das Tempo nur aus der gemessenen Bewegung; steht eine Einheit mit Animation Walk
// still, wäre das Tempo 0. Die Engine spielt sie dann mit Tempo 1 (Werkzeuge und Tests zeigen Gehen ohne Bewegung).
float move_speed(float speed_mps, float scale, float max) {
    if (!(speed_mps > 0.0f)) return 1.0f;
    const float s = speed_mps * scale;
    return s > max ? max : s;
}

// Flight of the hopper (action_to_anim_index_446cf0).
std::string_view flight_clip(UnitAnim anim) {
    switch (anim) {
        case UnitAnim::Launch:
            return "launch";
        case UnitAnim::Flap:
            return "flap";
        case UnitAnim::Glide:
            return "glide";
        case UnitAnim::Dive:
            return "attackdive";
        case UnitAnim::Strike:
            return "airattack";
        case UnitAnim::Leap:
            return "pounceleap";
        case UnitAnim::LeapLoop:
            return "pounceloop";
        case UnitAnim::LeapLand:
            return "pounceland";
        default:
            return "airwounded";  // Fall
    }
}

// A model without the clip shows its standing one.
AnimChoice flight_anim(std::span<const std::string_view> names, UnitAnim anim) {
    AnimChoice c;
    if (anim == UnitAnim::Launch || anim == UnitAnim::Strike || anim == UnitAnim::Fall || anim == UnitAnim::Leap ||
        anim == UnitAnim::LeapLand)
        c.mode = anim::EndMode::Hold;
    int slot = first_of(names, {flight_clip(anim)});
    if (slot < 0) slot = first_of(names, {"stationary"});
    if (slot >= 0) {
        c.index = slot;
        c.name = std::string(names[static_cast<size_t>(slot)]);
    }
    return c;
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
    for (const TypeId t : kGroupZeroTypes)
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

namespace {

// The poses of a Twin50 gunner and of a possessed soldier (state 0xf); the clips of bugs keep him idle.
int pose_slot(UnitAnim anim) {
    switch (anim) {
        case UnitAnim::TurretHold:
            return kSlotTurretHold;
        case UnitAnim::ShuffleLeft:
            return kSlotShuffleL;
        case UnitAnim::ShuffleRight:
            return kSlotShuffleR;
        case UnitAnim::GotoPossessed:
            return kSlotGotoPossessed;
        case UnitAnim::Possessed:
            return kSlotPossessed;
        case UnitAnim::OutOfPossessed:
            return kSlotOutOfPossessed;
        default:
            return kSlotIdleLookAround;
    }
}

}  // namespace

AnimChoice soldier_anim(const SoldierAnimQuery& q, const HasAnimationFn& has) {
    const UnitAnim anim = q.anim;
    const float speed_mps = q.speed_mps;
    // vermutet: Steuerblock +0x64 & 3 == 0 ist der Verhaltensmodus Stealth (unit_ai_init_4299a0 setzt +0x64 = 1).
    const bool stealth = q.behaviour == Behaviour::Stealth;
    AnimChoice c;
    int slot = kSlotIdleLookAround;
    switch (anim) {
        case UnitAnim::Idle:
            slot = stealth ? kSlotStealthLookAround : kSlotIdleLookAround;  // 0x42164f
            break;
        case UnitAnim::Walk:
        case UnitAnim::Run:
            // RUNNING (0x4216cc): Soldaten haben kein eigenes Gehen; Walk und Run zeigen dieselbe Animation.
            slot = stealth ? kSlotStealthWalk : kSlotRun;
            c.speed = stealth ? move_speed(speed_mps, kStealthSpeedScale, kStealthSpeedMax)
                              : move_speed(speed_mps, kRunSpeedScale, kRunSpeedMax);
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
        default:  // turret, possessed, the air clips of bugs
            slot = pose_slot(anim);
            if (anim == UnitAnim::GotoPossessed || anim == UnitAnim::OutOfPossessed) c.mode = anim::EndMode::Hold;
            break;
    }
    c.index = soldier_index(std::clamp(q.group, 0, kSoldierAnimGroups - 1), slot, has);
    c.name = std::string(kSoldierNames[static_cast<size_t>(c.index)]);
    return c;
}

AnimChoice bug_anim(const BugAnimTable& table, UnitAnim anim, float speed_mps) {
    const std::span<const std::string_view> names = table.names;
    if (anim >= UnitAnim::Launch) return flight_anim(names, anim);
    const float walk_scale = table.class_id == 146   ? kWarriorWalkScale
                             : table.class_id == 147 ? kWorkerWalkScale
                                                     : 0.0f;
    AnimChoice c;
    int slot = -1;
    auto idle = [&] { return first_of(names, {"stationary"}); };
    auto walk = [&] { return first_of(names, {"walk", "squirm", "newwalk", "injuredwalk"}); };
    switch (anim) {
        default:            // Idle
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
        case UnitAnim::Psi:    // only the brain has "psyattack" (brain_message_440190, clip 10)
        case UnitAnim::Treat:  // nur Soldaten
        case UnitAnim::Special:
            slot = first_of(names, {"psyattack", "communicate", "erupt"});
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
        case UnitAnim::Psi:
            return "Psi";
        case UnitAnim::GotoPossessed:
            return "GotoPossessed";
        case UnitAnim::Possessed:
            return "Possessed";
        case UnitAnim::OutOfPossessed:
            return "OutOfPossessed";
        case UnitAnim::Launch:
            return "Launch";
        case UnitAnim::Flap:
            return "Flap";
        case UnitAnim::Glide:
            return "Glide";
        case UnitAnim::Dive:
            return "Dive";
        case UnitAnim::Strike:
            return "Strike";
        case UnitAnim::Fall:
            return "Fall";
        case UnitAnim::TurretHold:
            return "TurretHold";
        case UnitAnim::ShuffleLeft:
            return "ShuffleLeft";
        case UnitAnim::ShuffleRight:
            return "ShuffleRight";
        case UnitAnim::Leap:
            return "Leap";
        case UnitAnim::LeapLoop:
            return "LeapLoop";
        case UnitAnim::LeapLand:
            return "LeapLand";
    }
    return "?";
}

}  // namespace restta::game::units

// Strukturen und feste Modelle der Laufzeiteinheiten (Belege im Kopf von unit_anim_table.h, Abschnitt Strukturen).
#include "game/units/unit_anim_table.h"

#include <string>

namespace restta::game::units {

// Strukturen (Paket w7-strukturen)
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
    const std::string_view n = slash == std::string_view::npos ? path : path.substr(slash + 1);
    const size_t dot = n.rfind('.');
    return dot == std::string_view::npos ? n : n.substr(0, dot);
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

}  // namespace restta::game::units

// Dateinamen der Modelle (Belege im Kopf von model_names.h).
#include "game/units/model_names.h"

#include <initializer_list>

namespace restta::game::units {

namespace {

// Tragepunktnamen, Zeigertabelle 0x56b61c (Index = höchstes gesetztes Bit, 0x49b7b0).
constexpr std::string_view kHardpointNames[4] = {"h1", "h2", "h3", "h4"};

// Index des höchsten gesetzten Bits, -1 für 0 (wie 0x49b7b0).
int top_bit(uint32_t v) {
    int i = -1;
    while (v != 0) {
        v >>= 1;
        ++i;
    }
    return i;
}

std::string_view sex_text(SexPart sex, bool female) {
    switch (sex) {
        case SexPart::None:
            return kNoPart;
        case SexPart::Male:
            return kSexMale;
        case SexPart::BySex:
            return female ? kSexFemale : kSexMale;
    }
    return kNoPart;
}

bool in(TypeId t, std::initializer_list<int> list) {
    for (const int v : list)
        if (t == v) return true;
    return false;
}

}  // namespace

std::string_view hardpoint_name(uint32_t bits) {
    const int i = top_bit(bits);
    if (i < 0 || i > 3) return {};
    return kHardpointNames[i];
}

std::string unit_model_path(std::string_view model, std::string_view sex, std::string_view suffix) {
    std::string p(kModelDir);
    p += '/';
    p += model;
    p += sex;
    p += suffix;
    p += ".pow";
    return p;
}

std::string weapon_model_path(std::string_view model, uint32_t bits, int32_t rank, std::string_view kind,
                              std::string_view hand) {
    const std::string_view hp = hardpoint_name(bits);
    if (hp.empty()) return {};
    std::string p(kModelDir);
    p += '/';
    p += hp;
    p += '_';
    p += model;
    p += std::to_string(static_cast<int64_t>(rank) + 1);  // "%d" von +0x18 + 1
    p += kind;
    p += hand;
    p += ".pow";
    return p;
}

std::string model_file_path(std::string_view pow_path) {
    // _splitpath: Ordner bis zum letzten '/' oder '\', Endung ab dem letzten '.' im Dateinamen; _makepath setzt den
    // Punkt vor "pdo".
    const size_t slash = pow_path.find_last_of("/\\");
    const size_t name_at = slash == std::string_view::npos ? 0 : slash + 1;
    size_t dot = pow_path.rfind('.');
    if (dot == std::string_view::npos || dot < name_at) dot = pow_path.size();
    std::string p(pow_path.substr(0, dot));
    p += '.';
    p += kModelExt;
    return p;
}

std::string_view model_key(std::string_view pow_path) {
    const size_t slash = pow_path.find_last_of("/\\");
    std::string_view name = slash == std::string_view::npos ? pow_path : pow_path.substr(slash + 1);
    const size_t dot = name.rfind('.');
    if (dot != std::string_view::npos) name = name.substr(0, dot);
    return name;
}

std::string setup_model_path(const TypeEntry& unit, bool female) {
    // 0x523f00: nur wenn Katalog +0x08 nicht leer ist; Geschlecht aus Flag 2 von Attributsatz +0x94.
    if (unit.model.empty()) return {};
    return unit_model_path(unit.model, female ? kSexFemale : kSexMale, kSuffixSetup);
}

std::vector<std::string> setup_weapon_paths(const TypeEntry& unit, const TypeEntry& weapon, int32_t weapon_rank) {
    // 0x523f00: fl = 0x49b780(u, w); fl == 0 bricht ab, fl == 8 lädt Links und Rechts, sonst eins mit 0x5b188c.
    const uint32_t bits = common_mount_bits(unit, weapon);
    std::vector<std::string> out;
    if (bits == 0) return out;
    if (bits == 8) {
        out.push_back(weapon_model_path(weapon.model, 8, weapon_rank, kWeaponHires, kHandLeft));
        out.push_back(weapon_model_path(weapon.model, 8, weapon_rank, kWeaponHires, kHandRight));
    } else {
        std::string p = weapon_model_path(weapon.model, bits, weapon_rank, kWeaponHires, kNoPart);
        if (!p.empty()) out.push_back(std::move(p));
    }
    return out;
}

std::string mission_weapon_path(const TypeEntry& holder, const TypeEntry& weapon, int32_t weapon_rank,
                                WeaponHand hand) {
    // 0x42d7d0: Art 1 und 2 nehmen fest die Bits 8 mit "L" (0x563448) bzw. "R" (0x56344c).
    if (hand == WeaponHand::Left) return weapon_model_path(weapon.model, 8, weapon_rank, kWeaponMission, kHandLeft);
    if (hand == WeaponHand::Right) return weapon_model_path(weapon.model, 8, weapon_rank, kWeaponMission, kHandRight);
    const uint32_t bits = common_mount_bits(holder, weapon);
    if (bits == 0) return {};
    return weapon_model_path(weapon.model, bits, weapon_rank, kWeaponMission, kNoPart);
}

std::optional<AnimsRule> anims_rule(TypeId t, int32_t class_id) {
    // Klassenkennung = Index der Klassentabelle 0x869f3c; die Klassenfunktionen trägt 0x499db0 ein (Nachbau
    // k_entries_499db0_a in src/re/game/text_49.cpp). Jede ruft beim Anlegen pow_path_by_unit_type_49b850 mit Typ,
    // Geschlecht und Endung; Fälle per Sprungtabelle nach dem Typ, außerhalb ein fester Ersatztyp mit "ma".
    switch (class_id) {
        case 0xc8:  // entry_c8_message_413930, Typ - 0x78 über Bytetabelle 0x416220 (Ziele 0x416208)
            if (in(t, {120, 121, 122, 123, 211, 212, 213})) return AnimsRule{t, SexPart::BySex, kSuffixAnims};
            if (t == 128) return AnimsRule{t, SexPart::None, kSuffixAnims};
            if (t == 134) return AnimsRule{t, SexPart::None, kSuffixAnimsShort};
            if (in(t, {135, 136, 137, 138})) return AnimsRule{t, SexPart::BySex, kSuffixAnimsShort};
            return AnimsRule{122, SexPart::Male, kSuffixAnims};  // push 0x7a
        case 0xc9:                                               // entry_c9_message_416810, Bereich 0x7c..0x7d
            if (t == 124 || t == 125) return AnimsRule{t, SexPart::BySex, kSuffixAnims};
            return AnimsRule{124, SexPart::Male, kSuffixAnims};
        case 0xca:  // entry_ca_message_410cf0, Typ - 0x62, Sprungtabelle 0x4134b8
            if (t >= 98 && t <= 101) return AnimsRule{t, SexPart::None, kSuffixAnims};
            if (t == 102 || t == 103) return AnimsRule{t, SexPart::BySex, kSuffixAnims};
            return AnimsRule{102, SexPart::Male, kSuffixAnims};
        case 0xcb:  // entry_cb_message_40e1c0, Typ - 0x5c, Sprungtabelle 0x4109a8
            if (t >= 92 && t <= 95) return AnimsRule{t, SexPart::None, kSuffixAnims};
            if (t == 96 || t == 97) return AnimsRule{t, SexPart::BySex, kSuffixAnims};
            return AnimsRule{96, SexPart::Male, kSuffixAnims};
        case 0xcc:  // entry_cc_message_41b920, Typ - 0x68, Sprungtabelle 0x41e29c
            if (t >= 104 && t <= 107) return AnimsRule{t, SexPart::None, kSuffixAnims};
            if (t == 108 || t == 109) return AnimsRule{t, SexPart::BySex, kSuffixAnims};
            return AnimsRule{108, SexPart::Male, kSuffixAnims};
        case 0xcd:  // entry_cd_message_418ed0, Bereich 0x7e..0x7f
            if (t == 126 || t == 127) return AnimsRule{t, SexPart::BySex, kSuffixAnims};
            return AnimsRule{126, SexPart::Male, kSuffixAnims};
        case 0xd5:  // entry_d5_message_40b930, ohne Fallunterscheidung
            return AnimsRule{t, SexPart::None, kSuffixEngineerAnims};
        case 0xe5:  // entry_e5_message_40a2b0, Typ - 0x6e über Bytetabelle 0x40b840 (Ziele 0x40b830)
            if (in(t, {110, 111, 112, 113, 139, 140, 141})) return AnimsRule{t, SexPart::BySex, kSuffixAnims};
            // ORIGINAL: auch der weibliche Typ 115 nimmt "ma" (die Installation hat nur tcivil3mamanims).
            if (t == 114 || t == 115) return AnimsRule{t, SexPart::Male, kSuffixAnims};
            if (t == 133 || t == 142) return AnimsRule{t, SexPart::None, kSuffixAnims};
            return AnimsRule{110, SexPart::Male, kSuffixAnims};
        default:
            return std::nullopt;
    }
}

std::string anims_model_path(const AnimsRule& rule, std::span<const TypeEntry> table, bool female) {
    if (rule.model_type < 0 || static_cast<size_t>(rule.model_type) >= table.size()) return {};
    const TypeEntry& e = table[static_cast<size_t>(rule.model_type)];
    return unit_model_path(e.model, sex_text(rule.sex, female), rule.suffix);
}

}  // namespace restta::game::units

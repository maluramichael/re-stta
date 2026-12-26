// Befehle und Sonderbefehle des HUD (ui/ingame/hud_commands.h). Belege im Kopf des Headers.
#include "ui/ingame/hud_commands.h"

#include "ui/ingame/hud_table.h"

#include <iterator>

namespace restta::ui::ingame {

namespace units = game::units;

std::string_view command_name(int bit) {
    static constexpr std::string_view kStd[kStdCommandCount] = {
        "move",           "stop",   "attack",         "hold",   "guard",         "light",         "waypoints",
        "goto_waypoints", "patrol", "retrieval_zone", "bounce", "bug_retrieval", "truck_control",
    };
    static constexpr std::string_view kUnique[4] = {"unique_1", "unique_2", "unique_3", "unique_4"};
    if (bit >= 0 && bit < kStdCommandCount) return kStd[bit];
    if (bit >= kStdCommandCount && bit < kCommandBits) return kUnique[bit - kStdCommandCount];
    return "?";
}

std::string_view special_command_name(SpecialCommand c) {
    switch (c) {
        case SpecialCommand::CallRetrieval:
            return "call_retrieval";
        case SpecialCommand::Truck:
            return "truck";
        case SpecialCommand::Bounce:
            return "bounce";
        case SpecialCommand::BugPickup:
            return "bug_pickup";
        default:
            break;
    }
    static constexpr std::string_view kUnique[] = {
        "heal",      "repair",  "sense_bug",    "control_mind",   "force_shield", "psychic_shadow",
        "lay_mines", "medevac", "snipe",        "detonate_mines", "cloak",        "power_shield",
        "airstrike", "spy_cam", "micro_rocket", "artillery",
    };
    const int k = static_cast<int>(c) - static_cast<int>(SpecialCommand::Heal);
    return k >= 0 && k < static_cast<int>(std::size(kUnique)) ? kUnique[static_cast<size_t>(k)] : "?";
}

int original_special_index(SpecialCommand c) {
    if (c == SpecialCommand::CallRetrieval) return kSpecialCallRetrieval;
    // Index = Schlüssel der Box in commands_unique (hud.b2d): Heal 0, Repair 1, SenseBug 2, ControlMind 3, ForceShield
    // 4, PsychicShadow 5, LayMines 6, Medevac 7, Snipe 8, DetonateMines 9, Cloak 10, PowerShield 11, (12 ist
    // CallRetrieval), Airstrike 13, SpyCam 14, MicroRocket 15, Artillery 16.
    const int k = static_cast<int>(c) - static_cast<int>(SpecialCommand::Heal);
    if (k < 0) return -1;
    return k < kSpecialCallRetrieval ? k : k + 1;
}

SpecialAim special_aim(SpecialCommand c) {
    switch (c) {
        case SpecialCommand::Heal:
        case SpecialCommand::Repair:
        case SpecialCommand::Medevac:
        case SpecialCommand::ControlMind:
            return SpecialAim::Unit;
        case SpecialCommand::LayMines:
            return SpecialAim::Ground;
        case SpecialCommand::Airstrike:
        case SpecialCommand::Artillery:
        case SpecialCommand::MicroRocket:
            return SpecialAim::Either;
        default:
            return SpecialAim::None;
    }
}

int special_std_bit(SpecialCommand c) {
    switch (c) {
        case SpecialCommand::Truck:
            return static_cast<int>(StdCommand::TruckControl);  // Ext COM3, command_13
        case SpecialCommand::Bounce:
            return static_cast<int>(StdCommand::Bounce);  // Ext COM1, command_11
        case SpecialCommand::BugPickup:
            return static_cast<int>(StdCommand::BugRetrieval);  // Ext COM2, command_12
        default:
            break;
    }
    return -1;
}

uint32_t unit_command_mask(const units::Unit& u) {
    using SC = StdCommand;
    auto bit = [](SC c) { return command_bit(static_cast<int>(c)); };
    const uint32_t base = bit(SC::Move) | bit(SC::Stop) | bit(SC::Attack) | bit(SC::Hold);
    if (u.kind == units::UnitKind::Soldier)
        return base | bit(SC::Guard) | bit(SC::AssignWaypoints) | bit(SC::GotoWaypoints) | bit(SC::PatrolWaypoints);
    if (u.kind == units::UnitKind::Vehicle) return base;
    return 0;
}

units::Behaviour behaviour_from_level(int level) {
    switch (level) {
        case 0:
            return units::Behaviour::Stealth;
        case 2:
            return units::Behaviour::Aggressive;
        case 3:
            return units::Behaviour::Berserk;
        default:
            return units::Behaviour::Normal;
    }
}

int level_from_behaviour(units::Behaviour b) {
    switch (b) {
        case units::Behaviour::Stealth:
            return 0;
        case units::Behaviour::Aggressive:
            return 2;
        case units::Behaviour::Berserk:
            return 3;
        case units::Behaviour::Normal:
            return 1;
    }
    return 1;
}

std::string_view behaviour_name(int level) {
    switch (level) {
        case 0:
            return "stealth";
        case 1:
            return "normal";
        case 2:
            return "aggressive";
        case 3:
            return "berserk";
        default:
            return "?";
    }
}

std::string_view pending_name(PendingCommand p) {
    switch (p) {
        case PendingCommand::None:
            return "-";
        case PendingCommand::Move:
            return "move";
        case PendingCommand::Attack:
            return "attack";
        case PendingCommand::Guard:
            return "guard";
        case PendingCommand::Waypoints:
            return "waypoints";
        case PendingCommand::Tech:
            return "tech";
        case PendingCommand::Special:
            return "special";
    }
    return "?";
}

}  // namespace restta::ui::ingame

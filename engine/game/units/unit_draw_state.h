// What UnitDrawer keeps per unit and per run of units, shared by its translation units.
#pragma once

#include "game/units/unit_draw.h"
#include "render/scene_sink.h"

#include <string>
#include <vector>

namespace restta::game::units {

// Zustand je Einheit

struct UnitDrawer::Entry {
    UnitId id = kNoUnit;
    TypeId type = kNoType;
    std::string label;
    std::string path;
    float scale = 1.0f;
    gfx::ModelId model = gfx::kNoModel;
    const gfx::LoadedModel* loaded = nullptr;
    AnimClass cls = AnimClass::Object;
    const BugAnimTable* bug = nullptr;
    int group = 0;
    anim::AnimationPlayer player;
    bool chosen = false;
    UnitAnim anim = UnitAnim::Idle;
    uint64_t since = 0;
    AnimChoice choice;

    struct Weapon {
        gfx::ModelId model = gfx::kNoModel;
        const gfx::LoadedModel* loaded = nullptr;
        std::string point;  // Anhängepunkt am Träger
        int parent_node = -1;
        mat4 child_inv;  // Kehrmatrix des Punkts H1..H4 in der Ruhelage der Waffe
        std::vector<mat4> rest;
    };
    bool load_failed = false;  // Laden gescheitert; erst ein neuer Pfad versucht es wieder
    bool weapons_built = false;
    TypeId weapon_type = kNoType;
    std::vector<Weapon> weapons;

    // Strukturen (Welle 7).
    StructureAnims rule = StructureAnims::None;
    bool damaged = false;
    float lift = 0.0f;
    StructureRotation rotation = StructureRotation::UnitYaw;
    std::optional<BugholeDraw> bughole;
    std::optional<NoModelReason> reason;
    struct Part {
        gfx::ModelId model = gfx::kNoModel;
        const gfx::LoadedModel* loaded = nullptr;
        std::vector<mat4> rest;
    };
    std::vector<Part> parts;

    // Licht der Karte: Grundfarbe RGB (object_sample_rgb_4970c0 nach +0x138) bzw. Farbe der Welt für Objekte.
    bool lit = false;
    bool world_colour = false;
    vec3 colour;

    uint32_t level = 0;
    bool drawn = false;
};

// What a run of units needs for itself, so that runs can be drawn at the same time.
struct UnitDrawer::DrawPart {
    render::PreparedPolygons polygons;  // on a helper thread
    anim::Pose pose;                    // of the unit being drawn
    std::vector<render::Light> lights;  // lights_ plus the lamps that reach that unit
    UnitDrawStats st;
    std::vector<UnitTypeCount> missing, without;
};

}  // namespace restta::game::units

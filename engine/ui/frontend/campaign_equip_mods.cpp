// The equipment page with mods (tables/equipment.ini): the places eqi5 to eqi8 beside the original's eqi1 to eqi4 and
// the icons of their devices. Not in the original.
#include "ui/button.h"
#include "ui/frontend/campaign.h"
#include "ui/frontend/frontend_table.h"

#include <array>

namespace restta::ui::frontend {

namespace {

// Where the four extra places sit on UnitEquip (327 x 355): between the two inventory groups, devices above weapons.
struct ExtraPlace {
    int place;
    float x, y;
    const char* name;
};
constexpr std::array<ExtraPlace, 4> kExtraPlaces{{
    {4, 118.0f, 261.0f, "eqi5"},
    {5, 152.0f, 261.0f, "eqi6"},
    {6, 118.0f, 295.0f, "eqi7"},
    {7, 152.0f, 295.0f, "eqi8"},
}};
constexpr float kPlaceSize = 32.0f;  // as eqi1 to eqi4

}  // namespace

const game::units::EquipmentRules* CampaignScreen::equipment_rules() const {
    return ctx().host().equipment_rules();
}

int CampaignScreen::place_of_button(int id) {
    if (id >= kEquipSlot1 && id < kEquipSlot1 + game::units::kBasePlaces) return id - kEquipSlot1;
    const int extra = id - kEquipExtraPlace1;
    return extra >= 0 && extra < static_cast<int>(kExtraPlaces.size()) ? game::units::kBasePlaces + extra : -1;
}

bool CampaignScreen::is_equip_button(int id) {
    return (id >= kWeaponUp && id <= kEquipSlot1 + 3) || place_of_button(id) >= 0;
}

void CampaignScreen::refresh_places(const game::units::Soldier* s, bool spec, int weapon_slots) {
    const game::units::EquipmentRules* rules = equipment_rules();
    for (int place = 0; place < game::units::kPlaceCount; ++place) {
        const int type = s ? s->item(place) : -1;
        const bool extra = place >= game::units::kBasePlaces;
        const bool weapon = game::units::is_weapon_place(place);
        const FrameRefs& inv = weapon ? equip_weapon_inv_ : equip_tech_inv_;
        const int id = extra ? kEquipExtraPlace1 + place - game::units::kBasePlaces : kEquipSlot1 + place;
        set_item_button(inv, id, type);
        bool on = s && !spec;
        if (weapon) on = on && weapon_slots > (extra ? 0 : place);
        if (extra) on = on && rules && rules->open(place);
        equip_shown_[static_cast<size_t>(place)] = type;  // a hidden button gets no pointer events
        if (Button* b = inv.button(id)) b->set_visible(on);
    }
}

void CampaignScreen::add_extra_places() {
    const game::units::EquipmentRules* rules = equipment_rules();
    if (!rules) return;
    for (const ExtraPlace& p : kExtraPlaces) {
        FrameRefs& refs = game::units::is_weapon_place(p.place) ? equip_weapon_inv_ : equip_tech_inv_;
        if (!refs || !rules->open(p.place)) continue;
        Button& b = refs.root->emplace<Button>(RectF::xywh(p.x, p.y, kPlaceSize, kPlaceSize),
                                               kEquipExtraPlace1 + p.place - game::units::kBasePlaces);
        b.set_control_name(p.name);
        refs.buttons.push_back(&b);
    }
}

TextureId CampaignScreen::device_icon(int type) const {
    const game::units::EquipmentRules* rules = equipment_rules();
    const game::units::ModDevice* d = rules ? rules->device(static_cast<game::units::TypeId>(type)) : nullptr;
    auto* images = d ? dynamic_cast<ImageSource*>(&ctx().host()) : nullptr;
    return images ? images->image(d->icon) : kNoTexture;
}

}  // namespace restta::ui::frontend

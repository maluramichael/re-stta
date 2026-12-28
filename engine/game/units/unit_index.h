// Where the units stand, for one system's tick: a uniform grid, so that target search and sight check look at the
// units nearby instead of all of them (docs/engine/scale.md, step 2). Positions are those of build(); the caller tests
// the live unit again. Results come in id order, the order of UnitList::for_each.
#pragma once

#include "game/units/unit.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <optional>
#include <vector>

namespace restta::game::units {

struct IndexBox {
    float ax = 0.0f, ay = 0.0f, bx = 0.0f, by = 0.0f;
    static IndexBox around(vec3 p, float r) { return {p.x - r, p.y - r, p.x + r, p.y + r}; }
};

class UnitIndex {
public:
    // Bodies up to this radius lie in the grid; wider ones are returned by every query, else one of them would widen
    // every box.
    static constexpr float kWideRadius = 4.0f;

    // radius(u): how far the body of u reaches from its position.
    template <typename RadiusFn>
    void build(const UnitList& units, RadiusFn&& radius) {
        items_.clear();
        wide_.clear();
        units.for_each([&](const Unit& u) {
            const Item item{u.position.x, u.position.y, u.id, allegiance(u)};
            (radius(u) <= kWideRadius ? items_ : wide_).push_back(item);
        });
        sort_into_cells();
        limit_ = units.id_limit();
    }
    // Until the next build() the queries walk the whole list again.
    void clear() { limit_ = kNoUnit; }

    // fn(const Unit&) for every unit that stood in the box, without those of the side skip; wide bodies and units added
    // after build() come whether they are in the box or not. Without build(): every unit.
    template <typename Fn>
    void each_in(const UnitList& units, const IndexBox& box, std::optional<Side> skip, Fn&& fn) const {
        if (limit_ == kNoUnit) {
            units.for_each(fn);
            return;
        }
        const auto visit = [&](UnitId id) {
            if (const Unit* u = units.find(id)) fn(*u);
        };
        // One bit per id gives id order without sorting. Local: fn may query again.
        std::vector<uint64_t> bits(limit_ / 64 + 1, 0);
        collect(box, skip, bits);
        for (size_t w = 0; w < bits.size(); ++w)
            for (uint64_t b = bits[w]; b != 0; b &= b - 1)
                visit(static_cast<UnitId>(w * 64 + static_cast<size_t>(std::countr_zero(b))));
        for (UnitId id = limit_; id < units.id_limit(); ++id) visit(id);
    }

private:
    static constexpr float kCell = 8.0f;
    // A unit moves less than this between build() and the queries of the same tick.
    static constexpr float kMoved = 2.0f;
    static constexpr int kMaxCells = 512;  // per axis; farther units share the edge cells

    struct Item {
        float x, y;
        UnitId id;
        Side side;
    };

    static int cell_of(float v, float origin, int count) {
        const float c = (v - origin) / kCell;
        return c > 0.0f ? static_cast<int>(std::min(c, static_cast<float>(count - 1))) : 0;
    }
    size_t cell(const Item& i) const {
        return static_cast<size_t>(cell_of(i.y, y0_, h_)) * static_cast<size_t>(w_) +
               static_cast<size_t>(cell_of(i.x, x0_, w_));
    }

    // Counting sort of items_ by cell; start_[c] is the first entry of cell c in cells_.
    void sort_into_cells() {
        float x1 = 0.0f, y1 = 0.0f;
        x0_ = y0_ = 0.0f;
        for (size_t i = 0; i < items_.size(); ++i) {
            const Item& item = items_[i];
            x0_ = i ? std::min(x0_, item.x) : item.x;
            y0_ = i ? std::min(y0_, item.y) : item.y;
            x1 = i ? std::max(x1, item.x) : item.x;
            y1 = i ? std::max(y1, item.y) : item.y;
        }
        w_ = cell_of(x1, x0_, kMaxCells) + 1;
        h_ = cell_of(y1, y0_, kMaxCells) + 1;
        start_.assign(static_cast<size_t>(w_) * static_cast<size_t>(h_) + 1, 0);
        for (const Item& i : items_) ++start_[cell(i) + 1];
        for (size_t c = 1; c < start_.size(); ++c) start_[c] += start_[c - 1];
        cells_.resize(items_.size());
        std::vector<uint32_t> next = start_;
        for (const Item& i : items_) cells_[next[cell(i)]++] = i;
    }

    void collect(const IndexBox& box, std::optional<Side> skip, std::vector<uint64_t>& bits) const {
        const auto take = [&](UnitId id) { bits[id / 64] |= uint64_t{1} << (id % 64); };
        for (const Item& i : wide_)
            if (i.side != skip) take(i.id);
        const IndexBox b{box.ax - kMoved, box.ay - kMoved, box.bx + kMoved, box.by + kMoved};
        const int cx0 = cell_of(b.ax, x0_, w_), cx1 = cell_of(b.bx, x0_, w_);
        const int cy0 = cell_of(b.ay, y0_, h_), cy1 = cell_of(b.by, y0_, h_);
        for (int cy = cy0; cy <= cy1; ++cy) {
            const size_t row = static_cast<size_t>(cy) * static_cast<size_t>(w_);
            const size_t end = start_[row + static_cast<size_t>(cx1) + 1];
            for (size_t i = start_[row + static_cast<size_t>(cx0)]; i < end; ++i) {
                const Item& item = cells_[i];
                if (item.side != skip && item.x >= b.ax && item.x <= b.bx && item.y >= b.ay && item.y <= b.by)
                    take(item.id);
            }
        }
    }

    std::vector<Item> items_, cells_, wide_;
    std::vector<uint32_t> start_;
    float x0_ = 0.0f, y0_ = 0.0f;
    int w_ = 1, h_ = 1;
    UnitId limit_ = kNoUnit;  // first id that build() did not see; kNoUnit: not built
};

}  // namespace restta::game::units

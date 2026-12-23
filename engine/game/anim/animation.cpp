#include "game/anim/animation.h"

#include <bit>
#include <cmath>

namespace restta::game::anim {

namespace {

// Ruhelage im Knotensatz (+0x44 .. +0x5c, Wortindex im Satz) und Vergleichslänge der Namen (fn_55ba20 mit 0x14).
constexpr size_t kRestWord = 0x44 / 4;
constexpr size_t kNameCompare = 0x14;

float raw_float(const assets::PdoNode& node, size_t word) {
    return std::bit_cast<float>(node.raw[word]);
}

// vec4_negate_if_leading_below_53cfb0: Vorzeichen so, dass die erste Komponente ungleich 0, von w nach x gesehen,
// positiv ist. Vergleiche wie dort über C0/C3: NaN zählt als kleiner.
vec4 canonical(vec4 q) {
    bool negate = false;
    if (!(q.w >= 0.0f)) {
        negate = true;
    } else if (q.w == 0.0f) {
        if (!(q.z >= 0.0f)) {
            negate = true;
        } else if (q.z == 0.0f) {
            if (!(q.y >= 0.0f)) {
                negate = true;
            } else if (q.y == 0.0f) {
                negate = !(q.x >= 0.0f);
            }
        }
    }
    return negate ? -q : q;
}

char lower_ascii(char c) {
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

// Wie fn_55ba20 (0x55ba20): gleich ohne Groß-/Kleinschreibung (nur A bis Z) über höchstens limit Zeichen, Ende am
// ersten Nullzeichen.
bool name_equal(std::string_view a, std::string_view b, size_t limit) {
    for (size_t i = 0; i < limit; ++i) {
        const char ca = i < a.size() ? lower_ascii(a[i]) : '\0';
        const char cb = i < b.size() ? lower_ascii(b[i]) : '\0';
        if (ca != cb) return false;
        if (ca == '\0') return true;
    }
    return true;
}

const assets::RotKey* rot_key(const assets::KeyPools& pools, uint32_t packed) {
    const uint32_t i = assets::rot_index(packed);
    return i < pools.rot.size() ? &pools.rot[i] : nullptr;
}
const assets::PosKey* pos_key(const assets::KeyPools& pools, uint32_t packed) {
    const uint32_t i = assets::pos_index(packed);
    return i < pools.pos.size() ? &pools.pos[i] : nullptr;
}

// Schlüssel unverändert übernehmen (0x53f5d0 am Ende und bei einem Schlüssel): Drehung wie im Pool, Lage mal Maßstab.
NodeTransform copy_key(const assets::PosKey& p, const assets::RotKey& r, float scale) {
    return {{scale * p.p.x, scale * p.p.y, scale * p.p.z}, r.q};
}

// ((n - a) * t + a) * s wie x87_lerp_scale (0x53f5d0), Zwischenwerte breiter als float.
float lerp_scaled(float a, float n, float t, float s) {
    return static_cast<float>(((static_cast<double>(n) - a) * t + a) * s);
}

}  // namespace

vec4 quat_mul(vec4 a, vec4 b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}

vec4 quat_nlerp(vec4 a, vec4 b, float t) {
    // Anteil auf 0..1 (0x55c324 = 0.0, 0x55c30c = 1.0); NaN wird wie im Original 0.
    if (!(t >= 0.0f))
        t = 0.0f;
    else if (t > 1.0f)
        t = 1.0f;
    // Skalarprodukt in der Reihenfolge x, y, z, w ab 0.0; negativ (oder NaN): zweiter Schlüssel negiert.
    // ABWEICHUNG: Das Original negiert ihn an Ort und Stelle (vec4_negate 0x53cf90 auf den Eintrag in qtset), der Pool
    // ändert sich also beim Abtasten. Hier bleiben die Pools unverändert; q und -q sind dieselbe Drehung.
    float d = 0.0f;
    d += a.x * b.x;
    d += a.y * b.y;
    d += a.z * b.z;
    d += a.w * b.w;
    if (!(d >= 0.0f)) b = -b;
    const vec4 r = a + (b - a) * t;
    const float len = std::sqrt(dot(r, r));
    // ABWEICHUNG: Länge 0 (nur bei kaputten Schlüsseln) gibt im Original eine Division durch 0; hier bleibt a.
    if (!(len > 0.0f)) return canonical(a);
    return canonical(r * (1.0f / len));  // Ziellänge 0x5ad054 = 1.0
}

mat4 quat_to_mat4(vec4 q) {
    // quat_to_matrix4_53cb90 mit dem Faktor 0x5ad03c = 2.0 und 0x5ad040 = 1.0; zusammen mit
    // matrix_transform_vec3_53c7d0 (Zeilenvektor mal Matrix) gleich q v q*. Hier spaltenweise für Spaltenvektoren.
    const float x2 = 2.0f * q.x, y2 = 2.0f * q.y, z2 = 2.0f * q.z;
    const float xx = q.x * x2, yy = q.y * y2, zz = q.z * z2;
    const float xy = q.x * y2, xz = q.x * z2, yz = q.y * z2;
    const float wx = q.w * x2, wy = q.w * y2, wz = q.w * z2;
    mat4 m;
    m.at(0, 0) = 1.0f - (yy + zz);
    m.at(0, 1) = xy - wz;
    m.at(0, 2) = xz + wy;
    m.at(1, 0) = xy + wz;
    m.at(1, 1) = 1.0f - (xx + zz);
    m.at(1, 2) = yz - wx;
    m.at(2, 0) = xz - wy;
    m.at(2, 1) = yz + wx;
    m.at(2, 2) = 1.0f - (xx + yy);
    return m;
}

mat4 node_matrix(const NodeTransform& t) {
    mat4 m = quat_to_mat4(t.rot);
    m.at(0, 3) = t.pos.x;
    m.at(1, 3) = t.pos.y;
    m.at(2, 3) = t.pos.z;
    return m;
}

NodeTransform rest_transform(const assets::PdoModel& model, size_t node) {
    // ORIGINAL: 0x53faa0 schreibt die Ruhelage jedes Abschnitts an dieselben Knochenplätze, es gilt also die des
    // letzten Abschnitts, auch wenn ein anderer gezeichnet wird (Daten: 1836 Knotensätze weichen zwischen Abschnitten
    // ab). Die Lage wird nicht mit dem Maßstab multipliziert (0x5340e0 skaliert nur Eckpunkte, Radius und Ausdehnung).
    // Test "game: anim Ruhelage aus dem letzten Abschnitt".
    NodeTransform t;
    if (model.levels.empty()) return t;
    const assets::PdoLevel& last = model.levels.back();
    if (node >= last.nodes.size()) return t;
    const assets::PdoNode& n = last.nodes[node];
    t.pos = {raw_float(n, kRestWord), raw_float(n, kRestWord + 1), raw_float(n, kRestWord + 2)};
    t.rot = {raw_float(n, kRestWord + 3), raw_float(n, kRestWord + 4), raw_float(n, kRestWord + 5),
             raw_float(n, kRestWord + 6)};
    // Wort +0x60 (vermutet Maßstab, Daten oft ungleich 1) liest tqs_stack_push_53d780 nicht.
    return t;
}

NodeTransform sample_track(std::span<const uint32_t> keys, const assets::KeyPools& pools, TrackSample at,
                           const NodeTransform& fallback) {
    const double time = at.time;
    const float scale = at.scale;
    // ABWEICHUNG: Eine leere Spur lässt im Original den Knochen auf dem zuletzt abgetasteten Wert (oder der Ruhelage);
    // ohne Zustand gilt hier fallback. Daten: 18 leere Spuren an animierten Knoten außer der Wurzel.
    const size_t n = keys.size();
    if (n == 0) return fallback;
    // ABWEICHUNG: Indizes außerhalb der Pools liest das Original ungeprüft; hier gilt fallback.
    const assets::RotKey* r0 = rot_key(pools, keys[0]);
    const assets::PosKey* p0 = pos_key(pools, keys[0]);
    if (!r0 || !p0) return fallback;
    if (n == 1) return copy_key(*p0, *r0, scale);
    const assets::RotKey* rl = rot_key(pools, keys[n - 1]);
    const assets::PosKey* pl = pos_key(pools, keys[n - 1]);
    if (!rl || !pl) return fallback;
    if (time >= rl->time) return copy_key(*pl, *rl, scale);

    // Schlüsselpaar: der letzte Schlüssel vor dem letzten mit Zeit <= time. Das Original führt den Index je Knochen und
    // Kanal mit (+0x0c/+0x10) und beginnt bei 0, wenn time vor dessen Zeit liegt; weil die Zeiten jeder Spur streng
    // steigen (Daten, Test "assets: alle pdo der Installation"), ergibt die Suche ab 0 dasselbe Paar.
    size_t i = 0;
    const assets::RotKey* rk = r0;
    const assets::PosKey* pk = p0;
    const assets::RotKey* rn = rot_key(pools, keys[1]);
    const assets::PosKey* pn = pos_key(pools, keys[1]);
    if (!rn || !pn) return fallback;
    while (time >= rn->time) {  // endet spätestens vor dem letzten Schlüssel, weil time < dessen Zeit
        ++i;
        rk = rn;
        pk = pn;
        rn = rot_key(pools, keys[i + 1]);
        pn = pos_key(pools, keys[i + 1]);
        if (!rn || !pn) return fallback;
    }
    // ORIGINAL: Vor dem ersten Schlüssel ist der Anteil negativ; die Drehung bleibt auf dem ersten Schlüssel (nlerp
    // begrenzt den Anteil), die Lage wird über die Strecke zum zweiten hinaus nach hinten fortgesetzt. Daten: jede Spur
    // beginnt bei Zeit 0, also unerreichbar. Test "game: anim vor dem ersten Schlüssel".
    const float frac = static_cast<float>((time - rk->time) * rk->inv_duration);
    NodeTransform t;
    t.pos = {lerp_scaled(pk->p.x, pn->p.x, frac, scale), lerp_scaled(pk->p.y, pn->p.y, frac, scale),
             lerp_scaled(pk->p.z, pn->p.z, frac, scale)};
    t.rot = quat_nlerp(rk->q, rn->q, frac);
    return t;
}

namespace {

const assets::PdoAnimation* find_animation(const assets::PdoModel& model, int animation) {
    return animation >= 0 && static_cast<size_t>(animation) < model.animations.size()
               ? &model.animations[static_cast<size_t>(animation)]
               : nullptr;
}

// ABWEICHUNG: Das Original setzt die Vorordnung über die Kinderzahl voraus. Knoten mit Elternindex >= eigenem (pending)
// werden hier nachgereicht; Knoten in einem Kreis bleiben in Elternlage.
void link_pending(const assets::PdoLevel& lv, const std::vector<size_t>& pending, Pose& out) {
    std::vector<bool> waiting(out.nodes.size());
    for (const size_t j : pending) waiting[j] = true;
    for (bool progress = true; progress;) {
        progress = false;
        for (const size_t j : pending) {
            if (!waiting[j]) continue;
            const size_t parent = static_cast<size_t>(lv.nodes[j].parent);
            if (waiting[parent]) continue;
            out.nodes[j] = out.nodes[parent] * out.nodes[j];
            waiting[j] = false;
            progress = true;
        }
    }
}

}  // namespace

void sample_pose(const assets::PdoModel& model, const PoseQuery& query, const assets::KeyPools& pools, Pose& out) {
    out.nodes.clear();
    if (query.level >= model.levels.size()) return;
    const assets::PdoLevel& lv = model.levels[query.level];
    const size_t n = lv.nodes.size();
    out.nodes.assign(n, mat4::identity());
    const assets::PdoAnimation* anim = find_animation(model, query.animation);
    const std::vector<assets::PdoNode>& first = model.levels.front().nodes;

    std::vector<size_t> pending;  // Knoten mit Elternindex >= eigenem (kommt in den Daten nicht vor)
    for (size_t j = 0; j < n; ++j) {
        const assets::PdoNode& node = lv.nodes[j];
        // Wurzel: 0x541200 nimmt für Index 0 die Lage des Objekts (obj+0x18), im Modellraum also die Einheitsmatrix.
        if (node.parent < 0) continue;
        NodeTransform local = rest_transform(model, j);
        // Art-Bit 1 an Abschnitt 0 (0x53f5d0): nicht abgetastet, Ruhelage. Spurindex = Knoten +0x08 = j (Daten).
        const bool is_static = j < first.size() && (first[j].kind & assets::kNodeKindStatic) != 0;
        if (!is_static && anim && j < anim->tracks.size())
            local = sample_track(anim->tracks[j].keys, pools, {query.time, model.scale}, local);
        const mat4 m = node_matrix(local);
        const size_t parent = static_cast<size_t>(node.parent);
        if (parent < j) {
            out.nodes[j] = out.nodes[parent] * m;
        } else {
            out.nodes[j] = m;
            pending.push_back(j);
        }
    }
    if (!pending.empty()) link_pending(lv, pending, out);
}

Pose sample_pose(const assets::PdoModel& model, const PoseQuery& query, const assets::KeyPools& pools) {
    Pose p;
    sample_pose(model, query, pools, p);
    return p;
}

int attach_point(const assets::PdoModel& model, std::string_view name) {
    if (model.levels.empty()) return -1;
    const std::vector<assets::PdoNode>& nodes = model.levels.front().nodes;
    for (size_t i = 0; i < nodes.size(); ++i)
        if (nodes[i].kind == assets::kNodeKindAttach && name_equal(nodes[i].name, name, kNameCompare))
            return static_cast<int>(i);
    return -1;
}

// AnimationPlayer

void AnimationPlayer::set_model(const assets::PdoModel* model) {
    model_ = model;
    animation_ = -1;
    time_.reset(0.0f);
    last_wraps_ = 0;
}

void AnimationPlayer::play(int animation, float speed, EndMode mode) {
    animation_ =
        model_ && animation >= 0 && static_cast<size_t>(animation) < model_->animations.size() ? animation : -1;
    speed_ = speed;
    mode_ = mode;
    time_.reset(0.0f);
    last_wraps_ = 0;
}

bool AnimationPlayer::play(std::string_view name, float speed, EndMode mode) {
    // Suche nach Namen ist eine Hilfe der Engine (das Original wählt Animationen über Indizes, 0x5405b0); verglichen
    // wird ohne Groß-/Kleinschreibung über den ganzen Namen (Animation +0x00, 0x18 Byte).
    if (!model_) return false;
    for (size_t i = 0; i < model_->animations.size(); ++i) {
        if (name_equal(model_->animations[i].name, name, assets::kPdoAnimationNameBytes)) {
            play(static_cast<int>(i), speed, mode);
            return true;
        }
    }
    return false;
}

float AnimationPlayer::length() const {
    if (!model_ || animation_ < 0) return 0.0f;
    return static_cast<float>(model_->animations[static_cast<size_t>(animation_)].length_ticks);
}

int AnimationPlayer::tick(const FrameTime& time) {
    return tick(time, time.tick);
}

namespace {

// Ende der Animation nach einem Schritt auf t (Kanalbit 3 in 0x5422a0). Rückgabe: wie oft das Ende erreicht wurde.
int apply_end(float& t, float len, EndMode mode, float& speed) {
    if (mode == EndMode::Hold) {
        // Kanalbit 3: auf der Länge stehen bleiben, Tempo 0 (spw_set_slot_speed), Rückruf +0x120.
        if (!(t >= len)) return 0;
        t = len;
        speed = 0.0f;
        return 1;
    }
    if (!(len > 0.0f)) {
        // ABWEICHUNG: Länge 0 hängt im Original (Schleife ohne Fortschritt, 0x5422a0); hier bleibt die Zeit 0.
        // Daten: keine der 4048 Animationen hat Länge 0.
        t = 0.0f;
        return 0;
    }
    // Je Umlauf Länge abziehen und Rückruf. Sehr große Schritte (Tempo) in einem Zug, damit die Schleife auch dann
    // endet, wenn t - len in float gleich t bliebe.
    int ends = 0;
    if (t >= len * 65536.0f) {
        const double wraps = std::floor(static_cast<double>(t) / len);
        t = static_cast<float>(static_cast<double>(t) - wraps * len);
        ends += static_cast<int>(wraps > 1e9 ? 1e9 : wraps);
    }
    while (t >= len) {
        t -= len;
        ++ends;
    }
    return ends;
}

}  // namespace

int AnimationPlayer::tick(const FrameTime& time, uint64_t tick_number) {
    float t = time_.current();
    int ends = 0;
    // Zeit wie 0x5422a0: frame_seconds_avg * 4800 * Tempo, nur bei Tempo > 0. Gemeint ist die Bilddauer
    // (FrameTime::seconds_avg, bei 30 Ticks je Sekunde 1/30 s, also 160 Ticks), nicht der Zeitfaktor der Welt
    // (FrameTime::scale, 1,111): den nutzt dort nur die Überblendung +0xe8. So läuft eine Animation wie im Original
    // 4800 Ticks je Sekunde, unabhängig von der Taktung.
    if (animation_ >= 0 && speed_ > 0.0f) {
        const float len = length();
        const float avg = static_cast<float>(time.seconds_avg);
        const float next = static_cast<float>(static_cast<double>(avg) * kTicksPerSecond * speed_ + t);
        if (std::isfinite(next)) {
            t = next;
            ends = apply_end(t, len, mode_, speed_);
        }
    }
    last_wraps_ = mode_ == EndMode::Loop ? ends : 0;
    time_.store(tick_number, t);
    return ends;
}

double AnimationPlayer::time_at(const DrawTime& draw) const {
    if (draw.tick != time_.tick()) return time_.current();
    const float prev = time_.previous();
    const float curr = time_.current();
    const float len = length();
    if (mode_ == EndMode::Loop && len > 0.0f && last_wraps_ > 0) {
        // Über das Ende hinweg vorwärts überblenden und zurück in 0..Länge legen, sonst liefe das Zwischenbild einmal
        // rückwärts durch die ganze Animation.
        const double target = static_cast<double>(curr) + static_cast<double>(last_wraps_) * len;
        double v = prev + (target - prev) * draw.alpha;
        v = std::fmod(v, static_cast<double>(len));
        if (v < 0.0) v += len;
        return static_cast<float>(v);
    }
    return interpolate(prev, curr, draw.alpha);
}

void AnimationPlayer::pose_at(const DrawTime& draw, const assets::KeyPools& pools, size_t level, Pose& out) const {
    if (!model_) {
        out.nodes.clear();
        return;
    }
    sample_pose(*model_, {level, animation_, time_at(draw)}, pools, out);
}

}  // namespace restta::game::anim

// Kamera des Einsatzes (Belege im Kopf von world/camera.h; Nvidia-Stand, Basis 0x400000).
//
// Ansicht (fn_4edb00 STTA 0x4edb00 beim Laden, view_create_535680 STTA 0x535680, je Bild
// node_matrices_from_pq_534d40 STTA 0x534d40 und view_driver_call_74_534d80 STTA 0x534d80):
// - fn_4edb00 ruft view_create_535680(Anzeige, Welt, Kamera 0x5b7f18, 0, Priorität, Rechteck (-B/2, -H/2, B/2, H/2),
//   Mitte (B/2, H/2), Tiefe 0.2/0.9999, 0, 0, nah 1.0, fern [0x5b7f80], 0, 1.0, 1.0, p17, p18 = 0x3f32b8c2, 0x3f).
//   Nah, Tiefe und Priorität kommen aus Eintrag 6 der Tabelle 0x560990 (Felder +0, +8, +0xc, +0x10; +4 = 500 liest
//   fn_4edb00 nicht). 0x5b7f80 ist Feld +0x58 des Leveleintrags, den fn_4edb00 per rep movsd (0x32 Dwords) nach
//   0x5b7f28 kopiert. p17 = atan_ratio_tan_tan_535640(Anzeige, 0x3f32b8c2) mit Verhältnis Anzeige +0x10 / +0x14 =
//   Breite / Höhe (renderer.md 3.2, SPPD_Modify).
// - 0x534d80 baut daraus den Block für SPPD_SetRenderState: Maske 0x31fff, [1] nah = Ansicht +0x10, [2] fern =
//   sqrt(m[14]² + (Ansicht +0x0c)²) mit m = Matrix +0x1c (Kamera nach Welt aus 0x534d40, m[14] = Augpunkt z),
//   [3]/[4] Tiefe, [5] scale_x = (B/2) / tan(p17/2), [6] scale_y = -(H/2) / tan(p18/2), [7]/[8] Mitte, [9]/[10]
//   Matrizen, [11] 6 Ebenen, [14] 0x3f, [15] p17/2, [16] p18/2, [17] tan(p17/2), [18] tan(p18/2), [19] 0, [22]
//   Nebelfarbe. Folge: 0x3f32b8c2 (40 Grad, world::kMissionHfov) ist das SENKRECHTE Sichtfeld, das waagerechte p17
//   entsteht aus dem Seitenverhältnis mit doppeltem Tangens (world::vertical_fov_like_original rechnet genau diese
//   Formel).
// - Ebenen im Sichtraum (Normalen ab Stapel +0x88, Punkte 0x5bca80): 0 nah (0, 0, -1) durch (0, 0, -nah), 1 fern
//   (0, 0, 1) durch (0, 0, -fern), 2 links (sx, 0, -B/2)/L, 3 rechts (-sx, 0, -B/2)/L, 4 oben (0, -|sy|, -H/2)/L,
//   5 unten (0, |sy|, -H/2)/L, die Seiten durch den Augpunkt (Punkte ab 0x5bca98 setzt 0x534d80 nicht, vermutet 0).
//
// Lage (camera_update_47bfa0 STTA 0x47bfa0 ohne Auswahl):
// - orbit_pos_47c790: Augpunkt = Ziel + Abstand · (-sin Gieren · cos Nicken, cos Gieren · cos Nicken, sin Nicken).
// - orbit_target_offset_47bd50 (nicht bei Schalter 1 oder 8): Blicknicken +0x44 = pi/2 - Nicken, +0x48 = 0,
//   Blickgieren +0x4c = Gieren + pi; orbit_pitch_47bda0 (nur aktuelle Kamera) setzt +0x44 = pi/2 - asin(dz / Länge)
//   mit dz = Augpunkt z - Ziel z (0x53c570 springt nach asin 0x54e390; der Kommentar im Nachbau nennt es acos-artig).
// - camera_apply_view_47be00: Lage = Augpunkt, Drehung = euler_xyz_to_quat_53d170(+0x34 + Wackeln aus
//   light_intensity_sum_47be70) = Rz(Blickgieren) · Ry(0) · Rx(Blicknicken). Die Kamera blickt lokal entlang -z, oben
//   ist lokal +y (nur so zeigt der Blick aus 0x47bd50/0x47bda0 genau auf das Ziel). Blick in der Welt:
//   (-sin g · sin n, cos g · sin n, -cos n), oben (-sin g · cos n, cos g · cos n, sin n), rechts (cos g, sin g, 0).
//   Das Wackeln (Explosionen in der Nähe) fehlt bis zu den Effekten.
#include "world/camera.h"

#include <bit>
#include <cmath>
#include <utility>

namespace restta::world {

namespace {

constexpr float kHalfPi = 1.57079637f;  // 0x55c3c0 (0x3fc90fdb)
constexpr float kPiF = 3.14159274f;     // 0x55c338 (0x40490fdb)
// Maske des Blocks in view_driver_call_74_534d80 (mov [esp+0x28], 0x31fff).
constexpr uint32_t kMissionViewMask = 0x31fff;
// Feld [14] des Blocks (mov [esp+0x60], 0x3f; zugleich p19 von view_create_535680).
constexpr uint32_t kMissionField14 = 0x3f;
constexpr int kPlaneCount = 6;

struct Basis {
    vec3 right, up, forward;
};

// Drehung Rz(Blickgieren) · Rx(Blicknicken) auf die lokalen Achsen x, y, -z (Herleitung im Kopf).
Basis camera_basis(float look_yaw, float look_pitch) {
    const float sy = std::sin(look_yaw), cy = std::cos(look_yaw);
    const float sp = std::sin(look_pitch), cp = std::cos(look_pitch);
    Basis b;
    b.right = {cy, sy, 0.0f};
    b.up = {-sy * cp, cy * cp, sp};
    b.forward = {-sy * sp, cy * sp, -cp};
    return b;
}

// Welt nach Sichtraum. Für 0 < Blicknicken < pi gleich mat4::look_at(eye, eye + forward, kUp); bei 0 und pi
// (Draufsicht der Voreinstellung 5, Nicken pi/2) ist look_at mit kUp nicht bestimmt, die Drehung schon.
mat4 view_matrix(const Basis& b, vec3 eye) {
    mat4 m;
    m.at(0, 0) = b.right.x;
    m.at(0, 1) = b.right.y;
    m.at(0, 2) = b.right.z;
    m.at(1, 0) = b.up.x;
    m.at(1, 1) = b.up.y;
    m.at(1, 2) = b.up.z;
    m.at(2, 0) = -b.forward.x;
    m.at(2, 1) = -b.forward.y;
    m.at(2, 2) = -b.forward.z;
    m.at(0, 3) = -dot(b.right, eye);
    m.at(1, 3) = -dot(b.up, eye);
    m.at(2, 3) = dot(b.forward, eye);
    return m;
}

// Sichtraum nach Welt (nur Drehung): Spalten rechts, oben, hinten.
vec3 to_world_dir(const Basis& b, vec3 v) {
    return b.right * v.x + b.up * v.y + b.forward * (-v.z);
}

// clamp_to_camera_42fd80: erst nach oben auf min + Rand, dann nach unten auf max - Rand, Vergleiche wie dort.
void clamp_xy(vec3& p, const Box& b, float margin) {
    const double k = margin;
    double v = static_cast<double>(b.min.x) + k;
    if (v > static_cast<double>(p.x)) p.x = static_cast<float>(v);
    v = static_cast<double>(b.min.y) + k;
    if (v > static_cast<double>(p.y)) p.y = static_cast<float>(v);
    v = static_cast<double>(b.max.x) - k;
    if (!(v >= static_cast<double>(p.x))) p.x = static_cast<float>(v);
    v = static_cast<double>(b.max.y) - k;
    if (!(v >= static_cast<double>(p.y))) p.y = static_cast<float>(v);
}

// sqrt_guarded_53c9f0: unter 0 (vermutet auch NaN) 0.
double sqrt_guarded(double v) {
    return v > 0.0 ? std::sqrt(v) : 0.0;
}

// camera_update_47bfa0 ohne Auswahl (follow und start_pose).
void follow_rules(const Heightfield& ground, input::CameraPose& pose, uint32_t flags) {
    const Box b = ground.bounds();

    // ABWEICHUNG: Das Ziel wird mit Rand 15 in die Grenzen geklemmt. Im Original ist es der Schwerpunkt der Auswahl,
    // deren Einheiten clamp_to_camera_42fd80 schon so klemmt; nur im freien Modus (Schwenk am Bildrand) läuft es dort
    // ungeklemmt über den Rand hinaus und muss erst zurückgeschwenkt werden.
    clamp_xy(pose.target, b, kCameraBoundsMargin);

    // orbit_pos_47c790: sin und cos als float gespeichert, Produkte auf dem x87, Summen als float.
    const float cp = std::cos(pose.pitch), sp = std::sin(pose.pitch);
    const float sy = std::sin(pose.yaw), cy = std::cos(pose.yaw);
    const double d = pose.distance;
    pose.eye.x = static_cast<float>(-(static_cast<double>(sy) * cp) * d + pose.target.x);
    pose.eye.y = static_cast<float>(static_cast<double>(cy) * cp * d + pose.target.y);
    pose.eye.z = static_cast<float>(static_cast<double>(sp) * d + pose.target.z);

    // orbit_target_offset_47bd50 und orbit_pitch_47bda0 (ohne Schalter 1 und 8 der Verwaltung).
    if (!(flags & (input::CameraFree | input::CameraLook))) {
        pose.look_pitch = static_cast<float>(static_cast<double>(kHalfPi) - pose.pitch);
        pose.look_yaw = static_cast<float>(static_cast<double>(pose.yaw) + kPiF);
        const float dz = pose.eye.z - pose.target.z;
        const double tx = static_cast<double>(pose.target.x) - pose.eye.x;
        const double ty = static_cast<double>(pose.target.y) - pose.eye.y;
        const double tz = static_cast<double>(pose.target.z) - pose.eye.z;
        const float len2 = static_cast<float>(tz * tz + tx * tx + ty * ty);
        const double len = sqrt_guarded(len2);
        // ABWEICHUNG: Länge 0 (Abstand 0 ohne freien Modus) ergäbe im Original 0/0 und NaN als Blicknicken; dann
        // bleibt pi/2 - Nicken. Das Verhältnis wird auf [-1, 1] begrenzt (Rundung, sonst NaN aus asin).
        if (len > 0.0) {
            double r = static_cast<float>(dz / len);
            r = r > 1.0 ? 1.0 : (r < -1.0 ? -1.0 : r);
            pose.look_pitch = static_cast<float>(static_cast<double>(kHalfPi) - std::asin(r));
        }
    }

    // ORIGINAL: Die Blickwinkel stehen vor dem Klemmen und Anheben fest (0x47bfa0 rechnet sie danach nicht neu);
    // nach einem Anheben liegt das Ziel deshalb nicht mehr genau in der Bildmitte.

    // clamp_xy_camera_points_47c310 klemmt nur den Augpunkt, auf [min, max] ohne Rand.
    // ABWEICHUNG: mit Rand 15 wie das Ziel. Zwischen dem letzten Gitterpunkt (Zellen · 20) und max (Punkte · 5) trifft
    // grid_tri_height_544540 nichts; obj_raise_to_ground_47c390 liest dann seine unveränderte Kopie von Augpunkt z
    // zurück und hebt den Augpunkt dort um 2 m über die Kreisbahn (Sprung beim Überqueren des Streifens). Mit Rand 15
    // bleibt der Augpunkt über dem Gitter.
    clamp_xy(pose.eye, b, kCameraBoundsMargin);

    // obj_raise_to_ground_47c390: ohne Schalter 2 mindestens 2.0 über dem Boden, nur das Höhenfeld (0x544540), keine
    // Kartenobjekte; gesetzt nur, wenn Boden + 2 echt größer ist (fcom, test ah 0x41).
    if (!(flags & input::CameraFlag02)) {
        const std::optional<float> g = ground.height_at(pose.eye.x, pose.eye.y);
        if (g) {
            const float raised = *g + kCameraGroundClearance;
            if (raised > pose.eye.z) pose.eye.z = raised;
        }
    }
}

// Maße der Ansicht für 0x534d80: halbe Fläche, Maßstab des Bildes, nah und fern.
struct ViewFrame {
    float half_w, half_h;
    float scale_x, scale_y;
    float near_z, far_z;
};

// Ebenen im Sichtraum. Reihenfolge der Engine (Frustum::PlaneIndex): nah, fern, links, rechts, unten, oben.
// Das Original legt oben (4) vor unten (5); die Reihenfolge ändert nur, welches Maskenbit welche Ebene trägt.
struct ViewPlanes {
    vec3 normals[kPlaneCount];
    vec3 points[kPlaneCount];
};

ViewPlanes view_planes(const ViewFrame& f) {
    const float half_w = f.half_w, half_h = f.half_h;
    const float sx = f.scale_x;
    const float sy = -f.scale_y;
    const float lx = std::sqrt(half_w * half_w + sx * sx);
    const float ly = std::sqrt(half_h * half_h + sy * sy);
    return {{
                {0.0f, 0.0f, -1.0f},             // nah
                {0.0f, 0.0f, 1.0f},              // fern
                {sx / lx, 0.0f, -half_w / lx},   // links
                {-sx / lx, 0.0f, -half_w / lx},  // rechts
                {0.0f, sy / ly, -half_h / ly},   // unten
                {0.0f, -sy / ly, -half_h / ly},  // oben
            },
            {
                {0.0f, 0.0f, -f.near_z},
                {0.0f, 0.0f, -f.far_z},
                {},
                {},
                {},
                {},
            }};
}

// Skalare Felder des Blocks aus 0x534d80 (ohne Matrizen, Ebenen und Winkel).
render::ViewUpdate view_update(const ViewFrame& f, const render::DepthLayer& layer) {
    render::ViewUpdate u;
    u.mask = kMissionViewMask;
    u.near_z = f.near_z;
    u.far_z = f.far_z;
    u.depth_min = layer.depth_min;
    u.depth_max = layer.depth_max;
    u.scale_x = f.scale_x;
    u.scale_y = f.scale_y;
    u.center_x = f.half_w;
    u.center_y = f.half_h;
    return u;
}

// Dieselben Ebenen in der Welt: Normale gedreht, Punkt = Augpunkt + gedrehter Punkt.
void add_world_planes(Frustum& frustum, const Basis& basis, vec3 eye, const ViewPlanes& planes) {
    for (int i = 0; i < kPlaneCount; ++i) {
        const vec3 n = to_world_dir(basis, planes.normals[i]);
        const vec3 p = eye + to_world_dir(basis, planes.points[i]);
        frustum.add_plane(n, dot(n, p));
    }
}

}  // namespace

render::Argb mission_fog_colour(render::Argb level_colour) {
    // 0x534d80: je Kanal (Byte 0, 1, 2 von Ansicht +0x58) fild · 0x55c9c8 (1/255 als float), sqrt_guarded, · 255.0
    // (0x55c314), __ftol; Byte 3 bleibt 0.
    constexpr float kInv255 = 1.0f / 255.0f;
    render::Argb out = 0;
    for (int shift = 0; shift <= 16; shift += 8) {
        const uint32_t c = (level_colour >> shift) & 0xffu;
        const float t = static_cast<float>(static_cast<double>(c) * kInv255);
        const double s = sqrt_guarded(t) * 255.0;
        out |= (static_cast<uint32_t>(s) & 0xffu) << shift;
    }
    return out;
}

CameraView make_camera_view(const input::CameraPose& pose, int width, int height) {
    // ABWEICHUNG: ohne Levelwerte fern 500 (Eintrag 6 der Tabelle 0x560990) und kDefaultFogColour; das Original nimmt
    // immer Level +0x58 (fn_4edb00, 0x5b7f80) und die umgerechnete Levelfarbe +0x24 (0x534d80). Die Szene des
    // Einsatzes ruft die Form mit MissionViewSettings.
    return make_camera_view(pose, width, height, MissionViewSettings{});
}

CameraView make_camera_view(const input::CameraPose& pose, int width, int height, const MissionViewSettings& settings) {
    // ABWEICHUNG: leere Fläche wird 1 x 1 (das Original teilt durch die Größe der Anzeige ohne Prüfung).
    const int w = width > 0 ? width : 1;
    const int h = height > 0 ? height : 1;
    ViewFrame f{};
    f.half_w = static_cast<float>(w) * 0.5f;
    f.half_h = static_cast<float>(h) * 0.5f;

    // ORIGINAL: 40 Grad senkrecht (p18), waagerecht über den doppelten Tangens von 0x535640 (p17). Das Bild ist dadurch
    // waagerecht um tan(20°) / tan(tan(20°)) = 0,9555 gestaucht; der Bildvergleich bei der Integration (Referenz
    // 3175-d3d-off-95s.png, gerechnet mit genau dieser Formel) entscheidet, ob das bleibt.
    const float fov_y = settings.fov;
    const float fov_x = vertical_fov_like_original(settings.fov, static_cast<float>(w) / static_cast<float>(h));
    const float tan_x = std::tan(fov_x * 0.5f);
    const float tan_y = std::tan(fov_y * 0.5f);
    f.scale_x = f.half_w / tan_x;
    f.scale_y = -(f.half_h / tan_y);

    const render::DepthLayer& layer = render::depth_layer(kMissionDepthLayer);
    f.near_z = layer.near_z;
    // 0x534d80: fern = sqrt_guarded(m[14]² + fern²), m[14] = Augpunkt z der Matrix Kamera nach Welt.
    f.far_z = static_cast<float>(sqrt_guarded(static_cast<double>(pose.eye.z) * pose.eye.z +
                                              static_cast<double>(settings.view_distance) * settings.view_distance));
    const ViewPlanes planes = view_planes(f);

    const Basis basis = camera_basis(pose.look_yaw, pose.look_pitch);
    const mat4 view = view_matrix(basis, pose.eye);
    const mat4 model = mat4::identity();

    render::ViewUpdate u = view_update(f, layer);
    // Konvention world/camera.h: model Einheitsmatrix, view Welt nach Sichtraum. Das Original gibt in [9] die Matrix
    // Kamera nach Welt und in [10] ihre Umkehrung (0x534d40); der Neubau braucht [9] nicht.
    u.model = &model;
    u.view = &view;
    u.clip_plane_count = kPlaneCount;
    u.plane_normals = planes.normals;
    u.plane_points = planes.points;
    u.unknown_14 = kMissionField14;
    u.unknown_15 = std::bit_cast<uint32_t>(fov_x * 0.5f);
    u.unknown_16 = std::bit_cast<uint32_t>(fov_y * 0.5f);
    u.unknown_17 = std::bit_cast<uint32_t>(tan_x);
    u.unknown_18 = std::bit_cast<uint32_t>(tan_y);
    u.unknown_19 = 0;
    // ABWEICHUNG: Feld 20 setzt 0x534d80 nicht (Stapelinhalt, wirkt nur über Maske 0x800/0x1000 auf colour); hier
    // die Vorgabe von ViewParams.
    u.colour = 0xffffffffu;
    u.fog_colour = settings.fog_colour;

    CameraView cv;
    render::apply_update(cv.view, u);
    cv.world_to_view = view;
    cv.eye = pose.eye;
    cv.forward = basis.forward;
    cv.width = w;
    cv.height = h;
    add_world_planes(cv.frustum, basis, pose.eye, planes);
    return cv;
}

GameCamera::GameCamera(const Heightfield& ground) : ground_(ground) {}

void GameCamera::set_ground_height(GroundHeightFn fn) {
    ground_height_ = std::move(fn);
}

Box GameCamera::bounds() const {
    return ground_.bounds();
}

input::CameraPose GameCamera::start_pose(vec2 target_xy) const {
    input::CameraPose pose;  // Abstand 32.5, Nicken 0.5, Gieren pi (Anlage fn_47b420, fn_47aba0)
    pose.target = {target_xy.x, target_xy.y, 0.0f};
    clamp_xy(pose.target, bounds(), kCameraBoundsMargin);
    // Entscheidung 13.9: Ziel auf Bodenhöhe (mit Kartenobjekten, wenn gesetzt). Im Original liegt das Ziel beim
    // Schwerpunkt der Auswahl 2.0 über den Einheiten (0x47c5b0, 0x55c358); das kommt mit Meilenstein 6.
    std::optional<float> z;
    if (ground_height_) z = ground_height_(pose.target.x, pose.target.y);
    if (!z) z = ground_.height_at(pose.target.x, pose.target.y);
    pose.target.z = z ? *z : ground_.offset().z;
    // Augpunkt und Blickwinkel wie nach einem Takt ohne Gruppe.
    follow_rules(ground_, pose, 0);
    return pose;
}

// Kameragruppen (Paket w6-einsatzeinheiten)
//
// Belege (Nachbau src/re/game/text_47.cpp, text_w24_6.cpp):
// - Takt der Verwaltung (fn_47aba0 Nachricht 8, collect_cluster_dispatch_47ab10): ohne Schalter 0x1 bzw. 0x20
//   list_collect_flag23_47a860 (Einheiten mit Flag 23 = 0x800000 aus der Einheitenliste in Listenreihenfolge, die
//   Quelle set_members liefert sie in Reihenfolge der Kennung) und cluster_groups_47a930, dann 0x615 an jede Kamera.
// - cluster_groups_47a930: alle Mitglieder ohne Gruppe; der erste freie beginnt Gruppe k, jedes spätere freie Mitglied,
//   dessen Abstand zum ersten im Quadrat unter 400.0 liegt (0x55c3b8, also 20 m, (dz² + dy²) + dx² in double), kommt
//   dazu; das erste zu ferne beginnt Gruppe k + 1. Die Gruppenobjekte bleiben über die Takte in ihrer Reihenfolge
//   (Liste +0x10), darum ist Gruppe k immer die k-te Häufung. Beim ersten Bilden wird Gruppe 0 zur aktuellen (Bit 7,
//   list_filter_copy_47a5f0).
// - Leertaste (L_47ae26): neu bilden, dann die Gruppe nach der aktuellen (list_next), nach der letzten die erste; gibt
//   es keine, eine neue anlegen (Zähler +0x30, Bit 0x80).
// - camera_update_47bfa0 ohne Schalter 0x1: centroid_or_cleanup_47c470 (Schwerpunkt der Mitglieder, z + 2.0 0x55c358;
//   ohne Mitglieder bleibt das Ziel) und list_max_dist_47c670 (größter Abstand vom Ziel zu den Mitgliedern, geteilt
//   durch die Felder +0xa4 und +0xa8 der Anzeige, das Größere, geklemmt auf [15, 50]); mit Schalter 0x4 wird das der
//   Abstand. Mit Schalter 0x10 camera_pitch_from_list_47c3f0: Gieren +0x1c = acos(y / |v|) (0x53c580 springt nach
//   0x54e1c0), negiert bei x > 0 (0x55c590 = 0.0, 0x55c3a8 = -1.0), plus pi (0x55c338), v = Mittel der
//   Blickrichtungen (list_avg_vec3_47bb20: Summe der Vektoren der Einheiten +0xc4 -> +0x54..+0x5c, normiert).
//
// ABWEICHUNG: Die aktuelle Kamera folgt im Original der Liste, die list_filter_copy_47a5f0 beim Wechsel kopiert (+0x20,
// auch nach späterem Auseinanderlaufen); GameCamera hat im eingefrorenen Header keinen Zustand dafür und bildet die
// Gruppen in jedem Aufruf neu, die gewählte Gruppe folgt also ihrer Häufung im aktuellen Takt. Ebenso gibt es keine
// leeren Gruppenobjekte aus früheren Takten (das Original räumt sie erst in 0x47c470 auf, wenn mehr als eine besteht).
// Schalter 0x20 (ohne Gruppenbildung im Takt) wirkt darum nicht.
namespace {

// cluster_groups_47a930: Gruppe je Mitglied (gleicher Index), Zahl der Gruppen.
constexpr double kClusterDistanceSq = 400.0;  // 0x55c3b8
constexpr float kCentroidLift = 2.0f;         // 0x55c358
constexpr float kDynamicMin = 15.0f;          // 0x41700000 (clamp_float_47b3f0 in 0x47c670)
constexpr float kDynamicMax = 50.0f;          // 0x42480000

int cluster_members(const std::vector<GameCamera::Member>& m, std::vector<int>& group_of) {
    group_of.assign(m.size(), -1);
    int groups = 0;
    size_t cur = 0;
    bool have = !m.empty();
    while (have) {
        group_of[cur] = groups;
        size_t next_start = 0;
        bool found_next = false;
        for (size_t c = cur + 1; c < m.size(); ++c) {
            if (group_of[c] >= 0) continue;
            const double dx = static_cast<double>(m[c].position.x) - m[cur].position.x;
            const double dy = static_cast<double>(m[c].position.y) - m[cur].position.y;
            const double dz = static_cast<double>(m[c].position.z) - m[cur].position.z;
            const double sum = (dz * dz + dy * dy) + dx * dx;
            if (!(sum >= kClusterDistanceSq)) {
                group_of[c] = groups;
            } else if (!found_next) {
                next_start = c;
                found_next = true;
            }
        }
        ++groups;
        cur = next_start;
        have = found_next;
    }
    return groups;
}

// Tangenten der halben Sichtfelder (Felder +0xa4/+0xa8 der Anzeige in 0x47c670, vermutet die Werte [17]/[18] des
// Blocks aus 0x534d80). Die Kamera kennt die Fläche nicht; im Querformat ist das senkrechte Sichtfeld (40 Grad) das
// kleinere, also gibt d / tan(20 Grad) das Größere. Für 4:3 und breitere Flächen gilt das immer.
float dynamic_distance(float max_dist) {
    const double t = std::tan(static_cast<double>(kMissionHfov) * 0.5);
    double d = static_cast<double>(max_dist) / t;
    if (d < kDynamicMin) d = kDynamicMin;
    if (d > kDynamicMax) d = kDynamicMax;
    return static_cast<float>(d);
}

// Mitglieder einer Gruppe g (group_of aus cluster_members).
struct GroupView {
    const std::vector<GameCamera::Member>& m;
    const std::vector<int>& group_of;
    int g;
};

// centroid_or_cleanup_47c470: Ziel auf den Schwerpunkt der Gruppe (Summen als float, Teilung auf dem x87), mit
// Schalter CameraDynamic dazu der Abstand aus list_max_dist_47c670. Ohne Mitglieder bleibt das Ziel.
void follow_centroid(const GroupView& gv, input::CameraPose& pose, uint32_t flags) {
    const auto& m = gv.m;
    float sx = 0.0f, sy = 0.0f, sz = 0.0f;
    int n = 0;
    for (size_t i = 0; i < m.size(); ++i) {
        if (gv.group_of[i] != gv.g) continue;
        sx += m[i].position.x;
        sy += m[i].position.y;
        sz += m[i].position.z;
        ++n;
    }
    if (n <= 0) return;
    const double c = n;
    pose.target.x = static_cast<float>(sx / c);
    pose.target.y = static_cast<float>(sy / c);
    pose.target.z = static_cast<float>(sz / c + kCentroidLift);
    // list_max_dist_47c670: größter Abstand vom Ziel (mit Anhebung) zu den Mitgliedern.
    float max_d = -1.0f;
    for (size_t i = 0; i < m.size(); ++i) {
        if (gv.group_of[i] != gv.g) continue;
        const vec3 d = m[i].position - pose.target;
        const float d2 = dot(d, d);
        if (d2 > max_d) max_d = d2;
    }
    const float dist = static_cast<float>(sqrt_guarded(max_d));
    if (flags & input::CameraDynamic) pose.distance = dynamic_distance(dist);
}

// camera_pitch_from_list_47c3f0: Gieren aus der mittleren Blickrichtung v der Gruppe.
void yaw_from_direction(vec3 v, input::CameraPose& pose) {
    const double len =
        sqrt_guarded(static_cast<double>(v.x) * v.x + static_cast<double>(v.y) * v.y + static_cast<double>(v.z) * v.z);
    // ABWEICHUNG: Länge 0 ergäbe im Original 0/0; dann bleibt das Gieren.
    if (!(len > 0.0)) return;
    double r = v.y / len;
    r = r > 1.0 ? 1.0 : (r < -1.0 ? -1.0 : r);
    double a = std::acos(r);
    if (v.x > 0.0f) a *= -1.0;
    pose.yaw = static_cast<float>(a + kPiF);
}

}  // namespace

void GameCamera::set_members(MembersFn fn) {
    members_ = std::move(fn);
}

int GameCamera::next_group(int current, bool& created) {
    if (!members_) return -1;  // Welle 5: ohne Quelle keine Gruppen
    std::vector<Member> m;
    members_(m);
    std::vector<int> group_of;
    const int groups = cluster_members(m, group_of);
    if (groups == 0) {
        // L_47ae26: keine Gruppe, eine neue anlegen. ABWEICHUNG: ohne Zustand gibt es eine leere Gruppe nur einmal
        // (die gewählte bleibt, solange keine Einheit da ist).
        if (current >= 0) return current;
        created = true;
        return 0;
    }
    if (current < 0) return 0;
    const int next = current + 1;
    return next < groups ? next : 0;
}

bool GameCamera::group_direction(int group, vec3& out) const {
    if (!members_) return false;
    std::vector<Member> m;
    members_(m);
    std::vector<int> group_of;
    cluster_members(m, group_of);
    const int g = group < 0 ? 0 : group;
    // list_avg_vec3_47bb20: Summe als float, dann vec3_normalize_53ca50 (Länge 0 bleibt 0).
    vec3 sum{};
    int n = 0;
    for (size_t i = 0; i < m.size(); ++i) {
        if (group_of[i] != g) continue;
        sum.x += m[i].direction.x;
        sum.y += m[i].direction.y;
        sum.z += m[i].direction.z;
        ++n;
    }
    if (n == 0) return false;
    const float len = length(sum);
    out = len > 0.0f ? sum * (1.0f / len) : sum;
    return true;
}

void GameCamera::follow(input::CameraPose& pose, uint32_t flags, int group, double dt) {
    (void)dt;  // nur für camera_follow_step_47c050 (Skriptfahrt), nicht nachgebildet
    if (members_) {
        std::vector<Member> m;
        members_(m);
        std::vector<int> group_of;
        cluster_members(m, group_of);
        // Vor der ersten Leertaste ist Gruppe 0 die aktuelle (cluster_groups_47a930, Bit 7).
        const int g = group < 0 ? 0 : group;
        if (!(flags & input::CameraFree)) follow_centroid({m, group_of, g}, pose, flags);
        vec3 v;
        if ((flags & input::CameraFlag10) && group_direction(g, v)) yaw_from_direction(v, pose);
    }
    follow_rules(ground_, pose, flags);
}

}  // namespace restta::world

// Wegsuche im Navigationsnetz und Abfahren einer Route (docs/engine/ki-missionen.md 3.2, Arbeitspaket w6-bewegung).
//
// Belege (Nvidia-Stand, Nachbau src/re/game/text_48_w161.cpp, text_48.cpp, text_49.cpp, text_49_w151.cpp):
//
// Suche fn_48b3c0 STTA 0x48b3c0 (einziger Aufrufer node_list_rebuild_49cef0 STTA 0x49cef0):
// - Eintrag je besuchtem Knoten mit Vorgänger, Kante, g (+0x18), h (+0x1c), f = g + h (+0x20).
// - h ist der Manhattan-Abstand in 3D zum Zielknoten (track_nearest_manhattan_48b320 STTA 0x48b320; dx als double,
//   dy und dz als float). Dieselbe Funktion merkt sich den Knoten mit dem kleinsten h (0x5b3140, Wert 0x5b3114).
// - Kantenkosten: vom Startknoten aus der Abstand in der Ebene vom Startpunkt (from) zum Nachbarn, zum Zielknoten der
//   Abstand vom Zielpunkt (to) zum aktuellen Knoten, sonst das Gewicht der Kante in Gehrichtung (+0 von a aus, +4
//   sonst).
// - Übersprungen: die Kante, über die der Knoten erreicht wurde; Kostenklasse über max_cost_class (vorzeichenlos);
//   gesperrte Kante (Bit 2); Nachbar mit Typbits (flags & 0xff0000, nur Regionen-Saatknoten Typ 0 sind begehbar);
//   Nachbar mit Radius unter min_width.
// - Das Ziel gilt als erreicht, sobald es zum ersten Mal als Nachbar auftaucht (nicht erst, wenn es aus der offenen
//   Liste kommt). Mit dem überschätzenden Manhattan-h ist der Weg darum nicht immer der kürzeste (ORIGINAL).
// - Offene Liste nach f sortiert (sorted_insert_f20_48b250 STTA 0x48b250): ist das letzte f größer als das neue, kommt
//   der neue Eintrag vor den ersten mit f >= neu, sonst ans Ende (gleiches f: hinter die gleichen nur, wenn das letzte
//   nicht größer ist). Besserer Weg zu einem offenen Knoten: rückwärts vor alle Vorgänger mit f >= neu
//   (list_reinsert_by_f20_48b1e0 STTA 0x48b1e0); zu einem geschlossenen Knoten: aus der geschlossenen Liste nehmen und
//   neu einsortieren.
// - Suchlauf-Zähler (lists_merge_bump_48af10 STTA 0x48af10): je Knoten eine Marke (+0x20). Unter der unteren Grenze
//   (ctx +0x10) ist der Knoten in diesem Lauf nicht besucht; die obere (ctx +0x14) ist ungerade, Bit 0 heißt "offen".
//   Nach jeder Suche steigen beide um 2; läuft die obere über, werden sie 2 und 3 und alle Marken 0.
// - Ergebnis: Knotenfolge vom Start bis zum Ziel (list_clone_48ae30 STTA 0x48ae30).
//
// Route abfahren (object_follow_route_49d030 STTA 0x49d030, object_follow_route_ahead_49d180 STTA 0x49d180):
// - Die Route ist die Knotenliste der Suche (Regionen) und der Zielpunkt (route +0xc). Abgefahren wird ab dem Eintrag
//   der Region, in der die Einheit gerade steht (Beweger +0x9c, im Takt der Klasse 0x87 entry_87_message_49d710).
// - Steuerpunkt zum nächsten Eintrag: nächster Punkt auf dem Portal zur nächsten Region, an beiden Enden um den Radius
//   der Einheit gekürzt (edge_nearest_point_4885b0 STTA 0x4885b0); beim letzten Portal zuerst, ob die Strecke zum Ziel
//   das gekürzte Portal kreuzt, dann gilt das Ziel selbst (nearest_edge_point_488a30 STTA 0x488a30). Ohne passendes
//   Portal (zu kurz, gesperrt) der Saatpunkt der nächsten Region.
// - Ist der Steuerpunkt näher als advance_radius (Beweger +0x4c), gilt er als erreicht und der nächste kommt dran.
// - Listenende: näher als arrive_radius (+0x50) am Ziel ist Ankunft (Nachricht 0x17), sonst Anfahren mit Bremsweg
//   brake_distance (+0x48, object_steer_arrive_49c880 STTA 0x49c880).
// - Vorausschau (ahead > 0, Beweger route +0x58, höchstens 10) und Direktprüfung (check_direct, +0x5c): über eine
//   übergebene Sichtlinie (im Original der Bewegungstest fn_49fc60 STTA 0x49fc60).
//
// Punkte der Portale haben wie im Original z = 0 (0x488a30 setzt z der Kantenenden auf 0); Abstände der Route zählen
// nur in der Ebene (dist2_sq_49cfa0 STTA 0x49cfa0).
#pragma once

#include "core/math.h"
#include "nav/nav_mesh.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

namespace restta::nav {

// Höchste Kostenklasse, die eine neue Route benutzt: route +0x38 = 1 beim Anlegen des Bewegers (Nachricht 1 von
// entry_87_message_49d710); eine weitere Nachricht des Bewegers setzt 0..7 (Werte über 7 werden 4, Zweig L_49e774).
inline constexpr uint32_t kDefaultMaxCostClass = 1;
// Höchstzahl der Vorausschau (Zweig L_49e796 klemmt auf 10).
inline constexpr int kMaxAhead = 10;

struct PathQuery {
    NodeIndex start = kNoIndex;  // Saatknoten der Region, in der die Suche beginnt
    NodeIndex goal = kNoIndex;   // Saatknoten der Zielregion
    std::optional<vec3> from;    // Startpunkt (fehlt: Lage des Startknotens, wie fn_48b3c0 bei from == 0)
    std::optional<vec3> to;      // Zielpunkt (fehlt: Lage des Zielknotens)
    uint32_t max_cost_class = kDefaultMaxCostClass;
    float min_width = 0.0f;  // Radius der Einheit (Beweger +0x10); Knoten mit kleinerem Radius sind gesperrt
};

struct PathResult {
    bool found = false;
    std::vector<NodeIndex> nodes;  // Start bis Ziel (bei start == goal nur der Start)
    // Knoten mit dem kleinsten Manhattan-h dieses Laufs (0x5b3140 nach dem Lauf; bei Gleichstand der erste) und sein h.
    NodeIndex nearest = kNoIndex;
    float nearest_h = 0.0f;
    uint32_t expanded = 0;  // Einträge, die aus der offenen Liste kamen
    uint32_t opened = 0;    // angelegte Einträge
};

// Darf die Suche von einem Knoten über Kante link zum Nachbarn other gehen (ohne die Vorgängerkante)? Regeln wie
// fn_48b3c0: Klasse, Sperre, Typbits und Radius des Nachbarn.
bool path_link_allowed(const NavMesh& mesh, LinkIndex link, NodeIndex other, const PathQuery& q);
// Schritt der Suche: von Knoten from über Kante link zum Nachbarn to.
struct PathStep {
    NodeIndex from = kNoIndex;
    LinkIndex link = kNoIndex;
    NodeIndex to = kNoIndex;
};
// Kosten des Schritts wie fn_48b3c0 (Startknoten: Abstand from-Punkt -> to; Zielknoten: Abstand to-Punkt -> from;
// sonst Gewicht der Kante von from aus).
double path_step_cost(const NavMesh& mesh, const PathStep& step, const PathQuery& q);
// Summe der Schrittkosten eines Wegs nach denselben Regeln (für Tests und Debug); 0 für Wege mit weniger als zwei
// Knoten; negativ, wenn zwei Nachbarn der Folge keine Kante haben.
double path_cost(const NavMesh& mesh, const std::vector<NodeIndex>& nodes, const PathQuery& q);
// Manhattan-Abstand wie 0x48b320 (3D, Knotenlagen).
double path_heuristic(const NavMesh& mesh, NodeIndex n, NodeIndex goal);

// Suche mit dauerhaften Suchlauf-Marken (ein Objekt je Netz, wie der Kontext des Originals ctx).
class PathSearch {
public:
    PathResult find(const NavMesh& mesh, const PathQuery& q);

    // Suchlauf-Zähler (ctx +0x10 und +0x14) und Zahl der Überläufe; set_run_counters nur für Tests.
    uint32_t run_low() const { return low_; }
    uint32_t run_high() const { return high_; }
    uint32_t resets() const { return resets_; }
    void set_run_counters(uint32_t low, uint32_t high) {
        low_ = low;
        high_ = high;
    }

private:
    struct Entry {
        NodeIndex node = kNoIndex;
        uint32_t pred = kNone;     // Vorgänger-Eintrag (+0x14)
        LinkIndex via = kNoIndex;  // Kante vom Vorgänger (+8)
        float g = 0, h = 0, f = 0;
        uint32_t prev = kNone, next = kNone;  // offene Liste
        bool open = false;
    };
    static constexpr uint32_t kNone = 0xffffffffu;
    // Eine Suche: Netz, Anfrage und Ergebnis.
    struct Run {
        const NavMesh& mesh;
        const PathQuery& q;
        PathResult& r;
    };
    // Nachbar other über Kante via vom Eintrag cur aus, mit Weglänge g.
    struct Candidate {
        uint32_t cur = kNone;
        LinkIndex via = kNoIndex;
        NodeIndex other = kNoIndex;
        float g = 0.0f;
    };

    void begin(const NavMesh& mesh, const PathQuery& q, PathResult& r);
    // Kante l des Eintrags cur ansehen; true, wenn sie das Ziel erreicht.
    bool expand(const Run& run, uint32_t cur, LinkIndex l);
    bool open_new(const Run& run, const Candidate& c);
    void relax(const Run& run, const Candidate& c);
    void open_insert(uint32_t e);
    void open_remove(uint32_t e);
    void open_reinsert(uint32_t e);
    uint32_t open_pop();
    void finish(const NavMesh& mesh);
    static float track_h(const NavMesh& mesh, NodeIndex n, NodeIndex goal, PathResult& r);

    std::vector<uint32_t> marks_;     // Knoten +0x20
    std::vector<uint32_t> entry_of_;  // Knoten +0x24
    std::vector<Entry> entries_;
    uint32_t head_ = kNone, tail_ = kNone;
    // Startwerte wie nach einem Überlauf (vermutet; das Anlegen des Kontexts in net_construct_48da00 ist nicht
    // gelesen). Mit 0 und 1 gälte jeder Knoten als besucht.
    uint32_t low_ = 2, high_ = 3;
    uint32_t resets_ = 0;
};

// Eine Suche mit frischem Zustand.
PathResult find_path(const NavMesh& mesh, const PathQuery& q);

// Portale

// Portal der Region von region_node zur Region von next_node, an beiden Enden um shrink gekürzt.
struct PortalQuery {
    NodeIndex region_node = kNoIndex;
    NodeIndex next_node = kNoIndex;
    float shrink = 0.0f;
};

// Nächster Punkt auf dem gekürzten Portal (Portale kürzer als 2 * shrink und gesperrte Portale zählen nicht), wie
// edge_nearest_point_4885b0. Ergebnis mit z = 0, leer ohne passendes Portal.
std::optional<vec3> portal_point(const NavMesh& mesh, const PortalQuery& portal, vec3 pos);
// Wie nearest_edge_point_488a30: kreuzt die Strecke pos -> target ein gekürztes Portal, ist das Ergebnis target
// (z wie übergeben), sonst wie portal_point.
std::optional<vec3> portal_point_toward(const NavMesh& mesh, const PortalQuery& portal, vec3 pos, vec3 target);
// Lage von c zur Strecke a-b in der Ebene wie orient_cmp_4888f0 STTA 0x4888f0: 1 links bzw. hinter b, -1 rechts bzw.
// vor a, 0 auf der Strecke.
int orient(vec3 a, vec3 b, vec3 c);
// Strecken a-b und c-d schneiden oder berühren sich (segments_intersect_4889c0 STTA 0x4889c0).
bool segments_intersect(vec3 a, vec3 b, vec3 c, vec3 d);

// Strecke from -> to in der Ebene durch die Regionen verfolgen: beginnt in der Region unter from, geht nur durch offene
// Portale und endet in der Region, die to enthält. Eigene Umsetzung als Sichtlinie für die Vorausschau (das Original
// nutzt den Bewegungstest fn_49fc60, im Nachbau naked asm und nicht nachgebaut). Leer, wenn die Strecke auf eine Wand
// oder ein gesperrtes Portal trifft oder from außerhalb des Netzes liegt; sonst die Region am Ende.
std::optional<RegionIndex> trace_segment(const NavMesh& mesh, vec3 from, vec3 to);

// Route

struct Route {
    std::vector<NodeIndex> nodes;  // Regionen (Saatknoten) vom Start bis zum Ziel, wie die Liste route +0x18
    vec3 target;                   // route +0xc
    bool empty() const { return nodes.empty(); }
    // Index des Eintrags mit diesem Knoten, sonst kNoIndex.
    uint32_t index_of(NodeIndex n) const;
};

// Werte des Bewegers (Klasse 0x87), die das Abfahren braucht. Herkunft in uniman_create_unit_497420 (Beschreibung des
// Bewegers): radius = SIZE des Typs, advance = INT, arrive = GNT, brake = ARRIVAL (Spalten von st_db_attr.txt).
struct FollowParams {
    float radius = 0.5f;          // Beweger +0x10: Kürzung der Portale und min_width der Suche
    float advance_radius = 0.1f;  // +0x4c
    float arrive_radius = 0.9f;   // +0x50
    float brake_distance = 2.5f;  // +0x48
    int ahead = 0;                // route +0x58 (0..10), 0 beim Anlegen
    bool check_direct = false;    // route +0x5c, aus beim Anlegen
};

// Einheit beim Abfahren: Eintrag der Route, in dessen Region sie steht, ihre Lage und die Werte ihres Bewegers.
struct RouteFollower {
    uint32_t current = 0;
    vec3 pos;
    FollowParams params;
};

// Sichtlinie wie der Bewegungstest fn_49fc60: Saatknoten der Region, in der die freie Strecke from -> to endet; leer,
// wenn sie nicht frei ist. Das Abfahren vergleicht das Ende mit dem erwarteten Eintrag der Route (0x49d180).
using LineOfSight = std::function<std::optional<NodeIndex>(vec3 from, vec3 to)>;
// Sichtlinie über trace_segment auf dem Netz (Vorgabe des Bewegungssystems).
LineOfSight mesh_line_of_sight(const NavMesh& mesh);

enum class Steer : uint8_t {
    Toward,   // auf point zusteuern (object_steer_toward_49c720 STTA 0x49c720)
    Arrive,   // point mit Bremsweg anfahren (0x49c880)
    Arrived,  // Ziel erreicht (Nachricht 0x17)
};

struct FollowStep {
    Steer steer = Steer::Arrived;
    vec3 point;
    uint32_t index = 0;  // Eintrag der Route, dessen nächstes Portal der Steuerpunkt ist (Fortschritt für Debug)
};

// Ein Schritt des Abfahrens ab Eintrag f.current (Region der Einheit). Ohne Sichtlinie (leere Funktion) gelten
// ahead und check_direct als 0.
FollowStep follow_route(const NavMesh& mesh, const Route& route, const RouteFollower& f, const LineOfSight& los = {});
// Routenende wie route_arrive_or_report (0x49d180, 0x49d030): Ankunft bei Abstand unter arrive_radius, sonst Anfahren.
FollowStep route_end(const Route& route, vec3 pos, const FollowParams& p, uint32_t index);

}  // namespace restta::nav

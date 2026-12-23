// Small services every mission script needs, see script_support.h.
#include "mission/scripts/script_support.h"

#include "game/events.h"
#include "nav/nav_mesh.h"

#include <cstdarg>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace restta::mission::scripts {

void logf(ScriptHost& host, const char* fmt, ...) {
    char buf[256];
    va_list ap;  // NOLINT(cppcoreguidelines-init-variables): va_start sets it
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    host.log(buf);
}

void signal(ScriptHost& host, std::string_view text, const SignalFields& fields) {
    game::GameEvent e;
    e.kind = game::EventKind::ScriptSignal;
    e.text = std::string(text);
    e.a = fields.a;
    e.b = fields.b;
    e.unit = fields.unit;
    e.pos = fields.pos;
    e.value = fields.value;
    host.events().push(std::move(e));
}

void set_node_links(ScriptHost& host, std::string_view note, Links links) {
    nav::NavMesh* mesh = host.nav();
    if (!mesh) return;
    const nav::NodeIndex n = mesh->find_by_note(note);
    if (n == nav::kNoIndex) return;
    const std::vector<nav::LinkIndex> of_node = mesh->node(n).links;
    for (const nav::LinkIndex l : of_node) mesh->set_link_blocked(l, links == Links::Blocked);
}

}  // namespace restta::mission::scripts

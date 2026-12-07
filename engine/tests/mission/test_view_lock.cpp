// Tests des Besitzes der Ansicht (mission/view_lock.h, Entscheidung 13.74, Audit nach Welle 9).
#include "test.h"

#include "mission/view_lock.h"

using restta::mission::ViewLock;
using restta::mission::ViewOwner;

TEST("mission: ViewLock Sequenzende gibt eine laufende Skriptfahrt nicht frei") {
    ViewLock v;
    CHECK(v.acquire(ViewOwner::ScriptCamera));  // Sperre beginnt
    CHECK(!v.acquire(ViewOwner::Sequence));     // schon gesperrt
    CHECK(!v.release(ViewOwner::Sequence));     // Skriptfahrt hält weiter
    CHECK(v.held());
    CHECK(v.held_by(ViewOwner::ScriptCamera));
    CHECK(v.release(ViewOwner::ScriptCamera));  // jetzt frei
    CHECK(!v.held());
}

TEST("mission: ViewLock camera_release mitten in einer Sequenz lässt die Sperre") {
    ViewLock v;
    CHECK(v.acquire(ViewOwner::Sequence));
    CHECK(!v.release(ViewOwner::ScriptCamera));  // hielt nicht: ohne Wirkung
    CHECK(v.held_by(ViewOwner::Sequence));
    CHECK(!v.acquire(ViewOwner::Sequence));  // doppelt halten zählt nicht doppelt
    CHECK(v.release(ViewOwner::Sequence));
    CHECK(!v.release(ViewOwner::Sequence));
}

TEST("mission: ViewLock clear am Ende des Einsatzes") {
    ViewLock v;
    CHECK(!v.clear());
    (void)v.acquire(ViewOwner::Sequence);
    (void)v.acquire(ViewOwner::ScriptCamera);
    CHECK(v.clear());
    CHECK(!v.held());
}

/* Windows XP für stta.exe, stta-re.dll und D3D.dll (#3248).
 * Beschrieben in docs/archiv/installer-hook-nachbau.md, Abschnitt Windows XP.
 *
 * Die statische C-Laufzeit von VS 2022 importiert zehn Funktionen, die es erst ab Vista gibt (gemessen mit
 * tools/xp_check.py gegen die Exporte von XP SP3). xp_imp.asm legt für jede den Importzeiger
 * __imp__<Name>@<n> selbst an und zeigt auf die Funktion hier: Gibt es die echte Funktion in kernel32, wird sie
 * gerufen, sonst ein XP-Ersatz. Die Objekte stehen beim Linken vor kernel32.lib, darum gewinnen diese Zeiger.
 *
 * Kein Code hier darf die C-Laufzeit brauchen: die Thunks laufen schon vor deren Start (FlsAlloc in der CRT-Init).
 */
#include <windows.h>

static FARPROC real(const char* name, FARPROC* cache) {
    FARPROC p = *cache;
    if (!p) {
        /* Mehrere Threads können hier gleichzeitig ankommen, alle schreiben denselben Wert (Zeigergröße, atomar). */
        p = GetProcAddress(GetModuleHandleW(L"kernel32.dll"), name);
        if (!p) p = (FARPROC)1;
        *cache = p;
    }
    return p == (FARPROC)1 ? NULL : p;
}
/* args ist die Parameterliste samt Klammern, noch einmal geklammert wäre es kein Funktionstyp mehr. */
/* NOLINTBEGIN(bugprone-macro-parentheses) */
#define REAL(name, ret, args)           \
    typedef ret(WINAPI* name##_t) args; \
    static FARPROC cache_##name;        \
    name##_t fn = (name##_t)real(#name, &cache_##name)
/* NOLINTEND(bugprone-macro-parentheses) */

/* Fls* -> Tls*: Unter XP gibt es keine Fasern-lokalen Daten. Der Rückruf beim Thread-Ende entfällt, die
   Thread-Daten der CRT (wenige hundert Byte je Thread) werden dann nicht freigegeben. */
DWORD WINAPI xp_FlsAlloc(PFLS_CALLBACK_FUNCTION cb) {
    REAL(FlsAlloc, DWORD, (PFLS_CALLBACK_FUNCTION));
    return fn ? fn(cb) : TlsAlloc();
}

BOOL WINAPI xp_FlsFree(DWORD i) {
    REAL(FlsFree, BOOL, (DWORD));
    return fn ? fn(i) : TlsFree(i);
}

PVOID WINAPI xp_FlsGetValue(DWORD i) {
    REAL(FlsGetValue, PVOID, (DWORD));
    return fn ? fn(i) : TlsGetValue(i);
}

BOOL WINAPI xp_FlsSetValue(DWORD i, PVOID v) {
    REAL(FlsSetValue, BOOL, (DWORD, PVOID));
    return fn ? fn(i, v) : TlsSetValue(i, v);
}

BOOL WINAPI xp_InitializeCriticalSectionEx(LPCRITICAL_SECTION cs, DWORD spin, DWORD flags) {
    REAL(InitializeCriticalSectionEx, BOOL, (LPCRITICAL_SECTION, DWORD, DWORD));
    return fn ? fn(cs, spin, flags) : InitializeCriticalSectionAndSpinCount(cs, spin);
}

/* Gebietsschema per Name -> LCID: XP kennt nur LCIDs. Leerer Name = invariant, NULL = Benutzer,
   "!x-sys-default-locale" = System, andere Namen fallen auf den Benutzer zurück (die CRT nutzt hier nur diese). */
int WINAPI xp_LCMapStringEx(LPCWSTR locale, DWORD flags, LPCWSTR src, int n, LPWSTR dst, int dn, LPNLSVERSIONINFO ver,
                            LPVOID reserved, LPARAM sort) {
    LCID id = LOCALE_USER_DEFAULT;
    REAL(LCMapStringEx, int, (LPCWSTR, DWORD, LPCWSTR, int, LPWSTR, int, LPNLSVERSIONINFO, LPVOID, LPARAM));
    if (fn) return fn(locale, flags, src, n, dst, dn, ver, reserved, sort);
    if (locale && !locale[0])
        id = LOCALE_INVARIANT;
    else if (locale && !lstrcmpW(locale, L"!x-sys-default-locale"))
        id = LOCALE_SYSTEM_DEFAULT;
    return LCMapStringW(id, flags, src, n, dst, dn);
}

/* SRW-Sperre nur exklusiv (mehr nutzt die CRT nicht): unter XP ein Spinlock auf dem Zeigerfeld, 0 = frei.
   ponytail: Spinlock mit Sleep(0), bei echter Konkurrenz teurer als SRW; reicht für die seltenen Sperren der CRT. */
void WINAPI xp_AcquireSRWLockExclusive(PSRWLOCK lock) {
    REAL(AcquireSRWLockExclusive, void, (PSRWLOCK));
    if (fn) {
        fn(lock);
        return;
    }
    while (InterlockedCompareExchangePointer(&lock->Ptr, (PVOID)1, NULL) != NULL) Sleep(0);
}

void WINAPI xp_ReleaseSRWLockExclusive(PSRWLOCK lock) {
    REAL(ReleaseSRWLockExclusive, void, (PSRWLOCK));
    if (fn) {
        fn(lock);
        return;
    }
    InterlockedExchangePointer(&lock->Ptr, NULL);
}

/* Bedingungsvariable unter XP: kurz schlafen und als (erlaubtes) Scheinaufwachen zurückkehren. Die Aufrufer der
   CRT prüfen ihre Bedingung in einer Schleife; WakeAll braucht dann nichts zu tun. */
BOOL WINAPI xp_SleepConditionVariableSRW(PCONDITION_VARIABLE cv, PSRWLOCK lock, DWORD ms, ULONG flags) {
    REAL(SleepConditionVariableSRW, BOOL, (PCONDITION_VARIABLE, PSRWLOCK, DWORD, ULONG));
    if (fn) return fn(cv, lock, ms, flags);
    xp_ReleaseSRWLockExclusive(lock);
    Sleep(ms ? 1 : 0);
    xp_AcquireSRWLockExclusive(lock);
    return TRUE;
}

void WINAPI xp_WakeAllConditionVariable(PCONDITION_VARIABLE cv) {
    REAL(WakeAllConditionVariable, void, (PCONDITION_VARIABLE));
    if (fn) fn(cv);
}
